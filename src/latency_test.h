//
// Latency bench: simulated button press + onboard LED as the camera reference.
//
// Toggle: hold Create + Options + Triangle for 1 s on the controller.
// While on: every ~500 ms (plus 0-40 ms of random jitter, so the presses do not lock to the
// camera or TV frame rate) Cross is OR-ed into the reports sent to the USB host for 60 ms.
// The Pico LED is off, and turns on the moment TinyUSB accepts the first report that carries
// the press; it turns off at the release. Film the LED and the screen at 240 fps: the time
// from LED on to screen flash is the full input-to-photon latency.
// Turns itself off after 5 minutes so Cross does not keep firing in a game.
//
// Mirror mode: hold Create + Options + Square for 1 s. Nothing is simulated: the LED follows
// Cross in the reports sent to the USB host, so a real press can be filmed together with the
// LED (finger -> LED = button travel + controller link; LED -> screen = the rest). Same toggle
// to leave, same 5-minute auto-off.
//
// Host control: the same modes can be set over USB, so a script can start the bench without the
// controller. Write F5 'L' 'A' 'T' <mode> to the HID OUT endpoint (hidraw write on Linux), with
// mode 0 = off, 1 = auto, 2 = mirror. Setting the running mode again restarts the 5 minutes.
//

#ifndef DS5_BRIDGE_LATENCY_TEST_H
#define DS5_BRIDGE_LATENCY_TEST_H

#include <cstdint>

struct USBGetStateData;

// Main loop: chord detection, press schedule, LED release.
void latency_test_task();
// interrupt_loop(): add the simulated press to the outgoing report.
void latency_test_apply(USBGetStateData &report);
// interrupt_loop(): the report was accepted by TinyUSB.
void latency_test_sent(const USBGetStateData &report);
// tud_hid_set_report_cb(): host command without its report id. Returns false if it is not ours.
static constexpr uint8_t LATENCY_TEST_REPORT_ID = 0xf5;
bool latency_test_host_command(uint8_t const *data, uint16_t len);
// True while the bench owns the LED (other LED writers must stay quiet).
bool latency_test_active();

#endif // DS5_BRIDGE_LATENCY_TEST_H
