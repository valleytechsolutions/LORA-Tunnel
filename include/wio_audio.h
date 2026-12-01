#pragma once
#include <stdint.h>

namespace wio_audio {
bool begin(bool (*speakerPower)(bool));
bool ready();
void tone(uint16_t hz, uint16_t durationMs);
// Loudness in percent (10-100); applies from the next note.
void setVolume(uint8_t percent);
void end();
} // namespace wio_audio
