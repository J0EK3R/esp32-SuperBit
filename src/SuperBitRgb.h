/*
 * SuperBitRgb.h - the four WS2812 RGB LEDs of the Super:bit (micro:bit pin P12).
 *
 * Replaces the MakeCode `RGB_Program()` strip (pxt-neopixel, 4 LEDs). The pixel buffer, colour
 * maths and effects are pure code (host tested); only SuperBitWs2812_esp32.cpp talks to the
 * RMT hardware. Pixels are kept as logical RGB and converted to the wire byte order and
 * brightness in show(), so setBrightness() also affects pixels that were set earlier.
 *
 * Ported from the Yahboom MakeCode drivers SuperBitLib / SuperBitLibV2 (MIT, Copyright (C)
 * 2010-2019 Shenzhen Yahboom Tech), which use a 4 LED pxt-neopixel strip on P12.
 */
#ifndef SUPERBIT_RGB_H
#define SUPERBIT_RGB_H

#include <stdint.h>

#include "SuperBitTypes.h"

class SuperBit;

/** Byte order on the wire. The Super:bit LEDs are WS2812 type: green first. */
enum SuperBitColorOrder : uint8_t {
  COLOR_ORDER_GRB = 0,  ///< default; MakeCode's "RGB (GRB format)"
  COLOR_ORDER_RGB = 1
};

/** The four RGB LEDs. Obtain the object with SuperBit::rgb(). */
class SuperBit_Rgb {
 public:
  static const uint8_t kCount = 4;  ///< number of LEDs on the board

  /** Sets LED `index` (0..3) to red/green/blue 0..255. Out of range indexes are ignored. */
  void setPixel(uint8_t index, uint8_t red, uint8_t green, uint8_t blue);
  /** Sets LED `index` to a 0xRRGGBB colour. */
  void setPixel(uint8_t index, uint32_t rgb);
  /** Sets all LEDs to a 0xRRGGBB colour. */
  void fill(uint32_t rgb);
  /** Sets all LEDs to black (off). Call show() afterwards. */
  void clear() { fill(0); }

  /** Global brightness 0..255 (default 255), applied when show() sends the data. */
  void setBrightness(uint8_t brightness) { _brightness = brightness; }
  /** Selects the byte order on the wire. */
  void setColorOrder(SuperBitColorOrder order) { _order = order; }

  /** Moves the colours by `offset` LEDs (positive = towards higher index); vacated LEDs turn off. */
  void shift(int8_t offset);
  /** Moves the colours by `offset` LEDs in a circle. */
  void rotate(int8_t offset);
  /** Spreads hues from `startHue` to `endHue` (degrees, 0..360) over the LEDs, full saturation. */
  void rainbow(uint16_t startHue = 1, uint16_t endHue = 360);

  /** Colour 0xRRGGBB from hue 0..360, saturation 0..100 and lightness 0..100. */
  static uint32_t hsl(uint16_t hue, uint8_t saturation, uint8_t lightness);

  /**
   * Sends the colours to the LEDs. Needs micro:bit pin P12 mapped to an output capable GPIO
   * (PinUnavailable / PinNotOutput otherwise) and claims it (PinInUse while the RGB module has it).
   */
  SuperBitError show();

  /** Releases the RMT channel and P12 (e.g. before using the RGB module). */
  SuperBitError release();

  /** Wire bytes show() would send (green/red/blue order and brightness applied); for tests. */
  void render(uint8_t out[kCount * 3]) const;

 private:
  friend class SuperBit;
  SuperBit* _owner = nullptr;
  uint8_t _pixels[kCount][3] = {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}};  ///< logical R, G, B
  uint8_t _brightness = 255;
  SuperBitColorOrder _order = COLOR_ORDER_GRB;
  int _gpio = -1;  ///< pin the RMT channel is set up for, -1 = none
};

#endif
