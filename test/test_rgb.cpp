/*
 * test_rgb.cpp - pixel buffer, colour order, brightness, effects, hsl and the P12 rules.
 */
#include "Arduino.h"
#include "SuperBit.h"
#include "Wire.h"
#include "stubs/ws2812_fake.h"
#include "test_main.h"

static void startBpi(SuperBit& sb) {
  sb.setPins(SuperBitPins::bpiBit());  // P12 = GPIO2
  CHECK(sb.begin(50) == SuperBitError::Ok);
}

/** The last frame that reached the (fake) LED driver. */
static const std::vector<uint8_t>& lastFrame() { return fake::ws2812Writes.back(); }

TEST(rgb_red_is_sent_as_00_ff_00_in_grb_order) {
  SuperBit sb;
  startBpi(sb);
  sb.rgb().setPixel(0, 255, 0, 0);
  CHECK(sb.rgb().show() == SuperBitError::Ok);
  CHECK_EQ(fake::ws2812Gpio, 2);
  CHECK_EQ(lastFrame().size(), 12);
  CHECK_EQ(lastFrame()[0], 0x00);  // green first on the wire ...
  CHECK_EQ(lastFrame()[1], 0xFF);  // ... then red ...
  CHECK_EQ(lastFrame()[2], 0x00);  // ... then blue
  for (int i = 3; i < 12; i++) CHECK_EQ(lastFrame()[i], 0);
}

TEST(rgb_color_order_rgb_sends_red_first) {
  SuperBit sb;
  startBpi(sb);
  sb.rgb().setColorOrder(COLOR_ORDER_RGB);
  sb.rgb().setPixel(1, 0x112233);
  sb.rgb().show();
  CHECK_EQ(lastFrame()[3], 0x11);
  CHECK_EQ(lastFrame()[4], 0x22);
  CHECK_EQ(lastFrame()[5], 0x33);
  sb.rgb().setColorOrder(COLOR_ORDER_GRB);
  sb.rgb().show();
  CHECK_EQ(lastFrame()[3], 0x22);
  CHECK_EQ(lastFrame()[4], 0x11);
  CHECK_EQ(lastFrame()[5], 0x33);
}

TEST(rgb_brightness_is_applied_when_showing) {
  SuperBit sb;
  startBpi(sb);
  sb.rgb().fill(0xFF8000);
  sb.rgb().setBrightness(128);  // set AFTER the colour: still affects it
  sb.rgb().show();
  CHECK_EQ(lastFrame()[0], (0x80 * 128 + 127) / 255);  // green byte first: 64
  CHECK_EQ(lastFrame()[1], (0xFF * 128 + 127) / 255);  // red byte: 128
  sb.rgb().setBrightness(255);
  sb.rgb().show();
  CHECK_EQ(lastFrame()[1], 0xFF);
  CHECK_EQ(lastFrame()[0], 0x80);
  sb.rgb().setBrightness(0);
  sb.rgb().show();
  for (uint8_t b : lastFrame()) CHECK_EQ(b, 0);
}

TEST(rgb_set_pixel_bounds_and_clear) {
  SuperBit sb;
  startBpi(sb);
  sb.rgb().setPixel(4, 255, 255, 255);  // ignored
  sb.rgb().setPixel(200, 0xFFFFFF);
  sb.rgb().show();
  for (uint8_t b : lastFrame()) CHECK_EQ(b, 0);
  sb.rgb().fill(0x010203);
  sb.rgb().clear();
  sb.rgb().show();
  for (uint8_t b : lastFrame()) CHECK_EQ(b, 0);
}

/** Logical colour of pixel `i` as seen on the wire in RGB order. */
static uint32_t pixel(SuperBit& sb, int i) {
  uint8_t out[12];
  sb.rgb().setColorOrder(COLOR_ORDER_RGB);
  sb.rgb().render(out);
  return ((uint32_t)out[i * 3] << 16) | (out[i * 3 + 1] << 8) | out[i * 3 + 2];
}

TEST(rgb_shift_and_rotate) {
  SuperBit sb;
  startBpi(sb);
  for (int i = 0; i < 4; i++) sb.rgb().setPixel(i, 0x10 * (i + 1), 0, 0);  // 10, 20, 30, 40 (red)
  sb.rgb().shift(1);
  CHECK_EQ(pixel(sb, 0), 0x000000);  // vacated
  CHECK_EQ(pixel(sb, 1), 0x100000);
  CHECK_EQ(pixel(sb, 3), 0x300000);
  sb.rgb().shift(-2);
  CHECK_EQ(pixel(sb, 0), 0x200000);  // old pixel 2 (0x20) moved to 0
  CHECK_EQ(pixel(sb, 3), 0x000000);
  for (int i = 0; i < 4; i++) sb.rgb().setPixel(i, 0x10 * (i + 1), 0, 0);
  sb.rgb().rotate(1);
  CHECK_EQ(pixel(sb, 0), 0x400000);
  CHECK_EQ(pixel(sb, 1), 0x100000);
  CHECK_EQ(pixel(sb, 3), 0x300000);
  sb.rgb().rotate(-1);
  CHECK_EQ(pixel(sb, 0), 0x100000);
  CHECK_EQ(pixel(sb, 3), 0x400000);
  sb.rgb().rotate(-5);  // full circle plus one
  CHECK_EQ(pixel(sb, 0), 0x200000);
  sb.rgb().shift(10);  // everything pushed out
  for (int i = 0; i < 4; i++) CHECK_EQ(pixel(sb, i), 0);
}

