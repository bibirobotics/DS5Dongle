//
// Latency bench: simulated button press + onboard LED. See latency_test.h.
//

#include "latency_test.h"

#include "pico/cyw43_arch.h"
#include "pico/time.h"
#include <cstdio>

#include "config.h"
#include "utils.h"

extern USBGetStateData interrupt_in_data;
extern bool report_dirty;

static constexpr uint64_t CHORD_HOLD_US = 1000000;      // hold the chord 1 s to toggle
static constexpr uint64_t PERIOD_US = 500000;           // one press every 500 ms...
static constexpr uint32_t JITTER_US = 40000;            // ...plus 0-40 ms
static constexpr uint64_t PRESS_US = 60000;             // press length
static constexpr uint64_t AUTO_OFF_US = 300000000;      // safety: off after 5 minutes

static bool active = false;
static uint64_t started_us = 0;
static uint64_t next_press_us = 0;
static uint64_t press_until_us = 0;
static bool led_pending = false;  // press scheduled, LED waits for the first report that carries it
static bool led_on = false;
static uint64_t chord_since_us = 0;
static bool chord_latched = false;
static uint32_t rng = 0x9e3779b9u;

static uint32_t jitter() {
    rng = rng * 1664525u + 1013904223u;
    return (rng >> 8) % JITTER_US;
}

static void led(bool on) {
    led_on = on;
    cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, on);
}

static void set_active(bool on, uint64_t now) {
    active = on;
    led_pending = false;
    press_until_us = 0;
    if (on) {
        rng ^= (uint32_t) now;
        started_us = now;
        next_press_us = now + 1000000;  // first press 1 s after switching on
        led(false);
        printf("[Latency] bench on\n");
    } else {
        // back to the normal "connected" LED state
        led(!get_config().disable_pico_led);
        printf("[Latency] bench off\n");
    }
    report_dirty = true;
}

bool latency_test_active() {
    return active;
}

void latency_test_task() {
    const uint64_t now = time_us_64();

    const USBGetStateData &s = interrupt_in_data;
    const bool chord = s.ButtonCreate && s.ButtonOptions && s.ButtonTriangle;
    if (!chord) {
        chord_since_us = 0;
        chord_latched = false;
    } else if (!chord_latched) {
        if (chord_since_us == 0) chord_since_us = now;
        if (now - chord_since_us >= CHORD_HOLD_US) {
            chord_latched = true;
            set_active(!active, now);
        }
    }

    if (!active) return;
    if (now - started_us >= AUTO_OFF_US) {
        set_active(false, now);
        return;
    }
    if (press_until_us == 0 && now >= next_press_us) {
        press_until_us = now + PRESS_US;
        next_press_us = now + PERIOD_US + jitter();
        led_pending = true;
        report_dirty = true;  // real-time polling mode only sends when something changed
    } else if (press_until_us != 0 && now >= press_until_us) {
        press_until_us = 0;
        led_pending = false;
        if (led_on) led(false);
        report_dirty = true;
    }
}

void latency_test_apply(USBGetStateData &report) {
    if (active && press_until_us != 0) report.ButtonCross = 1;
}

void latency_test_sent(const USBGetStateData &report) {
    if (active && led_pending && report.ButtonCross) {
        led_pending = false;
        led(true);
    }
}
