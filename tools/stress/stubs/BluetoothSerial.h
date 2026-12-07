// Stress-harness Bluetooth: a fake link to a fake ELM327 adapter. Every call goes
// to the harness (stress.cpp), which decides whether the adapter is in range,
// how long connecting takes, and what the adapter answers.
#pragma once
#include "Arduino.h"
#include <string>
#include <vector>

struct BTAddress {
  std::string a;
  BTAddress() {}
  BTAddress(const String &s) : a(s.c_str()) {}
  BTAddress(const char *s) : a(s ? s : "") {}
  String toString(bool = false) const { return String(a.c_str()); }
};
struct BTAdvertisedDevice {
  std::string name, addr;
  BTAddress getAddress() { return BTAddress(addr.c_str()); }
  bool haveName() { return !name.empty(); }
  std::string getName() { return name; }
};
struct BTScanResults {
  std::vector<BTAdvertisedDevice> devs;
  int getCount() { return (int)devs.size(); }
  BTAdvertisedDevice *getDevice(int i) { return (i >= 0 && i < (int)devs.size()) ? &devs[i] : nullptr; }
};

// Implemented by the harness
bool fakeBtConnect(const std::string &target, bool byAddress);
bool fakeBtConnected();
void fakeBtDisconnect();
void fakeBtWrite(uint8_t c);
int  fakeBtAvailable();
int  fakeBtRead();
BTScanResults *fakeBtScan();

struct BluetoothSerial : public Stream {
  bool begin(const char *, bool = false) { return true; }
  bool setPin(const char *, int = 0) { return true; }
  bool connect(const char *name) { return fakeBtConnect(name, false); }
  bool connect(const String &name) { return fakeBtConnect(name.c_str(), false); }
  bool connect(uint8_t *mac) {
    char b[24]; snprintf(b, sizeof b, "%02x:%02x:%02x:%02x:%02x:%02x", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    return fakeBtConnect(b, true);
  }
  bool connect(const BTAddress &a) { return fakeBtConnect(a.a, true); }
  bool connected() { return fakeBtConnected(); }
  bool disconnect() { fakeBtDisconnect(); return true; }
  BTScanResults *getScanResults() { return fakeBtScan(); }
  size_t write(uint8_t c) override { fakeBtWrite(c); return 1; }
  int available() override { return fakeBtAvailable(); }
  int read() override { return fakeBtRead(); }
};
