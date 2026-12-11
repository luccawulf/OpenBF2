// [CHOSEN, not recovered] iOS port (ios/README.md): a game controller as BF2's keyboard and mouse.
//
// BF2's controls are built around the keyboard and the mouse (infantry look is mouse-only), so the
// iOS host turns the first controller into the same key, button, motion and wheel events a
// keyboard and mouse send. It works in every control map and follows the player's own key
// bindings for the keys it presses.
//
// In battle (the mouse captured for looking): left stick W/A/S/D, right stick looks, RT fires
// (left button), LT zooms / alt fire (right button), A jump (Space), B crouch (Left Ctrl),
// X reload (R), Y enter/exit (E), LB commo rose (Q), RB toggle weapon (F), left stick click sprint
// (Left Shift), right stick click prone (Z), D-pad up/down previous/next weapon (wheel),
// D-pad left/right seat 1/2 (F1/F2), View scoreboard (Tab), Menu Esc.
// Pointer screens (menus, spawn, map): left stick moves a pointer, right stick scrolls, A clicks,
// B right-clicks (pressing A or B twice quickly is a double-click, as in the Create Game map
// list), D-pad arrow keys, Menu Esc, View Tab.
#pragma once

struct SDL_Gamepad;

namespace openbf2ios {

class PadSink
{
public:
    virtual void padKey(unsigned char dik, bool down) = 0;
    // clicks: 1, or 2 for the second press of a double-click (as a mouse reports it).
    virtual void padButton(int button, bool down, float x, float y, int clicks) = 0;
    virtual void padMotion(float dx, float dy, float x, float y) = 0;
    virtual void padWheel(int delta) = 0;
protected:
    ~PadSink() {}
};

struct PadSettings
{
    float lookSpeed = 1.0f;     // pad.lookSpeed in OpenBF2-options.txt
    float pointerSpeed = 1.0f;  // pad.pointerSpeed
    bool  invertLook = false;   // pad.invertLook
};
// The settings read from the options file (IosLaunch.cpp).
PadSettings& padSettings();

class PadMapper
{
public:
    // Once per event pump. `pad` may be null (no controller). `captured`: in battle with the mouse
    // captured for looking; otherwise a pointer screen. width/height: the game's client size.
    void frame(SDL_Gamepad* pad, bool captured, int width, int height, PadSink& sink);
    // A real mouse moved or clicked: the pad pointer follows it and hides.
    void mouseUsed(float x, float y);
    bool pointerVisible() const { return m_pointerVisible; }
    float pointerX() const { return m_x; }
    float pointerY() const { return m_y; }

private:
    void releaseAll(PadSink& sink);
    void setKey(int slot, unsigned char dik, bool down, PadSink& sink);
    void setButton(int slot, int button, bool down, PadSink& sink);

    enum { KeySlots = 24, ButtonSlots = 2 };
    unsigned char m_keyDik[KeySlots] = {};
    bool m_keyDown[KeySlots] = {};
    bool m_buttonDown[ButtonSlots] = {};
    bool m_captured = false, m_hadPad = false, m_pointerVisible = false, m_started = false;
    float m_x = 0, m_y = 0, m_lookRemX = 0, m_lookRemY = 0, m_scroll = 0;
    int m_width = 0, m_height = 0;
    unsigned long long m_lastNs = 0;
    unsigned long long m_lastClickNs[ButtonSlots] = {};
    float m_lastClickX[ButtonSlots] = {}, m_lastClickY[ButtonSlots] = {};
    int m_clicks[ButtonSlots] = {1, 1};
    unsigned m_dpadPrevious = 0;
    int m_logged = 0;
};

} // namespace openbf2ios
