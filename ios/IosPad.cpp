// [CHOSEN, not recovered] iOS port: see IosPad.h.
#include "IosPad.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace openbf2ios {
namespace {

// BF2's DirectInput key codes (Platform/Host/KeyMap.cpp).
enum : unsigned char {
    kEsc = 1, kTab = 15, kQ = 16, kW = 17, kE = 18, kR = 19, kLeftCtrl = 29, kA = 30, kS = 31, kD = 32,
    kF = 33, kLeftShift = 42, kZ = 44, kSpace = 57, kF1 = 59, kF2 = 60,
    kUp = 200, kLeft = 203, kRight = 205, kDown = 208
};
// Key slots: what each pad control presses (one key per slot, released when the control lets go).
enum {
    SlotW, SlotA, SlotS, SlotD, SlotJump, SlotCrouch, SlotReload, SlotUse, SlotRose, SlotToggle,
    SlotSprint, SlotProne, SlotSeat1, SlotSeat2, SlotTab, SlotEsc, SlotUp, SlotDown, SlotLeft, SlotRight
};

float axis(SDL_Gamepad* pad, SDL_GamepadAxis which)
{
    const int v = SDL_GetGamepadAxis(pad, which);
    return v / (v < 0 ? 32768.0f : 32767.0f);
}
bool button(SDL_Gamepad* pad, SDL_GamepadButton which) { return SDL_GetGamepadButton(pad, which); }

// A stick or trigger with a dead zone, rescaled to 0..1 and squared for fine control near the centre.
float shaped(float magnitude, float deadZone)
{
    if (magnitude <= deadZone) return 0.0f;
    const float t = std::min(1.0f, (magnitude - deadZone) / (1.0f - deadZone));
    return t * t;
}
// Press above 0.5, release below 0.35, so a stick resting near the threshold doesn't flicker.
bool held(float value, bool wasDown) { return wasDown ? value > 0.35f : value > 0.5f; }

} // namespace

PadSettings& padSettings()
{
    static PadSettings settings;
    return settings;
}

void PadMapper::setKey(int slot, unsigned char dik, bool down, PadSink& sink)
{
    if (m_keyDown[slot] == down && (!down || m_keyDik[slot] == dik)) return;
    if (m_keyDown[slot]) sink.padKey(m_keyDik[slot], false);
    m_keyDown[slot] = down;
    m_keyDik[slot] = dik;
    if (down) sink.padKey(dik, true);
}

void PadMapper::setButton(int slot, int mouseButton, bool down, PadSink& sink)
{
    if (m_buttonDown[slot] == down) return;
    m_buttonDown[slot] = down;
    const float x = m_captured ? m_width * 0.5f : m_x, y = m_captured ? m_height * 0.5f : m_y;
    if (down) {
        // A second press within 400 ms near the first is a double-click, as a mouse's would be.
        const unsigned long long now = SDL_GetTicksNS();
        const float dx = x - m_lastClickX[slot], dy = y - m_lastClickY[slot];
        const float near = 0.02f * std::max(m_width, m_height);
        const bool second = !m_captured && m_clicks[slot] == 1 && m_lastClickNs[slot] &&
                            now - m_lastClickNs[slot] < 400000000ull && dx * dx + dy * dy <= near * near;
        m_clicks[slot] = second ? 2 : 1;
        m_lastClickNs[slot] = second ? 0 : now;
        m_lastClickX[slot] = x;
        m_lastClickY[slot] = y;
    }
    sink.padButton(mouseButton, down, x, y, m_clicks[slot]);
}

void PadMapper::releaseAll(PadSink& sink)
{
    for (int i = 0; i < KeySlots; ++i) setKey(i, m_keyDik[i], false, sink);
    for (int i = 0; i < ButtonSlots; ++i) setButton(i, i, false, sink);
    m_lookRemX = m_lookRemY = m_scroll = 0;
}

void PadMapper::mouseUsed(float x, float y)
{
    m_x = x;
    m_y = y;
    m_pointerVisible = false;
}

