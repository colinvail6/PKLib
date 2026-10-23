#pragma once
/*
 * debounce.hpp - per-button event debouncer for PKLib
 *
 * Drops repeat button-down events for the same button that arrive within a
 * short window of the previous one (contact chatter, or the same event being
 * delivered more than once in a single poll).
 *
 * Behaviour:
 *   - Leading edge: the first press goes through immediately, no added latency.
 *   - The window slides: every raw event for a button, accepted or dropped,
 *     restarts that button's window. A chattering switch stays suppressed
 *     until it has been quiet for `window_ms`.
 *   - Buttons are independent: pressing A never blocks B.
 *   - A window of 0 ms disables debouncing for that button.
 *   - The default window for every button is PK_DEBOUNCE_MS (below). It lives
 *     here, in the debouncer, not in pixelkit.hpp. It ships as 0 (off) so
 *     existing apps behave exactly as before; change it here to turn
 *     debouncing on for every app, or override per build with
 *     -DPK_DEBOUNCE_MS=40, or per app at runtime with set_window().
 *
 * Time is host arrival time (CLOCK_MONOTONIC) at the moment check_controls()
 * processes the event, not the moment the MCU saw it. That means two real
 * presses of one button that are both sitting in the same poll batch count as
 * "close together" and the second is dropped. Keep window_ms well below the
 * fastest press rate you want to allow (30-50 ms is plenty for humans).
 *
 * Usage (via PixelKit, see pixelkit.hpp):
 *   kit.debounce.set_window(40);                 // all buttons (overrides default)
 *   kit.debounce.set_window(PK_BTN_A, 80);       // just button A
 *   kit.debounce.set_window(PK_BTN_RESET, 0);    // never debounce reset
 */

#include <cstdint>
#include <ctime>

/* Default debounce window in milliseconds for every button. 0 = off. */
#ifndef PK_DEBOUNCE_MS
#define PK_DEBOUNCE_MS 0
#endif

static constexpr int PK_DEBOUNCE_DEFAULT_MS = PK_DEBOUNCE_MS;

enum PKButton {
    PK_BTN_UP,
    PK_BTN_DOWN,
    PK_BTN_LEFT,
    PK_BTN_RIGHT,
    PK_BTN_CLICK,
    PK_BTN_A,
    PK_BTN_B,
    PK_BTN_RESET,
    PK_BTN_COUNT
};

class Debouncer {
public:
    Debouncer() {
        set_window(PK_DEBOUNCE_DEFAULT_MS);
        reset();
    }

    /* Set the window (ms) for every button. 0 disables. */
    void set_window(int ms) {
        for (int i = 0; i < PK_BTN_COUNT; i++) window_ms_[i] = ms < 0 ? 0 : ms;
    }

    /* Set the window (ms) for one button. 0 disables. */
    void set_window(PKButton b, int ms) {
        if (valid(b)) window_ms_[b] = ms < 0 ? 0 : ms;
    }

    int window(PKButton b) const { return valid(b) ? window_ms_[b] : 0; }

    /* Put every window back to PK_DEBOUNCE_DEFAULT_MS. */
    void set_default_window() { set_window(PK_DEBOUNCE_DEFAULT_MS); }

    /* Forget all history (windows are kept). */
    void reset() {
        for (int i = 0; i < PK_BTN_COUNT; i++) {
            last_ms_[i] = 0;
            seen_[i]    = false;
        }
    }

    /* Returns true if this event should be delivered, false if it is a bounce. */
    bool accept(PKButton b) { return accept(b, now_ms()); }

    /* Same, with an explicit timestamp (ms, monotonic) - handy for tests. */
    bool accept(PKButton b, int64_t now) {
        if (!valid(b) || window_ms_[b] == 0) return true;
        bool ok = !seen_[b] || (now - last_ms_[b]) >= window_ms_[b];
        seen_[b]    = true;
        last_ms_[b] = now;          /* sliding window: dropped events count too */
        return ok;
    }

    static int64_t now_ms() {
        struct timespec ts;
        clock_gettime(CLOCK_MONOTONIC, &ts);
        return (int64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
    }

private:
    static bool valid(PKButton b) { return b >= 0 && b < PK_BTN_COUNT; }

    int     window_ms_[PK_BTN_COUNT];
    int64_t last_ms_[PK_BTN_COUNT];
    bool    seen_[PK_BTN_COUNT];
};
