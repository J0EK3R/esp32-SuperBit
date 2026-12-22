/*
 * ws2812_stub.cpp - host replacement for the RMT based WS2812 writer.
 */
#include "../../src/SuperBitWs2812.h"
#include "ws2812_fake.h"

namespace fake {
std::vector<std::vector<uint8_t>> ws2812Writes;
int ws2812Gpio = -1;
bool ws2812Ok = true;
int ws2812Releases = 0;
void ws2812Reset() {
  ws2812Writes.clear();
  ws2812Gpio = -1;
  ws2812Ok = true;
  ws2812Releases = 0;
}
}  // namespace fake

bool superbitWs2812Write(int gpio, const uint8_t* bytes, size_t len) {
  fake::ws2812Gpio = gpio;
  fake::ws2812Writes.push_back(std::vector<uint8_t>(bytes, bytes + len));
  return fake::ws2812Ok;
}

void superbitWs2812Release(int gpio) {
  (void)gpio;
  fake::ws2812Releases++;
}
