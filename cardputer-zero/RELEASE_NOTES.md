# LORA Tunnel for CardputerZero 1.3.0

This Linux application runs on the M5Stack CardputerZero with the Cap LoRa-1262. Use the Debian package below. The ESP32 web flasher is for other boards.

## What's new

- Navigate with the printed arrows without holding Fn. Text fields still accept letters. Use **G** in Recon details to open the signal finder.
- Recon adds warnings for open and secured Wi-Fi networks sharing a name and for bursts of Bluetooth advertisements. Guest networks and crowds can cause false alarms. The new incident history is bounded.
- Choose from 18 Recon categories. Fleet routers, smart speakers and the Dragon Detector fox test beacon start disabled. The new conflict and burst warnings are enabled on upgrade and can be changed under **Settings → Recon → Categories**.
- MeshCore adds Sacramento Foothills. Czech Narrow accepts both `EU_868-CZ_NARROW` and the existing `EU_868-CZECH` setting.
- The Brazil public profile and two Australian profiles at 923.125 MHz are available for reception. Profiles beyond the cap's nominal transmit band are labeled **RX only**.

## Install or update

Back up your settings and sessions. On the CardputerZero, run this command in a terminal or over SSH.

```sh
curl -fL -o /tmp/lora-tunnel.deb https://github.com/valleytechsolutions/LORA-Tunnel/releases/download/cardputer-zero-v1.3.0/lora-tunnel-cardputer-zero.deb && sudo apt install -y /tmp/lora-tunnel.deb && sudo reboot
```

After reboot, open **LORA Tunnel** in APPLaunch. The two Debian downloads contain the same package. Check either against `SHA256SUMS`.

[Controls and setup](https://github.com/valleytechsolutions/LORA-Tunnel/blob/cardputer-zero-v1.3.0/cardputer-zero/README.md) · [Previous release](https://github.com/valleytechsolutions/LORA-Tunnel/releases/tag/cardputer-zero-v1.2.1)

Linux tests cover navigation, saved settings, alert handling and transmit restrictions. Hardware installation and reception depend on the device and local radio environment.

Thanks to Kayla Healy for navigation and the Sacramento profile, Julio Cesar Mauro for the Brazil channel report and contribution, and everyone who tested and shared feedback.
