/*
 * SuperBitTypes.cpp - readable names of the library's error codes.
 */
#include "SuperBitTypes.h"

const char* superBitErrorName(SuperBitError e) {
  static const char* const names[] = {
      "Ok",          "NotInitialized", "I2cNack",       "I2cBusError", "InvalidArgument",
      "InvalidPort", "PinUnavailable", "PinNotOutput",  "PinNotAnalog", "PinInUse",
      "WrongFrequency", "ChannelBusy", "Timeout",       "Checksum"};
  uint8_t index = (uint8_t)e;
  return index < sizeof(names) / sizeof(names[0]) ? names[index] : "Unknown";
}
