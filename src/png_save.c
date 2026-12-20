/* png_save.c - write a 24-bit RGB buffer as PNG with macOS ImageIO
 * (no extra libraries needed).                                         */
#include <string.h>
#include <CoreFoundation/CoreFoundation.h>
#include <CoreGraphics/CoreGraphics.h>
#include <ImageIO/ImageIO.h>
#include "mandel.h"

int save_png(const char *path, const uint8_t *rgb, int w, int h)
{
    int ok = 0;
    CGColorSpaceRef cs = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGDataProviderRef dp = CGDataProviderCreateWithData(NULL, rgb, (size_t)w * h * 3, NULL);
    CGImageRef img = CGImageCreate(w, h, 8, 24, (size_t)w * 3, cs,
                                   kCGBitmapByteOrderDefault | kCGImageAlphaNone,
                                   dp, NULL, false, kCGRenderingIntentDefault);
    CFURLRef url = CFURLCreateFromFileSystemRepresentation(
        NULL, (const UInt8 *)path, (CFIndex)strlen(path), false);
    CGImageDestinationRef dst = url && img
        ? CGImageDestinationCreateWithURL(url, CFSTR("public.png"), 1, NULL) : NULL;
    if (dst) {
        CGImageDestinationAddImage(dst, img, NULL);
        ok = CGImageDestinationFinalize(dst);
        CFRelease(dst);
    }
    if (url) CFRelease(url);
    if (img) CGImageRelease(img);
    CGDataProviderRelease(dp);
    CGColorSpaceRelease(cs);
    return ok ? 0 : -1;
}
