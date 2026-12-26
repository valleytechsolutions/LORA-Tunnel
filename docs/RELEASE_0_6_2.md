# LORA Tunnel 0.6.2

The [web flasher](https://valleytech-lora-tunnel.pages.dev/#install) and [website installer](https://valleytechsolutions.tech/pages/lora-tunnel#lora-tunnel-flasher) offer a factory image and a Launcher application for each board. [Download the release on GitHub](https://github.com/valleytechsolutions/LORA-Tunnel/releases/tag/v0.6.2).

## What changed

- All three boards read long sessions in blocks and give the watchdog idle time during upload processing. A reset during an upload pauses automatic retries. Check the service for a receipt before using **Upload now**.
- Cardputer ADV frees 32,400 bytes of display memory for HTTPS and draws directly to the screen while uploading. The keyboard and Cancel remain available. A TLS allocation failure now shows a low-memory message.
- Heltec and Wio add a Recon filter dropdown. Wio also gains softer alert chimes and a saved volume setting.
- MeshCore gains Sacramento Foothills, Czech Narrow and Portugal presets. Existing automatic defaults stay the same. For Czech Narrow choose **Europe 868** and **EU_868-CZ_NARROW** under the MeshCore profile settings.

[Upload behavior](UPLOADS.md) · [Radio profiles](COMBINED_MESH.md) · [Messaging](MESSAGING.md)

## Choose your board

| Hardware | Guide |
| --- | --- |
| Heltec Expansion Kit V2 with high-band V4-R8 | [Heltec guide](USER_GUIDE.md) |
| M5Stack Cardputer ADV with Cap LoRa-1262 (U214) | [Cardputer ADV guide](CARDPUTER_ADV.md) |
| Seeed Studio Wio Tracker L2 Pro | [Wio guide](WIO_TRACKER_L2_PRO.md) |

Back up your settings and sessions first. The **factory image** installs at address zero and replaces the bootloader and partition table. To keep Bmorcelli Launcher, install the matching **Launcher application** from its SD menu. Never write an application-only file at address zero.

CardputerZero runs Linux. Use the separate [CardputerZero 1.3.0 package](https://github.com/valleytechsolutions/LORA-Tunnel/releases/tag/cardputer-zero-v1.3.0).

## Verification and limits

Automated tests exercise SD reads, TLS failures, cancellation, receipt recovery and the interface using simulated hardware. Physical installation, radio exchange, audio playback and live service uploads with the exact 0.6.2 images still need confirmation. The upload reports remain open for field results in [#1](https://github.com/valleytechsolutions/LORA-Tunnel/issues/1) and [#13](https://github.com/valleytechsolutions/LORA-Tunnel/issues/13).

Thanks to Michael A. Cojocari for the Recon and Wio controls and Kayla Healy for the Sacramento Foothills profile. Thanks to everyone who shared reports and test results.
