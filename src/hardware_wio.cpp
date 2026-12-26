#if defined(LORA_TUNNEL_WIO_L2_PRO)
#include "hardware.h"
#include "board_config.h"
#include "button_input.h"
#include "wio_audio.h"
#include <Preferences.h>
#include <Wire.h>
#include <driver/rtc_io.h>
#include <esp_sleep.h>
#include <cmath>

namespace {
constexpr uint8_t Expander = 0x21, Backlight = 0x2c, Touch = 0x5d, BatteryAdc = 0x48;
constexpr uint8_t Wake = 0, TouchInt = 3, LcdSelect = 4, LcdPower = 5, LcdReset = 6;
constexpr uint8_t TouchReset = 8, GpsReset = 9, Otg = 11, Amp = 12, GpsPower = 13, SdPower = 14,
                  BatteryPower = 15;
SPIClass radioBus(FSPI);
tunnel::ButtonInput user, wake(false);
bool initialized = false, hardwareReady = false, touchReady = false;
uint8_t volumePercent = 75;
uint16_t outputs = 0xffff, directions = 0xffff;

bool writeReg(uint8_t dev, uint8_t reg, uint8_t value) {
  Wire.beginTransmission(dev);
  Wire.write(reg);
  Wire.write(value);
  return Wire.endTransmission() == 0;
}

bool readBytes(uint8_t dev, const uint8_t *address, size_t addressSize, uint8_t *bytes, size_t count) {
  Wire.beginTransmission(dev);
  Wire.write(address, addressSize);
  if (Wire.endTransmission(false) != 0 || Wire.requestFrom(dev, count) != count)
    return false;
  return Wire.readBytes(bytes, count) == count;
}

bool expanderBit(uint8_t reg, uint16_t &state, uint8_t pin, bool high) {
  const uint16_t mask = uint16_t(1U << pin);
  const uint16_t next = high ? state | mask : state & ~mask;
  if (!writeReg(Expander, reg + pin / 8, uint8_t(next >> (pin / 8 * 8))))
    return false;
  state = next;
  return true;
}

bool output(uint8_t pin, bool high) { return expanderBit(2, outputs, pin, high); }
bool inputMode(uint8_t pin, bool input) { return expanderBit(6, directions, pin, input); }

bool initRails() {
  uint8_t bytes[2], reg = 2;
  if (!readBytes(Expander, &reg, 1, bytes, 2))
    return false;
  outputs = uint16_t(bytes[0]) | (uint16_t(bytes[1]) << 8);
  reg = 6;
  if (!readBytes(Expander, &reg, 1, bytes, 2))
    return false;
  directions = uint16_t(bytes[0]) | (uint16_t(bytes[1]) << 8);
  // Load the output latch before changing the direction of a retained pin.
  const struct {
    uint8_t pin;
    bool level;
  } rails[] = {{Otg, false},      {Amp, false},         {GpsReset, true},  {GpsPower, true},
               {SdPower, true},   {BatteryPower, true}, {LcdSelect, true}, {LcdPower, true},
               {LcdReset, false}, {TouchReset, false},  {TouchInt, false}};
  if (!inputMode(Wake, true))
    return false;
  for (const auto &rail : rails)
    if (!output(rail.pin, rail.level) || !inputMode(rail.pin, false))
      return false;
  delay(20);
  if (!output(GpsReset, false) || !output(LcdReset, true) || !output(TouchReset, true))
    return false;
  delay(120);
  return inputMode(TouchInt, true);
}

class PanelLight final : public lgfx::ILight {
public:
  bool init(uint8_t duty) override {
    if (!writeReg(Backlight, 0x00, 1) || !writeReg(Backlight, 0x02, 0) || !writeReg(Backlight, 0x01, 1) ||
        !writeReg(Backlight, 0x04, 0x4e) || !writeReg(Backlight, 0x05, 0xf0))
      return false;
    for (uint8_t i = 0; i < 4; ++i)
      if (!writeReg(Backlight, 0x14 + i, 200))
        return false;
    setBrightness(0);
    if (!writeReg(Backlight, 0x02, 15) || !writeReg(Backlight, 0x0f, 0x55))
      return false;
    delay(5);
    setBrightness(duty);
    return true;
  }
  void setBrightness(uint8_t duty) override {
    Wire.beginTransmission(Backlight);
    Wire.write(0x18);
    for (unsigned i = 0; i < 4; ++i)
      Wire.write(duty);
    Wire.endTransmission();
  }
};

class WioDisplay final : public lgfx::LGFX_Device {
  lgfx::Bus_SPI bus;
  lgfx::Panel_NV3031B panel;
  PanelLight light;

public:
  WioDisplay() {
    auto b = bus.config();
    b.spi_host = SPI3_HOST;
    b.spi_mode = 3;
    b.freq_write = 75000000;
    b.spi_3wire = false;
    b.pin_sclk = board::LCD_SCK;
    b.pin_dc = -1;
    b.pin_io0 = board::LCD_D0;
    b.pin_io1 = board::LCD_D1;
    b.pin_io2 = board::LCD_D2;
    b.pin_io3 = board::LCD_D3;
    bus.config(b);
    panel.setBus(&bus);
    auto p = panel.config();
    p.pin_cs = board::LCD_CS;
    p.pin_rst = -1;
    p.pin_busy = -1;
    p.panel_width = p.memory_width = 240;
    p.panel_height = p.memory_height = 320;
    p.offset_rotation = 0;
    p.rgb_order = true;
    p.invert = true;
    p.readable = false;
    p.bus_shared = false;
    panel.config(p);
    panel.setLight(&light);
    setPanel(&panel);
  }
};
WioDisplay screen;
} // namespace

