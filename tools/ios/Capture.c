// ImageIO defines its own Point, so keep it out of the engine translation unit.
#include <CoreGraphics/CoreGraphics.h>
#include <ImageIO/ImageIO.h>
#include "DFMetalGL.h"
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>

bool writeFrame(const char *directory, const char *name, unsigned char *pixels, int width, int height) {
    char path[PATH_MAX];
    int n = snprintf(path,sizeof path,"%s/%s.png",directory,name);
    if (n <= 0 || n >= (int)sizeof path || !dfMetalReadBGRA(pixels,width,height)) return false;
    CFURLRef url = CFURLCreateFromFileSystemRepresentation(NULL,(const UInt8 *)path,n,false);
    CGImageDestinationRef out = url ? CGImageDestinationCreateWithURL(url,CFSTR("public.png"),1,NULL) : NULL;
    CGColorSpaceRef rgb = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGDataProviderRef data = CGDataProviderCreateWithData(NULL,pixels,(size_t)width*height*4,NULL);
    CGImageRef image = CGImageCreate(width,height,8,32,width*4,rgb,
                                    kCGBitmapByteOrder32Little|kCGImageAlphaNoneSkipFirst,
                                    data,NULL,false,kCGRenderingIntentDefault);
    bool ok = false;
    if (image && out) {
        CGImageDestinationAddImage(out,image,NULL);
        ok = CGImageDestinationFinalize(out);
    }
    if (image) CGImageRelease(image);
    if (data) CGDataProviderRelease(data);
    if (rgb) CGColorSpaceRelease(rgb);
    if (out) CFRelease(out);
    if (url) CFRelease(url);
    return ok;
}
