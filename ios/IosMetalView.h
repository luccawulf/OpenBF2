// [CHOSEN, not recovered] iOS port (ios/README.md): the view the Metal renderer draws into.
//
// A UIView whose layer is a CAMetalLayer, laid over SDL3's window view. Unlike SDL's own Metal
// view (SDL_Metal_CreateView), it never sets the layer's drawable size itself: the renderer
// (Platform/Gfx/Metal/MetalBridge.mm, reset) sets it to the game's resolution, and the layer
// scales that to the screen. It takes no touches or clicks, so they reach SDL's view below.
#pragma once

struct SDL_Window;

namespace openbf2ios {

// Creates the view over the window's root view, its drawable sized to the game's width x height
// (as the Mac host sizes its layer); null on failure. The result is a retained UIView* (bridged),
// owned until destroyMetalView.
void* createMetalView(SDL_Window* window, int width, int height);
void destroyMetalView(void* view);
// The controller's pointer on pointer screens (ios/IosPad.h): shown at x, y (0..1 of the view)
// over the game's picture, or hidden.
void setPadPointer(void* view, bool visible, float x, float y);
// The screen's size in points and in pixels (the iPad Pro 10.5: 1112 x 834 and 2224 x 1668).
void screenSizes(int& pointsWide, int& pointsHigh, int& pixelsWide, int& pixelsHigh);
// SDL's hidden text field with iPadOS's suggestion bar, autocorrection and predictions (on: while
// the game takes text) or without them (off: typing stays on only so a keyboard's keys arrive).
void setTextAssist(SDL_Window* window, bool on);
// The screen's highest refresh rate (120 on ProMotion screens, else 60).
int screenMaxRefresh();

} // namespace openbf2ios
