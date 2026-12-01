# AgentDeck Workstation

A Windows companion and firmware for the **Guition JC3636K518C** 360 × 360 rotary touchscreen. The knob shows live Orca, Claude Code, and GitHub Copilot CLI activity. Turn the wheel to choose a session, then hold its card to open its Orca terminal or worktree. Swipe for PC resources, weather, local dev ports, the focus timer, and settings.

- [Current Windows kit](downloads/AgentDeck-Workstation-Windows.zip)
- [Setup and controls](workstation/Start%20here.md)
- [Feature record and verification](docs/feature-record.md)
- [Legacy pairing kit](downloads/AgentDeck-Knob-Windows.zip) from before the Workstation customization

The [Windows companion source](workstation/) uses Node.js 22 or later, PowerShell 7, and AgentDeck Bridge 2.1.6. The installer accepts a weather location. Wi-Fi pairing details stay on the device and the PC used to pair it.

## Firmware

The [ESP32 source](esp32/) is based on [AgentDeck ESP32 2.1.0](https://github.com/puritysb/AgentDeck/commit/285a57d1197c258382da40042c411e88deaa5292). It includes the JC3636K518C board definition, partitions, and Workstation screens. See the upstream [license](LICENSE) and [attribution](ATTRIBUTION.md).

Build with PlatformIO Core 6.1.19 and an ESP32 toolchain.

```powershell
pio run -d esp32 -e jc3636k518
```

The Windows kit has both an app-only image and a factory-format image. To preserve pairing on an already-paired knob, flash the app-only image at offset `0x10000`. Use the USB interface that identifies as an ESP32-S3.
