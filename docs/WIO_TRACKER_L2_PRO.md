# Seeed Studio Wio Tracker L2 Pro

The Wio Tracker L2 Pro build runs the standalone LoRa Tunnel application on the 320 Ã— 240 touchscreen. It uses the built-in SX1262 for LoRa, the L76K GNSS receiver for time and position, and the microSD slot for sessions and settings. The ESP32-S3 supplies Wi-Fi and BLE. [Seeed Studio hardware specifications](https://wiki.seeedstudio.com/meshtastic_wio_tracker_l2_intro/)

## Installation

If you already use Bmorcelli Launcher, choose **Wio Tracker L2 Pro** in the installer and download its **Launcher app**. Copy the app binary to microSD, open the SD menu in Launcher, select the file and install it in an application slot. This preserves Launcher.

For a standalone installation, back up your existing firmware and settings first. Choose **Wio Tracker L2 Pro** in the [web flasher](https://valleytech-lora-tunnel.pages.dev/). The factory image starts at address zero and replaces the bootloader and partition table. Connect a USB data cable. To enter ROM download mode, hold **U/B**, tap and release **RST**, then release **U/B**. After flashing, tap **RST** with **U/B** released.

To build from source, run `pio run -e wio-tracker-l2-pro`. PlatformIO writes the Launcher application to `.pio/build/wio-tracker-l2-pro/firmware.bin` and the factory image to the same directory as `firmware.factory.bin`.

## Controls and first run

Insert a FAT32 microSD card. Choose your region on the first-run screen, or use **Skip LoRa** for Wi-Fi and BLE alone. Tap items to open them. With button navigation enabled, **WAKE** advances focus, a short press of **U/B** selects the focused control and holding **U/B** goes back.

- **Wardriver** records sessions to the card. **Stop + Save** closes the current file. GPS coordinates appear when the receiver has a fresh fix. For a first fix, give the antenna a clear view of the sky.
- **Recon** shows passive Wi-Fi and BLE observations. Eligible Axon/TASER body-camera matches use an alternating siren. In **Settings â†’ Alert sounds**, play **Axon siren** to check the speaker from idle. **VOLUME** on that page, or **VOLUME** beneath **MUTE** on the Recon page, opens a volume slider. Tap the track or use **-** / **+** to set 10–100 percent (default 75). Each change plays a short preview tone. The level is kept across reboots. Notes play as a soft sine chime with brief fade-in and fade-out.
- **BAT** at the top shows the estimated charge from measured battery voltage, refreshed every five seconds. A tilde marks the estimate. USB charging and radio load can shift the reading. An unavailable reading appears as two dashes.
- **Messages** lets you choose Meshtastic or MeshCore and use channel or private conversations. Open Messages from Home or the Wardriver LoRa tab. Select LongFast public, LongTurbo public, or a saved Meshtastic or MeshCore channel. Tap Write for a channel message or DMs for a private conversation. Transmission requires confirmation for each messaging session. Both ends need compatible radio settings and keys. [Messaging setup and receipt meanings](MESSAGING.md)
- **Power off** flushes storage and enters deep sleep. A short press of **U/B** wakes the device. Launcher boot selection can affect which application opens after reset.

For serial diagnostics, open the USB port at 115200 baud and send `tunnel status` or `tunnel gps`. The GPS byte and valid sentence counts distinguish an active receiver from a satellite fix.

## Hardware validation

The 0.6.1 application booted from a separate Bmorcelli Launcher slot on a 16 MB Wio Tracker L2 Pro alongside SquachWatch. The touchscreen displayed the 320 Ã— 240 landscape interface and accepted the region selection. The SX1262 initialized with the US LongFast profile at 906.875 MHz. The L76K supplied checksum-valid NMEA sentences over its 9600-baud UART.

A short Wardriver session observed Wi-Fi and BLE traffic, completed Stop + Save on microSD and returned to idle with zero reported drops or errors. The installerâ€™s board picker, Wio manifest, Launcher download and guide were exercised in desktop Chrome using the staged release.

Public LongFast text went both directions between the Wio and a second radio. USB counters recorded one successful transmission and one received text. The tester also reported a two-way MeshCore exchange. The captured USB counters independently identified the Meshtastic session. Wardriver received and decoded three LoRa packets during a separate check.
