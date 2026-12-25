/* input_pileup_test.c - performance baseline: feed the viewer 100 scroll steps 20 ms apart (2 s) and see how many
 * pictures it computes and how long after the last step the last picture is
 * done (input must not pile up during slow pictures). Build and run:
 *   make bin/viewer_perf_baseline
 *   clang -std=c17 -O2 -I src -I /opt/homebrew/include -c tools/input_pileup_test.c -o build/pileup.o
 *   clang build/pileup.o build/compute_perf_baseline.o build/mandel_block_v8.o build/palette.o \
 *         build/png_save.o -o build/pileup_test -L/opt/homebrew/lib -lSDL3 -framework CoreFoundation \
 *         -framework CoreGraphics -framework ImageIO -framework Metal -framework Foundation
 *   build/pileup_test [--quick] --size 2048x1536 --center -0.7436438870371587,0.1318259042053120 --width 2e-11
 */
#include <pthread.h>
#include <unistd.h>
#include <SDL3/SDL.h>
double now_sec(void);
static double t_last;
static void *feeder(void *arg)
{
    (void)arg;
    sleep(3);
    int n; SDL_Window **ws = SDL_GetWindows(&n);
    SDL_WindowID id = (n > 0) ? SDL_GetWindowID(ws[0]) : 0;
    for (int i = 0; i < 100; i++) {
        SDL_Event e = {0};
        e.type = SDL_EVENT_MOUSE_WHEEL; e.wheel.windowID = id;
        e.wheel.y = 0.2f; e.wheel.mouse_x = 300; e.wheel.mouse_y = 200;
        SDL_PushEvent(&e);
        t_last = now_sec();
        usleep(20000);
    }
    fprintf(stdout, "FEED_END %.3f\n", t_last); fflush(stdout);
    sleep(4);
    SDL_Event q = {0}; q.type = SDL_EVENT_QUIT; SDL_PushEvent(&q);
    return NULL;
}
#define main viewer_main
#include "../src/viewer.c"
#undef main
int main(int argc, char **argv)
{
    pthread_t th; pthread_create(&th, NULL, feeder, NULL);
    return viewer_main(argc, argv);
}
