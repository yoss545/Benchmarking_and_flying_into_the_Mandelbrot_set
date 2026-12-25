/* viewer.c - interactive SDL3 window for any compute variant.
 *
 * Zoom box (always kept at the window's aspect ratio)
 *   drag on the picture       draw a new zoom box
 *   drag inside the box       move it
 *   drag a corner or an edge  resize it
 *   Return / Space / double-click inside   zoom into the box
 *   Esc / right click         remove the box
 * Other mouse / trackpad
 *   pinch, scroll             zoom in/out around the pointer
 *   right click, Backspace    back to the previous view (when no box)
 * Keys
 *   C / Shift+C   next / previous colour scheme
 *   [ ]           denser / wider colour bands
 *   O             shift colours (cycle offset)
 *   + / -         more / fewer iterations (switches auto off)
 *   A             auto iterations on/off
 *   R             reset view       S   save PNG      H  help
 *   Q             quit (Esc quits too when there is no box)
 *
 * --center X,Y --width D   start at this view instead of the whole set
 * --size WxH         picture size in pixels (default 800x600); the window
 *                    is scaled to fit the screen, the picture keeps its size.
 * --demo [file.csv]  walk through fixed views without user input, time
 *                    every stage of each frame, write a CSV, then quit.
 *
 * --quick            while the view changes, draw mandel_render_fast()'s
 *                    quick picture, and the exact one (mandel_render) once
 *                    nothing has happened for STILL_MS. Default: always the
 *                    exact picture. For variants without a quick path both
 *                    are the same.
 * Input that arrives during a calculation is all handled before the next
 * one starts, so it does not pile up: one picture for all of it.
 * When the zoom goes beyond what double can resolve (view_margin_bits <
 * DOUBLE_LIMIT_BITS) a red warning is shown across the top of the window.
 *
 * MANDEL_WINDOW_PNG=file: save the window's content (with box and warning)
 * once the exact picture is shown, then quit (for documentation).
 */
#include <SDL3/SDL.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mandel.h"

#define HISTORY 256
#define GRAB    8.0f    /* pixels around a box edge that count as a handle */
#define MINBOX  6.0f    /* smallest box width in pixels                    */
#define STILL_MS 150    /* idle time before the exact picture is drawn     */

typedef struct {
    View     view;
    View     hist[HISTORY];
    int      nhist;
    int      palette;
    double   period, offset;
    int      auto_iter;
    float   *iters;
    uint8_t *rgb;
    double   last_ms;
    int      exact;            /* the picture shown is the exact one      */
    const char *how;           /* how it was computed                     */
    double   color_ms, upload_ms, draw_ms, present_ms;  /* frame stages */
} App;

/* What a mouse drag is doing to the zoom box. */
typedef enum { B_NONE, B_DRAW, B_MOVE, B_RESIZE } BoxOp;

/* Handle bits: which sides of the box are grabbed. */
enum { H_LEFT = 1, H_RIGHT = 2, H_TOP = 4, H_BOTTOM = 8, H_INSIDE = 16 };

typedef struct {
    int       shown;          /* a box is on screen                       */
    SDL_FRect r;              /* the box, aspect = W/H                    */
    BoxOp     op;             /* drag in progress                         */
    int       handle;         /* H_* bits grabbed for B_RESIZE            */
    float     sx, sy;         /* drag start (mouse)                       */
    SDL_FRect r0;             /* box at drag start                        */
} Box;

static void help(void)
{
    puts("Mandelbrot viewer\n"
         "  drag                 draw a zoom box (keeps the window's aspect ratio)\n"
         "  drag inside box      move it;  drag corner / edge: resize it\n"
         "  Return / Space / double-click in box   zoom in;  Esc / right click: remove box\n"
         "  pinch / scroll       zoom around pointer\n"
         "  right click / Backspace  previous view\n"
         "  C / Shift+C  colour scheme   [ ]  band width   O  colour offset\n"
         "  + / -  iterations   A  auto iterations   R  reset\n"
         "  S  save PNG   H  help   Q  quit");
}

static void push_history(App *a)
{
    if (a->nhist == HISTORY) {
        memmove(a->hist, a->hist + 1, sizeof(View) * (HISTORY - 1));
        a->nhist--;
    }
    a->hist[a->nhist++] = a->view;
}

