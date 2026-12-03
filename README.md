# AgentDeck Workstation

A Windows companion and firmware for the **Guition JC3636K518C** 360 × 360 rotary touchscreen. The knob shows live Orca sessions, provider usage, weather, and the PC. Turn the wheel to move through chats and into the next page, then hold a card to open its Orca terminal or worktree.

This repository is private. Vince does not need access to it. Hand him the knob and the Windows kit below.

- [Current Windows kit](downloads/AgentDeck-Workstation-Windows.zip)
- [Quick start](QUICK-START.md)
- [Gift note for Vince](workstation/For%20Vince.md)
- [Setup and controls](workstation/Start%20here.md)
- [Feature record and verification](docs/feature-record.md)
- [AI instructions](AGENTS.md)
- [Legacy pairing kit](downloads/AgentDeck-Knob-Windows.zip) from before the Workstation customization

## What Vince installs

The kit asks for Node.js 22 or newer, PowerShell 7, and Orca. `Install-Workstation.ps1` registers two sign-in tasks for his Windows user:

- **AgentDeck Workstation** runs the companion with no terminal window and watches for the knob over USB.
- **AgentDeck Workstation Window** opens a small AgentDeck window a few seconds later.

The window shows the knob connection, provider usage, and session controls. Closing it leaves the knob running. **AgentDeck Workstation** on the Start menu opens it again. Signing out of Windows stops the companion until the next sign-in.

Pages on the knob, in order: Home, Model usage, Agent sessions, PC resources, Weather, Dev ports, Focus timer, Music, Settings. Model usage follows the provider windows and named buckets Orca reports. Tap a row to arm a silent reset alarm. This knob has no speaker, so the alarm is the top bell. A turn and a tap buzz. Music shows the track from a phone paired to the knob, with Prev, Play, and Next. Sound comes from the headphone jack. The wheel still changes pages.

The companion source in [workstation/](workstation/) uses AgentDeck Bridge 2.1.6. The installer accepts a weather location. Wi-Fi pairing details stay on the device and the PC used to pair it. AI assistants working in this repo should follow [AGENTS.md](AGENTS.md).

## Dependencies

Vince's PC needs:

- [Node.js 22](https://nodejs.org/) or newer
- [PowerShell 7](https://learn.microsoft.com/powershell/scripting/install/installing-powershell-on-windows)
- Microsoft Edge, which supplies the small AgentDeck window
- [Orca](https://orca.dev/), signed in to the accounts that should appear on Model usage

The installer downloads `serialport@13.0.0` into `%LOCALAPPDATA%\AgentDeckWorkstation`. Wi-Fi pairing and the AgentDeck relay use Bridge 2.1.6 through `npx`. USB mode does not need a separate terminal after installation.

Firmware builds need PlatformIO Core 6.1.19. The first build downloads the ESP32 toolchain and LVGL 9.

## Changing a screen

The knob screens are firmware, not the Windows dashboard. Edit `esp32/src/ui/screens/work_desk.cpp` for Home, Model usage, Agent sessions, PC resources, Weather, Dev ports, and the focus timer. Edit `esp32/src/ui/audio_link.cpp` for Music. Edit `esp32/src/ui/screens/settings.cpp` for Settings.

Page order has to stay the same in `enum Page` in `esp32/src/ui/screens/work_desk_theme.h` and in both screen arrays in `esp32/src/main.cpp`. The order is Home, Model usage, Agent sessions, PC resources, Weather, Dev ports, Focus timer, Music, Settings. The wheel scrolls through Agent sessions and then continues onto the next page. On every other page, including Music, the wheel changes pages.

Build and flash with the Workstation task stopped, so the serial port is free:

```powershell
Stop-ScheduledTask -TaskName 'AgentDeck Workstation'
pio run -d esp32 -e jc3636k518 -t upload --upload-port COMx
Start-ScheduledTask -TaskName 'AgentDeck Workstation'
```

Use the COM port Windows shows for the ESP32-S3. The app-only image in the Windows kit is the `firmware.bin` from that build, at flash offset `0x10000`. See [AGENTS.md](AGENTS.md) for the layout limits: one detail line on a session card, no speaker, and the usage wire format.

## Firmware

The [ESP32 source](esp32/) is based on [AgentDeck ESP32 2.1.0](https://github.com/puritysb/AgentDeck/commit/285a57d1197c258382da40042c411e88deaa5292). It includes the JC3636K518C board definition, partitions, and Workstation screens. See the upstream [license](LICENSE) and [attribution](ATTRIBUTION.md).

Build with PlatformIO Core 6.1.19 and an ESP32 toolchain.

```powershell
pio run -d esp32 -e jc3636k518
```

The Windows kit has both an app-only image and a factory-format image. To preserve pairing on an already-paired knob, flash the app-only image at offset `0x10000`. Use the USB interface that identifies as an ESP32-S3.
