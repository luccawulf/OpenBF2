// [CHOSEN, not recovered] iOS port: see IosMetalView.h. Built with ARC.
#include "IosMetalView.h"

#import <Metal/Metal.h>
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

void* createMetalView(SDL_Window* window, int width, int height)
{
    @autoreleasepool {
        UIWindow* uiwindow = (__bridge UIWindow*)SDL_GetPointerProperty(SDL_GetWindowProperties(window),
            SDL_PROP_WINDOW_UIKIT_WINDOW_POINTER, nullptr);
        if (!uiwindow) {
            std::fprintf(stderr, "[iOS] no UIKit window for the Metal view\n");
            return nullptr;
        }
        // The renderer needs the view inside a visible window (MetalBridge.mm renderable): show the
        // window and lay it out first, so its root view is in it.
        [uiwindow makeKeyAndVisible];
        [uiwindow layoutIfNeeded];
        UIView* parent = uiwindow.rootViewController.view ? uiwindow.rootViewController.view : uiwindow;
        OpenBF2MetalView* view = [[OpenBF2MetalView alloc] initWithFrame:parent.bounds];
        view.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
        view.userInteractionEnabled = NO;
        view.opaque = YES;
        view.backgroundColor = UIColor.blackColor;
        CAMetalLayer* layer = (CAMetalLayer*)view.layer;
        layer.pixelFormat = MTLPixelFormatBGRA8Unorm;
        layer.opaque = YES;
        layer.contentsGravity = kCAGravityResize;
        layer.contentsScale = 1.0;
        // The game's back buffer, as the Mac host's layer starts; the renderer's reset keeps it.
        layer.drawableSize = CGSizeMake(width > 0 ? width : 800, height > 0 ? height : 600);
        [parent addSubview:view];
        if (!view.window) {
            // The root view is not in the window yet: put the view on the window itself, in front.
            [view removeFromSuperview];
            view.frame = uiwindow.bounds;
            [uiwindow addSubview:view];
            [uiwindow bringSubviewToFront:view];
        }
        std::printf("[iOS] Metal view %.0f x %.0f points (screen scale %.1f), drawable %.0f x %.0f, %s\n",
            view.bounds.size.width, view.bounds.size.height, uiwindow.screen.nativeScale,
            layer.drawableSize.width, layer.drawableSize.height,
            !view.window ? "NOT in a window" : view.superview == uiwindow ? "on the window" : "on the root view");
        std::fflush(stdout);
        return (__bridge_retained void*)view;
    }
}

void setPadPointer(void* handle, bool visible, float x, float y)
{
    if (!handle) return;
    static CAShapeLayer* pointer = nil;
    static bool shown = false;
    if (!visible && !shown) return;
    @autoreleasepool {
        UIView* view = (__bridge UIView*)handle;
        if (!pointer) {
            // An arrow pointer, white with a dark outline, its tip at the layer's origin.
            UIBezierPath* arrow = [UIBezierPath bezierPath];
            [arrow moveToPoint:CGPointMake(0, 0)];
            [arrow addLineToPoint:CGPointMake(0, 19)];
            [arrow addLineToPoint:CGPointMake(4.5, 14.5)];
            [arrow addLineToPoint:CGPointMake(8, 22)];
            [arrow addLineToPoint:CGPointMake(11, 20.5)];
            [arrow addLineToPoint:CGPointMake(7.5, 13.5)];
            [arrow addLineToPoint:CGPointMake(13.5, 13.5)];
            [arrow closePath];
            pointer = [CAShapeLayer layer];
            pointer.path = arrow.CGPath;
            pointer.fillColor = UIColor.whiteColor.CGColor;
            pointer.strokeColor = [UIColor colorWithWhite:0.1 alpha:1.0].CGColor;
            pointer.lineWidth = 1.5;
            pointer.anchorPoint = CGPointZero;
            pointer.bounds = CGRectMake(0, 0, 14, 22);
            pointer.zPosition = 1000;
            pointer.contentsScale = UIScreen.mainScreen.nativeScale;
        }
        [CATransaction begin];
        [CATransaction setDisableActions:YES];
        if (pointer.superlayer != view.layer) [view.layer addSublayer:pointer];
        pointer.hidden = !visible;
        pointer.position = CGPointMake(x * view.bounds.size.width, y * view.bounds.size.height);
        [CATransaction commit];
        shown = visible;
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

namespace {
// The bar's own buttons, kept the first time they are removed, to give back.
NSArray* s_leadingGroups = nil;
NSArray* s_trailingGroups = nil;

void assistTextFields(UIView* view, bool on)
{
    if ([view isKindOfClass:[UITextField class]]) {
        UITextField* field = (UITextField*)view;
        UITextInputAssistantItem* item = field.inputAssistantItem;
        if (!s_leadingGroups) { s_leadingGroups = item.leadingBarButtonGroups ?: @[]; s_trailingGroups = item.trailingBarButtonGroups ?: @[]; }
        field.autocorrectionType = on ? UITextAutocorrectionTypeYes : UITextAutocorrectionTypeNo;
        field.spellCheckingType = on ? UITextSpellCheckingTypeYes : UITextSpellCheckingTypeNo;
        field.smartQuotesType = UITextSmartQuotesTypeNo;
        field.smartDashesType = UITextSmartDashesTypeNo;
        if (@available(iOS 17.0, *)) field.inlinePredictionType = on ? UITextInlinePredictionTypeDefault : UITextInlinePredictionTypeNo;
        item.leadingBarButtonGroups = on ? s_leadingGroups : @[];
        item.trailingBarButtonGroups = on ? s_trailingGroups : @[];
        if (field.isFirstResponder) [field reloadInputViews];
    }
    for (UIView* child in view.subviews) assistTextFields(child, on);
}
} // namespace

void setTextAssist(SDL_Window* window, bool on)
{
    @autoreleasepool {
        UIWindow* uiwindow = (__bridge UIWindow*)SDL_GetPointerProperty(SDL_GetWindowProperties(window),
            SDL_PROP_WINDOW_UIKIT_WINDOW_POINTER, nullptr);
        if (uiwindow) assistTextFields(uiwindow, on);
    }
}

int screenMaxRefresh()
{
    @autoreleasepool {
        const NSInteger hz = UIScreen.mainScreen.maximumFramesPerSecond;
        return hz >= 30 ? static_cast<int>(hz) : 60;
    }
}

} // namespace openbf2ios