TEST(rgb_hsl_primaries_and_edges) {
  CHECK_EQ(SuperBit_Rgb::hsl(0, 100, 50), 0xFF0000);
  CHECK_EQ(SuperBit_Rgb::hsl(60, 100, 50), 0xFFFF00);
  CHECK_EQ(SuperBit_Rgb::hsl(120, 100, 50), 0x00FF00);
  CHECK_EQ(SuperBit_Rgb::hsl(180, 100, 50), 0x00FFFF);
  CHECK_EQ(SuperBit_Rgb::hsl(240, 100, 50), 0x0000FF);
  CHECK_EQ(SuperBit_Rgb::hsl(300, 100, 50), 0xFF00FF);
  CHECK_EQ(SuperBit_Rgb::hsl(360, 100, 50), 0xFF0000);  // wraps
  CHECK_EQ(SuperBit_Rgb::hsl(77, 100, 100), 0xFFFFFF);  // lightness 100 = white
  CHECK_EQ(SuperBit_Rgb::hsl(77, 100, 0), 0x000000);    // lightness 0 = black
  CHECK_EQ(SuperBit_Rgb::hsl(77, 0, 50), 0x808080);     // no saturation = grey
}

TEST(rgb_rainbow_endpoints) {
  SuperBit sb;
  startBpi(sb);
  sb.rgb().rainbow(0, 360);  // hues 0, 90, 180, 270
  CHECK_EQ(pixel(sb, 0), SuperBit_Rgb::hsl(0, 100, 50));
  CHECK_EQ(pixel(sb, 1), SuperBit_Rgb::hsl(90, 100, 50));
  CHECK_EQ(pixel(sb, 2), 0x00FFFF);
  CHECK_EQ(pixel(sb, 3), SuperBit_Rgb::hsl(270, 100, 50));
  sb.rgb().rainbow();  // default 1..360
  CHECK_EQ(pixel(sb, 0), SuperBit_Rgb::hsl(1, 100, 50));
  CHECK_EQ(pixel(sb, 2), SuperBit_Rgb::hsl(180, 100, 50));
  CHECK_EQ(pixel(sb, 3), SuperBit_Rgb::hsl(270, 100, 50));
}

TEST(rgb_needs_p12) {
  SuperBit sb;
  sb.setPins(SuperBitPins::mPython());  // no P12
  sb.begin(50);
  CHECK(sb.rgb().show() == SuperBitError::PinUnavailable);
  CHECK(sb.lastError() == SuperBitError::PinUnavailable);
  CHECK_EQ(fake::ws2812Writes.size(), 0);
  SuperBit sb2;
  sb2.setPins(SuperBitPins().set(12, 35));  // input-only GPIO
  sb2.begin(50);
  CHECK(sb2.rgb().show() == SuperBitError::PinNotOutput);
  CHECK_EQ(fake::ws2812Writes.size(), 0);
}

TEST(rgb_driver_failure_is_reported) {
  SuperBit sb;
  startBpi(sb);
  fake::ws2812Ok = false;
  CHECK(sb.rgb().show() == SuperBitError::PinInUse);
}

TEST(rgb_p12_is_shared_with_the_rgb_module) {
  SuperBit sb;
  startBpi(sb);
  CHECK(sb.rgb().show() == SuperBitError::Ok);
  CHECK(sb.rgbModule(1, 2, 3) == SuperBitError::PinInUse);  // the LEDs own P12
  CHECK_EQ(fake::ledcLog.size(), 0);
  CHECK(sb.rgb().release() == SuperBitError::Ok);
  CHECK_EQ(fake::ws2812Releases, 1);
  CHECK(sb.rgbModule(1, 2, 3) == SuperBitError::Ok);        // now the module may have it
  CHECK(sb.rgb().show() == SuperBitError::PinInUse);        // and the LEDs are locked out
  CHECK(sb.releaseRgbModule() == SuperBitError::Ok);
  CHECK(sb.rgb().show() == SuperBitError::Ok);
}
