# AGENTS.md

Instructions for an AI working in this repository. The product is the Vince Knob: a Guition JC3636K518C (Waveshare ESP32-S3-Knob-Touch-LCD-1.8) running the Workstation firmware, plus the Windows companion in `workstation/`.

Read [README.md](README.md) for the human setup guide, [workstation/For Vince.md](workstation/For%20Vince.md) before changing what Vince is told, and [workstation/Start here.md](workstation/Start%20here.md) before changing install steps. Update those files in the same change when behavior Vince can see changes. Rebuild `downloads/AgentDeck-Workstation-Windows.zip` when a file inside the kit changes. Push only when the owner asks.

## Dependencies

Windows companion, installed by `workstation/Install-Workstation.ps1`:

- Node.js 22 or newer
- PowerShell 7 (`pwsh`)
- Microsoft Edge, used for the small app window (`--app`)
- Orca CLI on `PATH` for sessions and `orca account list --json`
- npm package `serialport@13.0.0`, installed into `%LOCALAPPDATA%\AgentDeckWorkstation`
- AgentDeck Bridge 2.1.6 when Wi-Fi or the relay is required: `npx.cmd --yes --package @agentdeck/bridge@2.1.6`

Firmware:

- PlatformIO Core 6.1.19
- The ESP32 Arduino toolchain PlatformIO downloads for env `jc3636k518`
- LVGL 9, ArduinoJson, and the other libraries in `esp32/platformio.ini`
- A USB data cable to the ESP32-S3 interface, USB VID `303A` PID `1001`

The board has a 360×360 round ST77916 display, CST816S touch, and a detent wheel. Backlight PWM is GPIO47. Battery sense is GPIO1 with a 2:1 divider. The DRV2605L on GPIO38 buzzes once per counted detent and once when a finger lands. There is no speaker or buzzer. Do not add a beep. A reset alarm is the status-row bell.

## Do not

- Print or commit the hook token, `settings.json`, Wi-Fi passwords, account emails, or absolute paths under a user profile.
- Show an email on the knob. Usage labels use `planType` or a short fallback such as `main`.
- Grow the firmware serial line buffer to fit a large `sessions_list`. The companion trims that frame under 3900 bytes in `workstation/usb.cjs`.
- Start the companion with `Start-Process` from a short-lived shell. A scheduled task or a long-running `node server.cjs USB` process must own it.
- Flash while `node server.cjs USB` is running. That process owns the serial port. Stop the **AgentDeck Workstation** task, flash, then start the task again.
- Change only one of the page-order lists. The order is duplicated and all copies must match.
- Use `LV_LABEL_LONG_WRAP` for a one-line card field. Wrapping paints over the next line. Use `LV_LABEL_LONG_DOT`.

## Changing a screen

Knob screens are compiled into the firmware. The Windows dashboard does not draw them.

1. Edit the screen in `esp32/src/ui/screens/work_desk.cpp`. Builders are `createHome`, `createUsage`, `createSessions`, `createResources`, `createWeather`, `createPorts`, and `createTimer`. Music is `AudioLink::createScreen()` in `esp32/src/ui/audio_link.cpp`. Settings is `Screens::settingsCreate()` in `esp32/src/ui/screens/settings.cpp`.
2. Keep the page order identical in all of these:
   - `enum Page` in `esp32/src/ui/screens/work_desk_theme.h`
   - both `views` and `screens` arrays in `navigateDesk` in `esp32/src/main.cpp`
   - the gesture-registration array in `uiTask` in `esp32/src/main.cpp`
3. Current order: Home, Model usage, Agent sessions, PC resources, Weather, Dev ports, Focus timer, Music, Settings. The wheel changes pages on Music too. Do not map it to volume. `audio_link.cpp` keeps sending encoder mode `0x00` to the second chip.
4. The wheel calls `navigateDeskWheel`. On Agent sessions it scrolls cards, then continues to the previous or next page. Do not stop at the ends and ask for a second turn.
5. `chrome()` draws the title and the page dots. Dots follow `enum Page`.
6. The battery, link, bell, and play marks are one row on `lv_layer_top()`, created by `initBatteryIndicator()`. They are not per-screen widgets.
7. A control that must be dragged, such as the brightness slider, needs `LV_OBJ_FLAG_GESTURE_BUBBLE` removed. Otherwise a drag is a page swipe. Tappable rows should keep the flag so a sideways swipe still changes pages.
8. The session card is one name and one ellipsized detail line. Do not stack a second detail line on top of it.
9. Home greetings and the word of the day are the three arrays at the top of `work_desk.cpp`. Follow [docs/greeting-note-session.md](docs/greeting-note-session.md). Do not change the day math unless asked.

Provider usage is not a list of model names. `workstation/usage.cjs` walks `orca account list --json` and keeps rows that have a used percent, plus named buckets such as Cursor Models. The wire is one `workstation-usage-v1` row. `esp32/src/net/protocol.cpp` parses it into `UsageBoard` in `esp32/src/state/workstation_telemetry.h`. A row tap arms one silent reset alarm. Empty name fields on that wire are `-`.

Build and flash from the repository root:

```powershell
pio run -d esp32 -e jc3636k518
pio run -d esp32 -e jc3636k518 -t upload --upload-port COMx
```

Replace `COMx` with the ESP32-S3 port. Stop the Workstation task first. After a successful flash, start **AgentDeck Workstation** again. The window task opens the small dashboard. It does not flash the knob.

## Companion

`workstation/server.cjs` serves the dashboard on `127.0.0.1:9251` and, with the `USB` argument, opens the knob serial port. The sign-in task always passes `USB`. Closing the Edge window does not stop Node. Signing out does.

`workstation/orca.cjs` supplies the session title and the one reply line. Orca does not include tool arguments, so the knob cannot press choice buttons inside a chat.

When install behavior changes, change `Install-Workstation.ps1` and the sign-in tasks together. The tasks are **AgentDeck Workstation** (hidden Node) and **AgentDeck Workstation Window** (Edge `--app`). The Start menu shortcut runs `Launch-Workstation.vbs`, which the installer writes.
