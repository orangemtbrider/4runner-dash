#pragma once
#include "Arduino.h"
#define ELM_SUCCESS 0
#define ELM_NO_RESPONSE 1
#define ELM_BUFFER_OVERFLOW 2
#define ELM_GARBAGE 3
#define ELM_UNABLE_TO_CONNECT 4
#define ELM_NO_DATA 7
#define ELM_STOPPED 8
#define ELM_TIMEOUT 9
#define ELM_GETTING_MSG 10
#define ELM_MSG_RXD 11
#define ELM_GENERAL_ERROR -1
struct ELM327 {
  char payload[64] = {0};
  int8_t nb_rx_state = ELM_GETTING_MSG;
  bool begin(Print &, bool = false, uint16_t = 1000, char = '0', uint16_t = 128) { return false; }
  bool initializeELM(char = '0') { return false; }
  void sendCommand(const char *) {}
  int8_t sendCommand_Blocking(const char *) { return ELM_NO_RESPONSE; }
  int8_t get_response() { return ELM_GETTING_MSG; }
};
