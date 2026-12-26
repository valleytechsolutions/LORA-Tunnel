#if defined(LORA_TUNNEL_WIO_L2_PRO)
#include "wio_audio.h"
#include <Arduino.h>
#include <Wire.h>
#include <ESP_I2S.h>
#include <algorithm>
#include <math.h>
#include <atomic>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/semphr.h>

namespace wio_audio {
namespace {
constexpr uint32_t SampleRate = 16000;
constexpr uint32_t StopTask = UINT32_MAX;
// Chime voice: 3 ms attack, gentle exponential decay, 6 ms release, with a
// soft octave partial so the small speaker sounds less like a test tone.
constexpr uint32_t AttackFrames = SampleRate * 3 / 1000;
constexpr uint32_t ReleaseFrames = SampleRate * 6 / 1000;
constexpr float DecayPerFrame = 0.99985f; // ~0.4 s time constant.
constexpr float FullScale = 14000.0f;
constexpr float TwoPi = 6.28318531f;
I2SClass i2s;
TaskHandle_t worker = nullptr;
SemaphoreHandle_t stopped = nullptr;
StaticSemaphore_t stopStorage;
bool (*speakerPower)(bool) = nullptr;
std::atomic<uint8_t> volumePercent{75};

bool codec(uint8_t reg, uint8_t value) {
  Wire.beginTransmission(0x18);
  Wire.write(reg);
  Wire.write(value);
  return Wire.endTransmission() == 0;
}

bool initCodec() {
  // ES8311 slave I2S, 16-bit stereo frames, MCLK = 256 * 16 kHz.
  if (!codec(0, 0x1f))
    return false;
  delay(20);
  const uint8_t settings[][2] = {{0, 0},       {0, 0x80},    {0x01, 0x3f}, {0x02, 0}, {0x03, 0x10},
                                 {0x04, 0x10}, {0x05, 0},    {0x06, 3},    {0x07, 0}, {0x08, 0xff},
                                 {0x09, 0x0c}, {0x0a, 0x0c}, {0x0d, 1},    {0x0e, 2}, {0x12, 0}, {0x13, 0x10},
                                 {0x1c, 0x6a}, {0x37, 8}, {0x32, 0xd8}};
  for (const auto &setting : settings)
    if (!codec(setting[0], setting[1]))
      return false;
  return true;
}

void play(void *) {
  // Keep sending silence as queued samples leave DMA. Cutting the amp on a
  // note-off command can mute the entire note before it reaches the ES8311.
  constexpr size_t BlockFrames=64;
  constexpr uint32_t TailFrames=SampleRate*150/1000;
  uint32_t remaining=0, tail=0, played=0, command=0;
  float phase=0.0f, step=0.0f, decay=1.0f, level=0.0f;
  bool powered=false;
  int16_t samples[BlockFrames*2]{};
  for (;;) {
    if (xTaskNotifyWait(0, UINT32_MAX, &command, powered ? 0 : portMAX_DELAY) == pdTRUE) {
      if (command == StopTask) break;
      const uint32_t hz=command >> 16;
      if (!hz) {
        remaining=std::min(remaining,ReleaseFrames); // Fade instead of clicking.
        continue;
      }
      remaining=(command & 0xffff)*SampleRate/1000;
      if (remaining) {
        step=TwoPi*hz/SampleRate;
        phase=0.0f;
        played=0;
        decay=1.0f;
        const float v=volumePercent.load()/100.0f;
        level=FullScale*v*v;
        tail=TailFrames;
        if (!powered) {
          memset(samples,0,sizeof(samples));
          i2s.write(reinterpret_cast<const uint8_t*>(samples),sizeof(samples));
          powered=speakerPower(true);
          if (!powered) continue;
          delay(5);
        }
      }
    }
    if (!powered) continue;
    for (size_t i=0;i<BlockFrames;++i) {
      int16_t value=0;
      if (remaining) {
        float envelope=decay;
        if (played<AttackFrames) envelope*=float(played)/AttackFrames;
        if (remaining<ReleaseFrames) envelope*=float(remaining)/ReleaseFrames;
        value=int16_t(level*envelope*(sinf(phase)+0.25f*sinf(2.0f*phase))/1.25f);
        phase+=step;
        if (phase>=TwoPi) phase-=TwoPi;
        decay*=DecayPerFrame;
        ++played;
        --remaining;
      } else if (tail) {
        --tail;
      }
      samples[2*i]=samples[2*i+1]=value;
    }
    const auto written=i2s.write(reinterpret_cast<const uint8_t*>(samples),sizeof(samples));
    if (written!=sizeof(samples) || (!remaining && !tail)) {
      speakerPower(false);
      powered=false;
    }
  }
  speakerPower(false);
  xSemaphoreGive(stopped);
  vTaskDelete(nullptr);
}
} // namespace

bool begin(bool (*power)(bool)) {
  speakerPower = power;
  i2s.setPins(11, 12, 16, -1, 10);
  if (!i2s.begin(I2S_MODE_STD, SampleRate, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO))
    return false;
  stopped = xSemaphoreCreateBinaryStatic(&stopStorage);
  if (!initCodec() || xTaskCreate(play, "wio-speaker", 3072, nullptr, 1, &worker) != pdPASS) {
    i2s.end();
    worker = nullptr;
    return false;
  }
  return true;
}
bool ready() { return worker != nullptr; }
void tone(uint16_t hz, uint16_t durationMs) {
  if (worker)
    xTaskNotify(worker, (uint32_t(hz) << 16) | durationMs, eSetValueWithOverwrite);
}
void setVolume(uint8_t percent) { volumePercent = std::min<uint8_t>(100, std::max<uint8_t>(10, percent)); }
void end() {
  if (!worker)
    return;
  xTaskNotify(worker, StopTask, eSetValueWithOverwrite);
  xSemaphoreTake(stopped, portMAX_DELAY);
  worker = nullptr;
  codec(0x12, 0x02);
  i2s.end();
}
} // namespace wio_audio
#endif
