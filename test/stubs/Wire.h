/*
 * Wire.h - host-side fake of the Arduino TwoWire I2C master (test only).
 *
 * Models one I2C bus with a PCA9685-like device at a configurable address:
 *   - a 256 byte register file with register auto-increment,
 *   - a log of every transaction (address, payload, returned status),
 *   - switches to NACK the next transactions or to answer with a bus error.
 * A second TwoWire instance (e.g. `Wire1`) is an independent bus, which lets the
 * tests prove that the library uses the bus it was given.
 */
#ifndef SUPERBIT_TEST_STUB_WIRE_H
#define SUPERBIT_TEST_STUB_WIRE_H

#include <cstddef>
#include <cstdint>
#include <vector>

#ifndef I2C_BUFFER_LENGTH
#define I2C_BUFFER_LENGTH 128
#endif

class TwoWire {
 public:
  /** One finished write transaction. */
  struct Txn {
    uint8_t address;
    std::vector<uint8_t> bytes;
    uint8_t status;  // value returned by endTransmission()
  };

  TwoWire() { clear(); }

  /** Starts the bus (records the pins so tests can check them). */
  bool begin(int sda = -1, int scl = -1, uint32_t freq = 0) {
    beginCalls++;
    lastSda = sda;
    lastScl = scl;
    (void)freq;
    return true;
  }

  void beginTransmission(uint8_t address) {
    pendingAddress = address;
    pending.clear();
  }

  size_t write(uint8_t b) {
    if (pending.size() >= I2C_BUFFER_LENGTH) return 0;  // like the real TX buffer
    pending.push_back(b);
    return 1;
  }

  size_t write(const uint8_t* data, size_t n) {
    size_t done = 0;
    for (; done < n; done++)
      if (write(data[done]) == 0) break;
    return done;
  }

  /** Finishes the transaction: logs it and applies it to the register file. */
  uint8_t endTransmission(bool stop = true) {
    (void)stop;
    uint8_t status = 0;
    if (forcedStatus != 0) {
      status = forcedStatus;
      if (forcedCount > 0 && --forcedCount == 0) forcedStatus = 0;
    } else if (pendingAddress == deviceAddress) {
      applyToRegisters();
    } else if (pendingAddress != 0x00) {
      status = 2;  // address NACK: nobody lives there
    }
    log.push_back({pendingAddress, pending, status});
    return status;
  }

  /** Read side (only needed by the legacy dev code): serves one register byte. */
  uint8_t requestFrom(uint8_t address, uint8_t count) {
    (void)address;
    readLeft = count;
    return count;
  }
  int read() { return readLeft-- > 0 ? regs[readPointer] : -1; }

  /** Forgets everything (log, registers, switches). */
  void clear() {
    log.clear();
    for (int i = 0; i < 256; i++) regs[i] = 0;
    deviceAddress = 0x40;
    forcedStatus = 0;
    forcedCount = 0;
    beginCalls = 0;
    lastSda = lastScl = -2;
  }

  /** Makes the next `count` transactions fail with `status` (count 0 = forever). */
  void failWith(uint8_t status, int count = 0) {
    forcedStatus = status;
    forcedCount = count;
  }

  /** Number of logged transactions to the device. */
  size_t txnCount() const { return log.size(); }

  uint8_t regs[256];            // register file of the fake PCA9685
  uint8_t deviceAddress;        // I2C address of the fake chip
  std::vector<Txn> log;         // every transaction since clear()
  int beginCalls;               // how often begin() was called
  int lastSda, lastScl;         // pins of the last begin()

 private:
  /** First byte = register pointer, further bytes are written with auto-increment. */
  void applyToRegisters() {
    if (pending.empty()) return;
    uint8_t reg = pending[0];
    readPointer = reg;
    for (size_t i = 1; i < pending.size(); i++) regs[(uint8_t)(reg + i - 1)] = pending[i];
  }

  uint8_t pendingAddress = 0;
  uint8_t readPointer = 0;
  int readLeft = 0;
  std::vector<uint8_t> pending;
  uint8_t forcedStatus;
  int forcedCount;
};

extern TwoWire Wire;
extern TwoWire Wire1;

#endif
