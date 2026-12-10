// [CHOSEN, not recovered] iOS port: see IosMetalView.h. Built with ARC.
#include "IosMetalView.h"

#import <QuartzCore/CAMetalLayer.h>
#import <UIKit/UIKit.h>
#include <SDL3/SDL.h>

#include <cmath>
#include <cstdio>

@interface OpenBF2MetalView : UIView
@end

@implementation OpenBF2MetalView
+ (Class)layerClass
{
    return [CAMetalLayer class];
}
@end

namespace openbf2ios {

void* createMetalView(SDL_Window* window)
{
    @autoreleasepool {
        UIWindow* uiwindow = (__bridge UIWindow*)SDL_GetPointerProperty(SDL_GetWindowProperties(window),
            SDL_PROP_WINDOW_UIKIT_WINDOW_POINTER, nullptr);
        UIView* parent = uiwindow.rootViewController.view ? uiwindow.rootViewController.view : uiwindow;
        if (!parent) {
            std::fprintf(stderr, "[iOS] no UIKit window for the Metal view\n");
            return nullptr;
        }
        OpenBF2MetalView* view = [[OpenBF2MetalView alloc] initWithFrame:parent.bounds];
        view.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
        view.userInteractionEnabled = NO;
        view.opaque = YES;
        view.backgroundColor = UIColor.blackColor;
        CAMetalLayer* layer = (CAMetalLayer*)view.layer;
        layer.contentsGravity = kCAGravityResize;
        layer.contentsScale = uiwindow.screen.nativeScale;
        [parent addSubview:view];
        std::printf("[iOS] Metal view %.0f x %.0f points, screen scale %.1f\n", view.bounds.size.width,
            view.bounds.size.height, uiwindow.screen.nativeScale);
        std::fflush(stdout);
        return (__bridge_retained void*)view;
    }
}

void destroyMetalView(void* handle)
{
    if (!handle) return;
    @autoreleasepool {
        UIView* view = (__bridge_transfer UIView*)handle;
        [view removeFromSuperview];
    }
}

void screenSizes(int& pointsWide, int& pointsHigh, int& pixelsWide, int& pixelsHigh)
{
    @autoreleasepool {
        UIScreen* screen = UIScreen.mainScreen;
        CGSize points = screen.bounds.size;
        // The game runs in landscape: the long side is the width.
        if (points.height > points.width) points = CGSizeMake(points.height, points.width);
        const CGFloat scale = screen.nativeScale;
        pointsWide = static_cast<int>(std::lround(points.width));
        pointsHigh = static_cast<int>(std::lround(points.height));
        pixelsWide = static_cast<int>(std::lround(points.width * scale));
        pixelsHigh = static_cast<int>(std::lround(points.height * scale));
    }
}

} // namespace openbf2ios
