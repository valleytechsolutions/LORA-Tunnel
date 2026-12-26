# LORA Tunnel web installer

Choose the Wio Tracker L2 Pro, Heltec Expansion V2 / V4-R8 high-band, or Cardputer ADV with Cap LoRa-1262. All three report ESP32-S3 over USB. Select the model printed on your device. Changing hardware in the installer clears the previous confirmation.

The factory image replaces the bootloader and partition table. To keep Bmorcelli Launcher, select the board and download its **Launcher app**. Install that file from the SD menu in Launcher. [Wio instructions](WIO_TRACKER_L2_PRO.md) · [Cardputer instructions](CARDPUTER_ADV.md) · [Heltec recovery](RECOVERY.md)

Open the [LORA Tunnel web installer](https://valleytech-lora-tunnel.pages.dev/) or the [Valleytech Solutions project page](https://valleytechsolutions.tech/pages/lora-tunnel). Source is hosted on [GitHub](https://github.com/valleytechsolutions/LORA-Tunnel); the [Gitea packaged distribution](https://git.churchofmalware.org/Valleytech/LORA-Tunnel) contains release artifacts and complete source ZIPs. Source builds remain available through the [README](../README.md#build-and-flash-from-source). Physical flashing through the browser remains unverified; successful command-line installation is recorded separately.

## Install

1. Confirm the board model and radio variant. The supported Heltec model is the 863–928 MHz V4-R8 with Expansion Kit V2. The Cardputer ADV requires the U214 radio cap. The Wio Tracker L2 Pro uses its internal radio.
2. Back up your existing firmware and settings before using a factory image. Prepare your microSD card using [SD setup](../sdcard/README.md).
3. Open the verified installer over HTTPS in a desktop browser with Web Serial support, such as Chrome or Edge. Use a USB data cable and close serial monitors or other applications holding the port. ESP Web Tools' [official documentation](https://esphome.github.io/esp-web-tools/) describes the browser/security requirements.
4. Select the exact release and matching board on the installer, connect, and choose the confirmed device port. Review the release notes and install prompt before writing. **Leave “Erase device” unchecked when relying on scoped recovery.** A full-chip erase changes regions outside that recovery set and requires a verified full-chip backup/recovery plan; the test unit's full backup did not pass that check.
5. Wait for installation to finish. Reconnect/restart if prompted, then check that LORA Tunnel boots, storage is available and the screen responds. Installation success alone does not prove GPS, SD file integrity or RF coverage.
6. At first run, select a compatible region or **Skip LoRa** for Wi-Fi/BLE only. Choose Wardriver or Recon and start a short test. Stop and let saving finish. Settings provides region changes and **Power → Power Off** with confirmation; USER wakes from that software sleep. Follow the [hardware checklist](TEST_CHECKLIST.md) before relying on a drive session.

If the port is unavailable, first check the cable, power, permissions and other serial applications. For a Wio, follow the [U/B and RST procedure](WIO_TRACKER_L2_PRO.md#installation). For Heltec, use the documented V4-R8 procedure in [RECOVERY.md](RECOVERY.md); button names and sequences from unrelated ESP32 boards are not interchangeable. If flashing stops at flash-size configuration, the test unit required esptool 5.4.0's legacy stub; follow the explicit [command-line fallback](RECOVERY.md#legacy-stub-installation-fallback). A browser console is optional after installation, and standalone firmware does not wait for one.

## Images and updates

The installer manifest must pair one published version with its matching merged ESP32-S3 image and checksums. A merged factory image contains bootloader, partitions and application at their intended offsets. The application-only `firmware.bin` must not be substituted at address 0. Use the release's exact manifest/artifacts or PlatformIO's upload target rather than manually combining unrelated versions.

The high-band website gate accepts only the release target `heltec-v4-r8-tft-high-band`, ESP32-S3, 16 MB flash and 8 MB PSRAM, with one merged-image manifest entry at offset zero. It checks metadata consistency and requires explicit hardware confirmation; it does not identify the radio/expansion variant physically or hash the downloaded image in the browser. Release assembly and publication checks verify artifact hashes separately. The old US-only public release and its archived checksums remain distinct.

First-run profile selection happens on the device, not in ESP Web Tools. A valid existing SD configuration can preserve an older US profile. Region selection changes LoRa only; the radio still listens to one frequency/modem configuration at a time. [Region table and saved-setting precedence](REGIONS.md)

These targets store credentials on microSD and do not implement Improv Wi-Fi provisioning. Version 0.5.0 supports opt-in WiGLE, Wardrift and WDGWars uploads on both boards while capture is stopped and saved. ESP Web Tools' optional Wi-Fi features do not add those capabilities to this firmware. Keep the SD card's private configuration and sessions out of published firmware/source artifacts.

The web installer uses [ESP Web Tools](https://github.com/esphome/esp-web-tools), pinned to 10.4.0 under Apache-2.0. Its retained license and provenance are under `web/vendor/esp-web-tools-10.4.0/`. Original firmware code is MIT licensed; imported component licenses remain separate. [Full attribution](THIRD_PARTY.md).