static void recompute(App *a)
{
    if (a->auto_iter) a->view.maxiter = auto_maxiter(&a->view);
    double t0 = now_sec();
    mandel_compute(&a->view, a->iters);
    a->last_ms = (now_sec() - t0) * 1000.0;
    a->exact = 1; a->how = "exact";
}

/* Calculation and colouring in one go: the quick picture (fast = 1) or
 * the exact one. last_ms is the whole time to the RGB picture. */
static void render(App *a, int fast)
{
    if (a->auto_iter) a->view.maxiter = auto_maxiter(&a->view);
    double t0 = now_sec();
    if (fast)
        a->exact = mandel_render_fast(&a->view, a->iters, a->rgb, a->palette,
                                      a->period, a->offset, &a->how);
    else {
        mandel_render(&a->view, a->iters, a->rgb, a->palette, a->period, a->offset);
        a->exact = 1; a->how = "exact";
    }
    a->last_ms = (now_sec() - t0) * 1000.0;
}

static int beyond_double(const App *a)
{
    return view_margin_bits(&a->view, 53) < DOUBLE_LIMIT_BITS;
}

static void recolor(App *a, int demo)
{
    if (demo)
        colorize(a->iters, a->rgb, a->view.w * a->view.h, a->palette,
                 a->period, a->offset);
    else
        colorize_parallel(a->iters, a->rgb, a->view.w * a->view.h, a->palette,
                          a->period, a->offset);
}

static void update_title(SDL_Window *win, App *a)
{
    char t[256];
    double zoom = (3.5 / a->view.w) / a->view.scale;
    snprintf(t, sizeof t,
             "Mandelbrot [%s]  %.1f ms %s  |  iter %d%s  |  zoom %.3g  |  %s%s",
             mandel_variant, a->last_ms, a->how ? a->how : "", a->view.maxiter,
             a->auto_iter ? " (auto)" : "", zoom, palette_name(a->palette),
             beyond_double(a) ? "  |  BEYOND DOUBLE PRECISION" : "");
    SDL_SetWindowTitle(win, t);
    printf("%s  centre=(%.17g, %.17g) scale=%.6g\n", t, a->view.cx,
           a->view.cy, a->view.scale);
    if (beyond_double(a))
        printf("WARNING: zoom beyond double precision (only %.1f bits of resolution"
               " below a pixel, warning below %.1f): the picture is no longer exact.\n",
               view_margin_bits(&a->view, 53), DOUBLE_LIMIT_BITS);
    fflush(stdout);
}

/* zoom by factor f (>1 = in) keeping complex point under (mx,my) fixed */
static void zoom_at(App *a, double mx, double my, double f)
{
    double re = view_re(&a->view, mx - 0.5), im = view_im(&a->view, my - 0.5);
    a->view.scale /= f;
    a->view.cx = re - (mx - a->view.w * 0.5) * a->view.scale;
    a->view.cy = im + (my - a->view.h * 0.5) * a->view.scale;
}

/* Box with one corner fixed at (ax,ay) and the other following (mx,my),
 * forced to the window aspect ratio. Used for drawing and corner resize. */
static SDL_FRect corner_box(float aspect, float ax, float ay, float mx, float my)
{
    float dx = mx - ax, dy = my - ay;
    float w = fabsf(dx), h = fabsf(dy);
    if (w < h * aspect) w = h * aspect; else h = w / aspect;
    if (w < MINBOX) { w = MINBOX; h = w / aspect; }
    SDL_FRect r = { dx < 0 ? ax - w : ax, dy < 0 ? ay - h : ay, w, h };
    return r;
}

/* Which part of the box is under the pointer (0 = outside). */
static int hit_box(const Box *b, float x, float y)
{
    const SDL_FRect *r = &b->r;
    if (x < r->x - GRAB || x > r->x + r->w + GRAB ||
        y < r->y - GRAB || y > r->y + r->h + GRAB) return 0;
    int h = 0;
    if (fabsf(x - r->x) <= GRAB) h |= H_LEFT;
    else if (fabsf(x - (r->x + r->w)) <= GRAB) h |= H_RIGHT;
    if (fabsf(y - r->y) <= GRAB) h |= H_TOP;
    else if (fabsf(y - (r->y + r->h)) <= GRAB) h |= H_BOTTOM;
    if (h) return h;
    if (x > r->x && x < r->x + r->w && y > r->y && y < r->y + r->h) return H_INSIDE;
    return 0;
}

