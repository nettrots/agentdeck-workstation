# AgentDeck Workstation

A Windows companion and firmware for the **Guition JC3636K518C** 360 × 360 rotary touchscreen. The knob shows live Orca sessions, provider usage, weather, and the PC. Turn the wheel to move through chats and into the next page, then hold a card to open its Orca terminal or worktree.

This repository is private. Vince does not need access to it. Hand him the knob and the Windows kit below.

- [Current Windows kit](downloads/AgentDeck-Workstation-Windows.zip)
- [Gift note for Vince](workstation/For%20Vince.md)
- [Setup and controls](workstation/Start%20here.md)
- [Feature record and verification](docs/feature-record.md)
- [Legacy pairing kit](downloads/AgentDeck-Knob-Windows.zip) from before the Workstation customization

## What Vince installs

The kit asks for Node.js 22 or newer, PowerShell 7, and Orca. `Install-Workstation.ps1` registers two sign-in tasks for his Windows user:

- **AgentDeck Workstation** runs the companion with no terminal window and watches for the knob over USB.
- **AgentDeck Workstation Window** opens a small AgentDeck window a few seconds later.

The window shows the knob connection, provider usage, and session controls. Closing it leaves the knob running. **AgentDeck Workstation** on the Start menu opens it again. Signing out of Windows stops the companion until the next sign-in.

Pages on the knob, in order: Home, Model usage, Agent sessions, PC resources, Weather, Dev ports, Focus timer, Settings. Model usage follows the provider windows and named buckets Orca reports. Tap a row to arm a silent reset alarm. This knob has no speaker, so the alarm is the top bell.

The companion source in [workstation/](workstation/) uses AgentDeck Bridge 2.1.6. The installer accepts a weather location. Wi-Fi pairing details stay on the device and the PC used to pair it.

## Firmware

The [ESP32 source](esp32/) is based on [AgentDeck ESP32 2.1.0](https://github.com/puritysb/AgentDeck/commit/285a57d1197c258382da40042c411e88deaa5292). It includes the JC3636K518C board definition, partitions, and Workstation screens. See the upstream [license](LICENSE) and [attribution](ATTRIBUTION.md).

Build with PlatformIO Core 6.1.19 and an ESP32 toolchain.

```powershell
pio run -d esp32 -e jc3636k518
```

The Windows kit has both an app-only image and a factory-format image. To preserve pairing on an already-paired knob, flash the app-only image at offset `0x10000`. Use the USB interface that identifies as an ESP32-S3.
