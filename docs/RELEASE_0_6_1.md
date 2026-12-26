# LORA Tunnel 0.6.1

The [web installer](https://valleytech-lora-tunnel.pages.dev/#install) and [GitHub release](https://github.com/valleytechsolutions/LORA-Tunnel/releases/tag/v0.6.1) offer a factory image and a Launcher app for each board.

| Choose this board | Required hardware | Audio output |
| --- | --- | --- |
| [Heltec Expansion Kit V2 / V4-R8](USER_GUIDE.md) | High-band V4-R8 with the TFT expansion kit | Buzzer |
| [M5Stack Cardputer ADV](CARDPUTER_ADV.md) | Cap LoRa-1262 (U214) | Speaker |
| [Seeed Studio Wio Tracker L2 Pro](WIO_TRACKER_L2_PRO.md) | L2 Pro with its built-in SX1262 | Speaker |

The upper-right corner shows battery percentage estimated from cell voltage. **Settings → Alert sounds** previews the 26 Dragon Detector tones and the alternating Axon siren. **Messages** offers Meshtastic LongFast and LongTurbo public shortcuts, saved Meshtastic and MeshCore channels and private conversations. [Alert sounds](ALERTS.md) · [Messaging](MESSAGING.md)

For a standalone USB installation, choose the factory image for your exact board. To keep Bmorcelli Launcher, choose the matching **Launcher app** and install it from Launcher's SD menu.

## Verification

All three production targets built from the same tagged source. The factory images, their embedded applications and the separate Launcher downloads were checked. On the Wio Tracker L2 Pro, the owner confirmed the top-right battery indicator, heard the siren preview and exchanged public messages in both directions on Meshtastic LongFast and MeshCore. The siren check used the preview in Settings.

The Heltec and Cardputer ADV images passed software and packaging checks. Physical installation, the battery reading and playback on those two boards are still unverified for these exact images.