void PadMapper::frame(SDL_Gamepad* pad, bool captured, int width, int height, PadSink& sink)
{
    const unsigned long long now = SDL_GetTicksNS();
    const float dt = m_lastNs ? std::min(0.1f, float(double(now - m_lastNs) * 1e-9)) : 0.0f;
    m_lastNs = now;
    if (width > 0 && height > 0 && (width != m_width || height != m_height)) {
        // Keep the pointer at the same place on screen across resolution changes.
        if (m_width > 0 && m_height > 0) { m_x *= float(width) / m_width; m_y *= float(height) / m_height; }
        else { m_x = width * 0.5f; m_y = height * 0.5f; }
        m_width = width;
        m_height = height;
    }
    if (!pad) {
        if (m_hadPad) { releaseAll(sink); m_pointerVisible = false; std::fprintf(stderr, "[iOS pad] controller gone\n"); }
        m_hadPad = false;
        return;
    }
    if (!m_hadPad) {
        m_hadPad = true;
        std::fprintf(stderr, "[iOS pad] controller: %s\n", SDL_GetGamepadName(pad) ? SDL_GetGamepadName(pad) : "?");
    }
    if (captured != m_captured || !m_started) {
        releaseAll(sink);
        m_captured = captured;
        m_started = true;
        if (m_logged < 20) {
            ++m_logged;
            std::fprintf(stderr, "[iOS pad] %s\n", captured ? "battle controls" : "pointer controls");
        }
    }
    const PadSettings& settings = padSettings();
    const float lx = axis(pad, SDL_GAMEPAD_AXIS_LEFTX), ly = axis(pad, SDL_GAMEPAD_AXIS_LEFTY);
    const float rx = axis(pad, SDL_GAMEPAD_AXIS_RIGHTX), ry = axis(pad, SDL_GAMEPAD_AXIS_RIGHTY);
    const float lt = axis(pad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER), rt = axis(pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER);
    const bool up = button(pad, SDL_GAMEPAD_BUTTON_DPAD_UP), down = button(pad, SDL_GAMEPAD_BUTTON_DPAD_DOWN);
    const bool left = button(pad, SDL_GAMEPAD_BUTTON_DPAD_LEFT), right = button(pad, SDL_GAMEPAD_BUTTON_DPAD_RIGHT);
    const unsigned dpad = (up ? 1u : 0u) | (down ? 2u : 0u) | (left ? 4u : 0u) | (right ? 8u : 0u);
    const unsigned dpadPressed = dpad & ~m_dpadPrevious;
    m_dpadPrevious = dpad;

    setKey(SlotEsc, kEsc, button(pad, SDL_GAMEPAD_BUTTON_START), sink);
    setKey(SlotTab, kTab, button(pad, SDL_GAMEPAD_BUTTON_BACK), sink);

    if (captured) {
        setKey(SlotW, kW, held(-ly, m_keyDown[SlotW]), sink);
        setKey(SlotS, kS, held(ly, m_keyDown[SlotS]), sink);
        setKey(SlotA, kA, held(-lx, m_keyDown[SlotA]), sink);
        setKey(SlotD, kD, held(lx, m_keyDown[SlotD]), sink);
        setKey(SlotJump, kSpace, button(pad, SDL_GAMEPAD_BUTTON_SOUTH), sink);
        setKey(SlotCrouch, kLeftCtrl, button(pad, SDL_GAMEPAD_BUTTON_EAST), sink);
        setKey(SlotReload, kR, button(pad, SDL_GAMEPAD_BUTTON_WEST), sink);
        setKey(SlotUse, kE, button(pad, SDL_GAMEPAD_BUTTON_NORTH), sink);
        setKey(SlotRose, kQ, button(pad, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER), sink);
        setKey(SlotToggle, kF, button(pad, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER), sink);
        setKey(SlotSprint, kLeftShift, button(pad, SDL_GAMEPAD_BUTTON_LEFT_STICK), sink);
        setKey(SlotProne, kZ, button(pad, SDL_GAMEPAD_BUTTON_RIGHT_STICK), sink);
        setKey(SlotSeat1, kF1, left, sink);
        setKey(SlotSeat2, kF2, right, sink);
        setButton(0, 0, held(rt, m_buttonDown[0]), sink);
        setButton(1, 1, held(lt, m_buttonDown[1]), sink);
        if (dpadPressed & 1u) sink.padWheel(120);
        if (dpadPressed & 2u) sink.padWheel(-120);
        // Looking: the right stick as mouse motion, at up to 900 points a second.
        const float magnitude = std::sqrt(rx * rx + ry * ry);
        const float speed = shaped(magnitude, 0.12f) * 900.0f * settings.lookSpeed;
        if (speed > 0.0f && magnitude > 0.0f) {
            m_lookRemX += rx / magnitude * speed * dt;
            m_lookRemY += (settings.invertLook ? -ry : ry) / magnitude * speed * dt;
        }
        const float dx = std::trunc(m_lookRemX), dy = std::trunc(m_lookRemY);
        m_lookRemX -= dx;
        m_lookRemY -= dy;
        if (dx != 0.0f || dy != 0.0f) sink.padMotion(dx, dy, m_width * 0.5f, m_height * 0.5f);
        m_pointerVisible = false;
        return;
    }

    // Pointer screens: the left stick moves the pointer (full tilt crosses the screen in about a
    // second), A and B click, the right stick scrolls, the D-pad gives arrow keys.
    const float magnitude = std::sqrt(lx * lx + ly * ly);
    const float speed = shaped(magnitude, 0.15f) * 1.1f * std::max(m_width, m_height) * settings.pointerSpeed;
    if (speed > 0.0f && magnitude > 0.0f && dt > 0.0f) {
        const float dx = lx / magnitude * speed * dt, dy = ly / magnitude * speed * dt;
        const float x = std::clamp(m_x + dx, 0.0f, float(std::max(0, m_width - 1)));
        const float y = std::clamp(m_y + dy, 0.0f, float(std::max(0, m_height - 1)));
        if (x != m_x || y != m_y) sink.padMotion(x - m_x, y - m_y, x, y);
        m_x = x;
        m_y = y;
        m_pointerVisible = true;
    }
    const bool a = button(pad, SDL_GAMEPAD_BUTTON_SOUTH), b = button(pad, SDL_GAMEPAD_BUTTON_EAST);
    if (a || b) m_pointerVisible = true;
    setButton(0, 0, a, sink);
    setButton(1, 1, b, sink);
    m_scroll += -shaped(std::fabs(ry), 0.2f) * (ry < 0 ? -1.0f : 1.0f) * 8.0f * dt;
    while (m_scroll >= 1.0f) { sink.padWheel(120); m_scroll -= 1.0f; }
    while (m_scroll <= -1.0f) { sink.padWheel(-120); m_scroll += 1.0f; }
    setKey(SlotUp, kUp, up, sink);
    setKey(SlotDown, kDown, down, sink);
    setKey(SlotLeft, kLeft, left, sink);
    setKey(SlotRight, kRight, right, sink);
}

} // namespace openbf2ios