namespace hw {
bool begin() {
  if (initialized)
    return hardwareReady;
  initialized = true;
  rtc_gpio_deinit(GPIO_NUM_0);
  pinMode(board::USER_BUTTON, INPUT_PULLUP);
  pinMode(board::LORA_CS, OUTPUT);
  digitalWrite(board::LORA_CS, HIGH);
  if (!Wire.begin(board::INTERNAL_SDA, board::INTERNAL_SCL, 100000) || !initRails()) {
    Serial.println("LT WIO expander or peripheral power initialization failed");
    return false;
  }
  const bool lcd = screen.init();
  screen.setRotation(board::DISPLAY_ROTATION);
  screen.setBrightness(150);
  const uint8_t productReg[] = {0x81, 0x40};
  uint8_t id[4];
  touchReady = readBytes(Touch, productReg, 2, id, 4) && id[0] == '9' && id[1] == '1' && id[2] == '1';
  const bool spi = radioBus.begin(board::LORA_SCK, board::LORA_MISO, board::LORA_MOSI, board::LORA_CS);
  const bool audio = wio_audio::begin([](bool on) { return output(Amp, on); });
  Preferences prefs;
  if (prefs.begin("lt-audio", true)) {
    volumePercent = prefs.getUChar("volume", volumePercent);
    prefs.end();
  }
  volumePercent = volumePercent < 10 ? 10 : volumePercent > 100 ? 100 : volumePercent;
  wio_audio::setVolume(volumePercent);
  Serial.printf("LT HARDWARE target=%s lcd=%d touch=%d spi=%d audio=%d\n", board::TARGET_ID, lcd,
                touchReady, spi, audio);
  hardwareReady = lcd && spi;
  return hardwareReady;
}
lgfx::LGFX_Device &display() { return screen; }
SPIClass &radioSpi() { return radioBus; }
bool loraFrontendPresent() { return hardwareReady; }
void setLoRaFrontend(bool, bool) {} // SX1262 DIO2 drives the module's RF switch.
bool inputReady() { return touchReady; }
bool touchPresent() { return touchReady; }
bool pollKeyboard(input::KeyEvent &) { return false; }

TouchState readTouch(uint16_t &x, uint16_t &y) {
  static TouchState last = TouchState::Released;
  static uint16_t lastX = 0, lastY = 0;
  if (!touchReady)
    return TouchState::Unavailable;
  uint8_t point[6];
  const uint8_t status[] = {0x81, 0x4e};
  if (!readBytes(Touch, status, 2, point, sizeof(point)))
    return TouchState::Unavailable;
  if (point[0] & 0x80) {
    const uint8_t contacts = point[0] & 15;
    // Acknowledge a fresh report, including a release. Between reports the
    // previous finger state is still current.
    Wire.beginTransmission(Touch);
    Wire.write(status, 2);
    Wire.write(uint8_t(0));
    if (Wire.endTransmission() != 0)
      return TouchState::Unavailable;
    last = TouchState::Released;
    if (contacts) {
      const uint16_t rawX = point[2] | (uint16_t(point[3]) << 8),
                     rawY = point[4] | (uint16_t(point[5]) << 8);
      if (contacts > 5 || rawX >= 240 || rawY >= 320) {
        last = TouchState::Unavailable;
        return last;
      }
      lastX = 319 - rawY;
      lastY = rawX;
      last = TouchState::Pressed;
    }
  }
  x = lastX;
  y = lastY;
  return last;
}
bool touch(uint16_t &x, uint16_t &y) { return readTouch(x, y) == TouchState::Pressed; }

uint8_t navigationButtons() {
  const uint32_t now = millis();
  uint8_t events = 0;
  const auto press = user.update(now, digitalRead(board::USER_BUTTON) == LOW);
  if (press == tunnel::ButtonEvent::ShortPress)
    events |= Select;
  if (press == tunnel::ButtonEvent::LongPress)
    events |= Back;
  const uint8_t reg = 0;
  uint8_t pins;
  if (readBytes(Expander, &reg, 1, &pins, 1) &&
      wake.update(now, !(pins & 1)) == tunnel::ButtonEvent::ShortPress)
    events |= Next;
  return events;
}
void alertTone(uint16_t hz, uint16_t ms) { wio_audio::tone(hz, ms); }
bool alertAudioReady() { return wio_audio::ready(); }
bool alertVolumeAdjustable() { return wio_audio::ready(); }
uint8_t alertVolume() { return volumePercent; }
void setAlertVolume(uint8_t percent) {
  volumePercent = percent < 10 ? 10 : percent > 100 ? 100 : percent;
  wio_audio::setVolume(volumePercent);
  Preferences prefs;
  if (prefs.begin("lt-audio", false)) {
    prefs.putUChar("volume", volumePercent);
    prefs.end();
  }
}
float batteryVolts() {
  Wire.beginTransmission(BatteryAdc);
  Wire.write(1);
  Wire.write(0xc3);
  Wire.write(0xe3);
  if (Wire.endTransmission() != 0)
    return NAN;
  delay(3);
  const uint8_t reg = 0;
  uint8_t data[2];
  if (!readBytes(BatteryAdc, &reg, 1, data, 2))
    return NAN;
  return int16_t((uint16_t(data[0]) << 8) | data[1]) * 0.00025f;
}
bool prepareSleepHardware() {
  if (digitalRead(board::USER_BUTTON) == LOW)
    return false;
  return esp_sleep_enable_ext0_wakeup(GPIO_NUM_0, 0) == ESP_OK;
}
void cancelSleepPreparation() { esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_EXT0); }
[[noreturn]] void enterDeepSleep() {
  wio_audio::end();
  screen.setBrightness(0);
  writeReg(Backlight, 0x00, 0);
  output(GpsPower, false);
  output(SdPower, false);
  output(BatteryPower, false);
  output(LcdPower, false); // The unpowered GT911 can clamp the I2C bus.
  Wire.end();
  esp_deep_sleep_start();
}
} // namespace hw
#endif