/* Resize from the handle grabbed at drag start, keeping the aspect. */
static SDL_FRect resize_box(const Box *b, float aspect, float mx, float my)
{
    const SDL_FRect *o = &b->r0;
    int hd = b->handle;
    int horiz = hd & (H_LEFT | H_RIGHT), vert = hd & (H_TOP | H_BOTTOM);

    if (horiz && vert) {               /* corner: opposite corner stays put */
        float ax = (hd & H_LEFT) ? o->x + o->w : o->x;
        float ay = (hd & H_TOP)  ? o->y + o->h : o->y;
        return corner_box(aspect, ax, ay, mx, my);
    }
    SDL_FRect r = *o;
    if (horiz) {                       /* left/right edge: centre line stays */
        float ax = (hd & H_LEFT) ? o->x + o->w : o->x;
        float w = (hd & H_LEFT) ? ax - mx : mx - ax;
        if (w < MINBOX) w = MINBOX;
        r.w = w; r.h = w / aspect;
        r.x = (hd & H_LEFT) ? ax - w : ax;
        r.y = o->y + o->h * 0.5f - r.h * 0.5f;
    } else {                           /* top/bottom edge */
        float ay = (hd & H_TOP) ? o->y + o->h : o->y;
        float h = (hd & H_TOP) ? ay - my : my - ay;
        if (h < MINBOX / aspect) h = MINBOX / aspect;
        r.h = h; r.w = h * aspect;
        r.y = (hd & H_TOP) ? ay - h : ay;
        r.x = o->x + o->w * 0.5f - r.w * 0.5f;
    }
    return r;
}

static SDL_SystemCursor cursor_for(int h)
{
    switch (h) {
    case H_LEFT | H_TOP: case H_RIGHT | H_BOTTOM: return SDL_SYSTEM_CURSOR_NWSE_RESIZE;
    case H_RIGHT | H_TOP: case H_LEFT | H_BOTTOM: return SDL_SYSTEM_CURSOR_NESW_RESIZE;
    case H_LEFT: case H_RIGHT: return SDL_SYSTEM_CURSOR_EW_RESIZE;
    case H_TOP: case H_BOTTOM: return SDL_SYSTEM_CURSOR_NS_RESIZE;
    case H_INSIDE: return SDL_SYSTEM_CURSOR_MOVE;
    default: return SDL_SYSTEM_CURSOR_CROSSHAIR;
    }
}

/* Red band across the top while the zoom is beyond double precision. The
 * text is scaled so that it stays readable when a large picture is shown
 * in a smaller window. */
static void draw_warning(SDL_Renderer *ren, SDL_Window *win, const App *a, int W)
{
    int ww = 0, wh = 0;
    SDL_GetWindowSize(win, &ww, &wh);
    char l1[160], l2[160];
    snprintf(l1, sizeof l1, "ZOOM LIMIT: beyond double precision - picture not exact");
    snprintf(l2, sizeof l2, "%.1f bits left below a pixel (warning below %.1f) - zoom out",
             view_margin_bits(&a->view, 53), DOUBLE_LIMIT_BITS);
    float s = ww > 0 ? 2.0f * W / ww : 2.0f;            /* ~16 pt letters */
    size_t n = strlen(l1) > strlen(l2) ? strlen(l1) : strlen(l2);
    float fit = (W - 16.0f) / (8.0f * n);               /* longest line fits */
    if (s > fit) s = fit;
    float bh = 8 * s * 3.2f;
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(ren, 190, 0, 0, 220);
    SDL_FRect band = { 0, 0, (float)W, bh };
    SDL_RenderFillRect(ren, &band);
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
    SDL_SetRenderScale(ren, s, s);
    SDL_SetRenderDrawColor(ren, 255, 255, 255, 255);
    SDL_RenderDebugText(ren, 8, 4, l1);
    SDL_RenderDebugText(ren, 8, 4 + 8 * 1.4f, l2);
    SDL_SetRenderScale(ren, 1, 1);
}

