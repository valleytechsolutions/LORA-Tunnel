#pragma once
#include <Arduino.h>
#define RTC_NOINIT_ATTR
inline uint32_t esp_random(){static uint32_t next=100;return ++next;}
