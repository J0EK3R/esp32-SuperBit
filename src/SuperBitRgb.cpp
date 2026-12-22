/*
 * SuperBitRgb.cpp - pixel buffer, colour maths and effects of the four RGB LEDs.
 *
 * Inspired by the pxt-neopixel strip used by the Yahboom MakeCode drivers (RGB_Program()),
 * which are MIT licensed, Copyright (C) 2010-2019 Shenzhen Yahboom Tech. The byte order
 * default (GRB) matches the original NeoPixelMode.RGB; the code itself is new.
 */
#include <math.h>

#include "SuperBit.h"
#include "SuperBitWs2812.h"

namespace {
const uint8_t kRgbPin = 12;  // the LEDs hang on micro:bit P12
}  // namespace

void SuperBit_Rgb::setPixel(uint8_t index, uint8_t red, uint8_t green, uint8_t blue) {
  if (index >= kCount) return;
  _pixels[index][0] = red;
  _pixels[index][1] = green;
  _pixels[index][2] = blue;
}

void SuperBit_Rgb::setPixel(uint8_t index, uint32_t rgb) {
  setPixel(index, (uint8_t)(rgb >> 16), (uint8_t)(rgb >> 8), (uint8_t)rgb);
}

void SuperBit_Rgb::fill(uint32_t rgb) {
  for (uint8_t i = 0; i < kCount; i++) setPixel(i, rgb);
}

void SuperBit_Rgb::shift(int8_t offset) {
  uint8_t moved[kCount][3] = {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}};  // vacated LEDs stay black
  for (int i = 0; i < kCount; i++) {
    const int target = i + offset;
    if (target < 0 || target >= kCount) continue;
    for (int c = 0; c < 3; c++) moved[target][c] = _pixels[i][c];
  }
  for (int i = 0; i < kCount; i++)
    for (int c = 0; c < 3; c++) _pixels[i][c] = moved[i][c];
}

void SuperBit_Rgb::rotate(int8_t offset) {
  uint8_t moved[kCount][3];
  for (int i = 0; i < kCount; i++) {
    const int target = (((i + offset) % kCount) + kCount) % kCount;  // also for negative offsets
    for (int c = 0; c < 3; c++) moved[target][c] = _pixels[i][c];
  }
  for (int i = 0; i < kCount; i++)
    for (int c = 0; c < 3; c++) _pixels[i][c] = moved[i][c];
}

uint32_t SuperBit_Rgb::hsl(uint16_t hue, uint8_t saturation, uint8_t lightness) {
  const float s = (saturation > 100 ? 100 : saturation) / 100.0f;
  const float l = (lightness > 100 ? 100 : lightness) / 100.0f;
  const uint16_t h = hue % 360;
  // Standard HSL -> RGB: chroma, the second largest component x and the lightness offset m.
  const float chroma = (1.0f - fabsf(2.0f * l - 1.0f)) * s;
  const float sectorPos = h / 60.0f;  // 0..6
  const int sector = (int)sectorPos;
  const float fractionInSector = sectorPos - sector;
  const float x = chroma * (sector % 2 == 0 ? fractionInSector : 1.0f - fractionInSector);
  const float m = l - chroma / 2.0f;
  float r = 0, g = 0, b = 0;
  switch (sector) {
    case 0: r = chroma; g = x; break;
    case 1: r = x; g = chroma; break;
    case 2: g = chroma; b = x; break;
    case 3: g = x; b = chroma; break;
    case 4: r = x; b = chroma; break;
    default: r = chroma; b = x; break;  // sector 5
  }
  const uint8_t r8 = (uint8_t)((r + m) * 255.0f + 0.5f);
  const uint8_t g8 = (uint8_t)((g + m) * 255.0f + 0.5f);
  const uint8_t b8 = (uint8_t)((b + m) * 255.0f + 0.5f);
  return ((uint32_t)r8 << 16) | ((uint32_t)g8 << 8) | b8;
}

void SuperBit_Rgb::rainbow(uint16_t startHue, uint16_t endHue) {
  const int32_t span = (int32_t)endHue - (int32_t)startHue;
  for (uint8_t i = 0; i < kCount; i++) {
    int32_t hue = (int32_t)startHue + span * i / kCount;
    setPixel(i, hsl((uint16_t)(((hue % 360) + 360) % 360), 100, 50));
  }
}

void SuperBit_Rgb::render(uint8_t out[kCount * 3]) const {
  for (uint8_t i = 0; i < kCount; i++) {
    uint8_t scaled[3];
    for (uint8_t c = 0; c < 3; c++) scaled[c] = (uint8_t)((_pixels[i][c] * _brightness + 127) / 255);
    // Wire order: GRB sends green first; RGB sends red first.
    const uint8_t order[3] = {_order == COLOR_ORDER_GRB ? (uint8_t)1 : (uint8_t)0,
                              _order == COLOR_ORDER_GRB ? (uint8_t)0 : (uint8_t)1, 2};
    for (uint8_t c = 0; c < 3; c++) out[i * 3 + c] = scaled[order[c]];
  }
}

SuperBitError SuperBit_Rgb::show() {
  if (_owner == nullptr) return SuperBitError::NotInitialized;
  int gpio = -1;
  SuperBitError e = _owner->note(_owner->_pins.resolvePin(kRgbPin, SuperBitPinNeed::Output, gpio));
  if (e != SuperBitError::Ok) return e;
  e = _owner->claimP12(SuperBit::P12_STRIP);
  if (e != SuperBitError::Ok) return e;
  uint8_t bytes[kCount * 3];
  render(bytes);
  if (!superbitWs2812Write(gpio, bytes, sizeof(bytes))) return _owner->note(SuperBitError::PinInUse);
  _gpio = gpio;
  return SuperBitError::Ok;
}

SuperBitError SuperBit_Rgb::release() {
  if (_owner == nullptr) return SuperBitError::NotInitialized;
  if (_gpio >= 0) superbitWs2812Release(_gpio);
  _gpio = -1;
  if (_owner->_p12Owner == SuperBit::P12_STRIP) _owner->_p12Owner = SuperBit::P12_FREE;
  return SuperBitError::Ok;
}