static void draw_box(SDL_Renderer *ren, const Box *b, int W, int H)
{
    const SDL_FRect *r = &b->r;
    /* dim everything outside the box */
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(ren, 0, 0, 0, 110);
    SDL_FRect shade[4] = {
        { 0, 0, (float)W, r->y },
        { 0, r->y + r->h, (float)W, H - (r->y + r->h) },
        { 0, r->y, r->x, r->h },
        { r->x + r->w, r->y, W - (r->x + r->w), r->h },
    };
    for (int i = 0; i < 4; i++)
        if (shade[i].w > 0 && shade[i].h > 0) SDL_RenderFillRect(ren, &shade[i]);
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);

    SDL_FRect outer = { r->x - 1, r->y - 1, r->w + 2, r->h + 2 };
    SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
    SDL_RenderRect(ren, &outer);
    SDL_SetRenderDrawColor(ren, 255, 255, 255, 255);
    SDL_RenderRect(ren, r);

    if (b->op == B_DRAW) return;
    /* handles at corners and edge midpoints */
    float xs[3] = { r->x, r->x + r->w * 0.5f, r->x + r->w };
    float ys[3] = { r->y, r->y + r->h * 0.5f, r->y + r->h };
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++) {
            if (i == 1 && j == 1) continue;
            SDL_FRect hb = { xs[i] - 3, ys[j] - 3, 7, 7 };
            SDL_SetRenderDrawColor(ren, 255, 255, 255, 255);
            SDL_RenderFillRect(ren, &hb);
            SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
            SDL_RenderRect(ren, &hb);
        }
}

/* Zoom the view so the box fills the window. */
static void zoom_to_box(App *a, const SDL_FRect *r)
{
    push_history(a);
    double ncx = view_re(&a->view, r->x + r->w * 0.5 - 0.5);
    double ncy = view_im(&a->view, r->y + r->h * 0.5 - 0.5);
    a->view.scale *= r->w / a->view.w;
    a->view.cx = ncx; a->view.cy = ncy;
}

int main(int argc, char **argv)
{
    int W = 800, H = 600;
    int demo = 0, quick = 0;
    double scx = 0, scy = 0, swidth = 0;
    const char *demo_csv = "results/frame_stages.csv";
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--size") && i + 1 < argc)
            sscanf(argv[++i], "%dx%d", &W, &H);
        else if (!strcmp(argv[i], "--center") && i + 1 < argc)
            sscanf(argv[++i], "%lf,%lf", &scx, &scy);
        else if (!strcmp(argv[i], "--width") && i + 1 < argc)
            swidth = atof(argv[++i]);
        else if (!strcmp(argv[i], "--quick")) quick = 1;
        else if (!strcmp(argv[i], "--demo")) {
            demo = 1;
            if (i + 1 < argc && argv[i + 1][0] != '-') demo_csv = argv[++i];
        }
    }
    /* fixed views for --demo: centre x, centre y, width of the view */
    static const double demo_views[][3] = {
        { -0.75,               0.0,               3.5    },
        { -0.743643887037151,  0.131825904205330, 0.01   },
        { -0.7453,             0.1127,            0.0065 },
        { -0.16070135,         1.0375665,         0.012  },
        { -0.7436438870371587, 0.1318259042053120, 2e-11 },
    };
    const int n_demo = (int)(sizeof demo_views / sizeof demo_views[0]);
    int demo_i = 0;
    FILE *demo_out = NULL;
    if (demo) {
        demo_out = fopen(demo_csv, "w");
        if (demo_out)
            fprintf(demo_out, "variant,view,width,height,maxiter,compute_ms,"
                              "color_ms,upload_ms,draw_ms,present_ms\n");
    }
    const float aspect = (float)W / H;

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return 1;
    }
    /* window: the picture's size, scaled down to fit the screen if needed
     * (on a Retina screen a W x H picture fills W/2 x H/2 points) */
    int ww = W, wh = H;
    {
        SDL_Rect ub;
        if (SDL_GetDisplayUsableBounds(SDL_GetPrimaryDisplay(), &ub)) {
            float d = SDL_GetDisplayContentScale(SDL_GetPrimaryDisplay());
            if (d < 1) d = 1;
            if (W > 800) { ww = (int)(W / d); wh = (int)(H / d); }   /* 1:1 pixels */
            if (ww < 800 && W >= 800) { ww = 800; wh = 800 * H / W; }
            float f = fminf(0.95f * ub.w / ww, 0.92f * ub.h / wh);
            if (f < 1) { ww = (int)(ww * f); wh = (int)(wh * f); }
        }
    }
    SDL_Window *win = SDL_CreateWindow("Mandelbrot", ww, wh, SDL_WINDOW_HIGH_PIXEL_DENSITY);
    SDL_Renderer *ren = win ? SDL_CreateRenderer(win, NULL) : NULL;
    if (!ren) { fprintf(stderr, "SDL: %s\n", SDL_GetError()); return 1; }
    SDL_SetRenderLogicalPresentation(ren, W, H, SDL_LOGICAL_PRESENTATION_LETTERBOX);
    SDL_SetRenderVSync(ren, 1);
    SDL_Texture *tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGB24,
                                         SDL_TEXTUREACCESS_STREAMING, W, H);

    SDL_Cursor *cursors[SDL_SYSTEM_CURSOR_COUNT];
    for (int i = 0; i < SDL_SYSTEM_CURSOR_COUNT; i++)
        cursors[i] = SDL_CreateSystemCursor((SDL_SystemCursor)i);
    SDL_SystemCursor cur_cursor = SDL_SYSTEM_CURSOR_DEFAULT;

    App a = {0};
    view_default(&a.view, W, H);
    if (swidth > 0) { a.view.cx = scx; a.view.cy = scy; a.view.scale = swidth / W; }
    a.period = 6.0;          /* sqrt-iterations per palette cycle */
    a.auto_iter = 1;
    a.iters = malloc(sizeof(float) * W * H);
    a.rgb = malloc((size_t)W * H * 3);

    help();
    int need_compute = 1, need_color = 1, running = 1, need_exact = 0;
    double last_change = 0;      /* when the view last changed */
    Box box = {0};
    float mouse_x = W / 2.0f, mouse_y = H / 2.0f;
    double pinch = 1.0;
    int shot = 0;

    while (running) {
        if (demo && need_compute) {
            const double *d = demo_views[demo_i];
            a.view.cx = d[0]; a.view.cy = d[1]; a.view.scale = d[2] / W;
        }
        int new_frame = need_compute || need_color;
        double t0, t1;
        if (demo) {
            if (need_compute) { recompute(&a); need_color = 1; }
        } else if (need_compute ||
                   (need_exact && (now_sec() - last_change) * 1e3 >= STILL_MS)) {
            /* quick picture while the view moves, exact one when it stands */
            render(&a, quick && need_compute);
            if (need_compute) last_change = now_sec();
            need_exact = !a.exact;
            need_color = 0;
            a.color_ms = 0;
            t1 = now_sec();
            SDL_UpdateTexture(tex, NULL, a.rgb, W * 3);
            a.upload_ms = (now_sec() - t1) * 1e3;
            update_title(win, &a);
            new_frame = 1;
        }
        if (need_color) {
            t0 = now_sec();
            recolor(&a, demo);
            t1 = now_sec(); a.color_ms = (t1 - t0) * 1e3;
            SDL_UpdateTexture(tex, NULL, a.rgb, W * 3);
            a.upload_ms = (now_sec() - t1) * 1e3;
            update_title(win, &a);
        }
        need_compute = need_color = 0;

        t0 = now_sec();
        SDL_RenderClear(ren);
        SDL_RenderTexture(ren, tex, NULL, NULL);
        if (box.shown) draw_box(ren, &box, W, H);
        if (!demo && beyond_double(&a)) draw_warning(ren, win, &a, W);
        t1 = now_sec();
        const char *snap = getenv("MANDEL_WINDOW_PNG");
        if (snap && !demo && a.exact && !need_exact) {
            SDL_Surface *sf = SDL_RenderReadPixels(ren, NULL);
            SDL_Surface *rgb = sf ? SDL_ConvertSurface(sf, SDL_PIXELFORMAT_RGB24) : NULL;
            if (rgb) {
                uint8_t *buf = malloc((size_t)rgb->w * rgb->h * 3);
                for (int y = 0; y < rgb->h; y++)
                    memcpy(buf + (size_t)y * rgb->w * 3, (uint8_t *)rgb->pixels + y * rgb->pitch, rgb->w * 3);
                if (save_png(snap, buf, rgb->w, rgb->h) == 0) printf("saved window %s\n", snap);
                free(buf);
                SDL_DestroySurface(rgb);
            }
            if (sf) SDL_DestroySurface(sf);
            running = 0;
        }
        SDL_RenderPresent(ren);   /* includes waiting for the display (vsync) */
        if (new_frame) {
            a.draw_ms = (t1 - t0) * 1e3;
            a.present_ms = (now_sec() - t1) * 1e3;
            printf("  stages: %s %.2f ms | colour %.2f ms | upload %.2f ms"
                   " | draw %.2f ms | present %.2f ms\n",
                   demo ? "compute" : "compute+colour", a.last_ms,
                   a.color_ms, a.upload_ms, a.draw_ms, a.present_ms);
        }

        SDL_Event e;
        if (demo) {
            if (new_frame && demo_out)
                fprintf(demo_out, "%s,%d,%d,%d,%d,%.3f,%.3f,%.3f,%.3f,%.3f\n",
                        mandel_variant, demo_i, W, H, a.view.maxiter, a.last_ms,
                        a.color_ms, a.upload_ms, a.draw_ms, a.present_ms);
            while (SDL_PollEvent(&e))
                if (e.type == SDL_EVENT_QUIT) running = 0;
            if (++demo_i >= n_demo) running = 0;
            need_compute = 1;
            continue;
        }
        /* with an inexact picture on screen, wait at most STILL_MS: if
         * nothing happens by then the view stands still -> exact picture */
        int wait = -1;
        if (need_exact) {
            wait = STILL_MS - (int)((now_sec() - last_change) * 1e3);
            if (wait < 1) wait = 1;
        }
        if (!SDL_WaitEventTimeout(&e, wait)) continue;
        do {
            SDL_ConvertEventToRenderCoordinates(ren, &e);
            switch (e.type) {
            case SDL_EVENT_QUIT: running = 0; break;

            case SDL_EVENT_MOUSE_BUTTON_DOWN: {
                float x = e.button.x, y = e.button.y;
                if (e.button.button == SDL_BUTTON_RIGHT) {
                    if (box.shown) box.shown = 0;
                    else if (a.nhist) { a.view = a.hist[--a.nhist]; need_compute = 1; }
                    break;
                }
                if (e.button.button != SDL_BUTTON_LEFT) break;
                int h = box.shown ? hit_box(&box, x, y) : 0;
                if (h == H_INSIDE && e.button.clicks >= 2) {
                    zoom_to_box(&a, &box.r);
                    box.shown = 0; box.op = B_NONE; need_compute = 1;
                } else if (h == H_INSIDE) {
                    box.op = B_MOVE;
                } else if (h) {
                    box.op = B_RESIZE; box.handle = h;
                } else {                     /* start a new box */
                    box.op = B_DRAW; box.shown = 1;
                    box.r = (SDL_FRect){ x, y, 0, 0 };
                }
                box.sx = x; box.sy = y; box.r0 = box.r;
                break;
            }
            case SDL_EVENT_MOUSE_MOTION: {
                float x = e.motion.x, y = e.motion.y;
                mouse_x = x; mouse_y = y;
                if (box.op == B_DRAW) {
                    box.r = corner_box(aspect, box.sx, box.sy, x, y);
                } else if (box.op == B_MOVE) {
                    box.r.x = box.r0.x + (x - box.sx);
                    box.r.y = box.r0.y + (y - box.sy);
                } else if (box.op == B_RESIZE) {
                    box.r = resize_box(&box, aspect, x, y);
                }
                /* pointer shape tells what a drag would do */
                SDL_SystemCursor want = box.op == B_RESIZE ? cursor_for(box.handle)
                                      : box.op == B_MOVE ? SDL_SYSTEM_CURSOR_MOVE
                                      : box.op == B_DRAW ? SDL_SYSTEM_CURSOR_CROSSHAIR
                                      : cursor_for(box.shown ? hit_box(&box, x, y) : 0);
                if (want != cur_cursor) { SDL_SetCursor(cursors[want]); cur_cursor = want; }
                break;
            }
            case SDL_EVENT_MOUSE_BUTTON_UP:
                if (e.button.button == SDL_BUTTON_LEFT && box.op != B_NONE) {
                    /* a click without a real drag removes a fresh box */
                    if (box.op == B_DRAW &&
                        fabsf(e.button.x - box.sx) < 4 && fabsf(e.button.y - box.sy) < 4)
                        box.shown = 0;
                    box.op = B_NONE;
                }
                break;
            case SDL_EVENT_MOUSE_WHEEL:
                if (e.wheel.y != 0 && box.op == B_NONE) {
                    push_history(&a);
                    zoom_at(&a, e.wheel.mouse_x, e.wheel.mouse_y,
                            pow(1.15, e.wheel.y));
                    box.shown = 0;
                    need_compute = 1;
                }
                break;
            case SDL_EVENT_PINCH_BEGIN: pinch = 1.0; break;
            case SDL_EVENT_PINCH_UPDATE: pinch *= e.pinch.scale; break;
            case SDL_EVENT_PINCH_END:
                if (fabs(pinch - 1.0) > 0.02 && box.op == B_NONE) {
                    push_history(&a);
                    zoom_at(&a, mouse_x, mouse_y, pinch);
                    box.shown = 0;
                    need_compute = 1;
                }
                pinch = 1.0;
                break;

            case SDL_EVENT_KEY_DOWN: {
                SDL_Keycode k = e.key.key;
                int shift = (e.key.mod & SDL_KMOD_SHIFT) != 0;
                if (k == SDLK_ESCAPE) {
                    if (box.shown) { box.shown = 0; box.op = B_NONE; }
                    else running = 0;
                } else if (k == SDLK_Q) running = 0;
                else if ((k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE)
                         && box.shown && box.op == B_NONE) {
                    zoom_to_box(&a, &box.r);
                    box.shown = 0; need_compute = 1;
                } else if (k == SDLK_C) {
                    a.palette += shift ? -1 : 1;
                    a.palette = (a.palette + palette_count()) % palette_count();
                    need_color = 1;
                } else if (k == SDLK_LEFTBRACKET) { a.period /= 1.25; need_color = 1; }
                else if (k == SDLK_RIGHTBRACKET) { a.period *= 1.25; need_color = 1; }
                else if (k == SDLK_O) { a.offset = fmod(a.offset + 0.05, 1.0); need_color = 1; }
                else if (k == SDLK_EQUALS || k == SDLK_PLUS || k == SDLK_KP_PLUS) {
                    a.auto_iter = 0; a.view.maxiter = a.view.maxiter * 3 / 2; need_compute = 1;
                } else if (k == SDLK_MINUS || k == SDLK_KP_MINUS) {
                    a.auto_iter = 0; a.view.maxiter = a.view.maxiter * 2 / 3;
                    if (a.view.maxiter < 16) a.view.maxiter = 16;
                    need_compute = 1;
                } else if (k == SDLK_A) { a.auto_iter = !a.auto_iter; need_compute = 1; }
                else if (k == SDLK_R) {
                    push_history(&a); view_default(&a.view, W, H);
                    box.shown = 0; need_compute = 1;
                } else if (k == SDLK_BACKSPACE && a.nhist) {
                    a.view = a.hist[--a.nhist]; box.shown = 0; need_compute = 1;
                } else if (k == SDLK_S) {
                    char name[64];
                    snprintf(name, sizeof name, "mandel_%03d.png", shot++);
                    if (save_png(name, a.rgb, W, H) == 0) printf("saved %s\n", name);
                    else fprintf(stderr, "could not save %s\n", name);
                } else if (k == SDLK_H) help();
                break;
            }
            }
        } while (SDL_PollEvent(&e));
    }

    if (demo_out) { fclose(demo_out); printf("wrote %s\n", demo_csv); }
    for (int i = 0; i < SDL_SYSTEM_CURSOR_COUNT; i++)
        if (cursors[i]) SDL_DestroyCursor(cursors[i]);
    free(a.iters); free(a.rgb);
    SDL_DestroyTexture(tex);
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
