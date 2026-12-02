# AgentDeck Workstation for Windows

AgentDeck Workstation shows live local Orca sessions, including Codex and Cursor, alongside Windows-native Claude Code and GitHub Copilot CLI activity. Search by project, filter by agent or status, and use **Open terminal** or **Open worktree** to jump into Orca. Model names appear when the source reports them.

## Set up on another Windows PC

1. Install Node.js 22 or newer and PowerShell 7. Extract this ZIP to a folder and open PowerShell there.
2. Choose a connection mode and start AgentDeck as shown below.
3. Run `./Install-Workstation.ps1`. This adds status hooks alongside existing Claude Code and Copilot CLI configuration for your Windows user. Open fresh Claude Code or Copilot CLI sessions so their hooks load. Keep Orca running to show its sessions.
4. Start Workstation using the command in your connection mode below. Keep it running during your work session. The [dashboard](http://127.0.0.1:9251/) is optional.

### USB-C desk setup

Plug the knob directly into the PC with a USB-C data cable. Start AgentDeck in USB mode:

```powershell
npx.cmd --yes --package @agentdeck/bridge@2.1.6 agentdeck daemon start --loopback
```

Start Workstation with `& "$env:LOCALAPPDATA\AgentDeckWorkstation\Start Workstation.cmd" USB`. The cable supplies power and data. The **Agent sessions** screen shows **USB CONNECTED** after Workstation attaches. If Windows does not see an ESP32 USB Serial Device, flip the USB-C plug at the knob and reconnect it.

### Wi-Fi setup

Start AgentDeck in Wi-Fi mode:

```powershell
npx.cmd --yes --package @agentdeck/bridge@2.1.6 agentdeck daemon start --local
```

Connect the knob with its USB data cable and run `./Pair-AgentDeck-Knob.ps1` once. Choose a 2.4 GHz network that can reach the PC. Start Workstation with `& "$env:LOCALAPPDATA\AgentDeckWorkstation\Start Workstation.cmd"`. Once paired, the knob can use a USB charger for power. Look for **WI-FI CONNECTED** on Agent sessions.

To switch modes, close Workstation, stop AgentDeck with `npx.cmd --yes --package @agentdeck/bridge@2.1.6 agentdeck daemon stop`, then follow the steps for the new mode. A previous successful Wi-Fi pairing can be reused on the same PC and network. Weather uses the PC's internet connection in both modes.

### Bluetooth setup

1. Start AgentDeck with the USB section's `--loopback` command. Start Workstation with `& "$env:LOCALAPPDATA\AgentDeckWorkstation\Start Workstation.cmd"`.
2. Give the knob USB power. On its **Settings** screen, tap **Enable Bluetooth**. The knob restarts into Bluetooth mode. Open **Settings** again for the six-digit PIN.
3. In Windows, open **Settings → Bluetooth & devices → Add device → Bluetooth**. Choose **Vince Knob** and enter the PIN shown on the knob. If the PIN has expired, enable Bluetooth again on the knob.
4. In desktop Chrome or Edge, open the [Workstation dashboard](http://127.0.0.1:9251/), click **Connect Bluetooth**, and choose **Vince Knob**. Leave the tab open during Bluetooth use. The sessions page shows **BLUETOOTH CONNECTED**.
5. After a reboot, click **Connect Bluetooth** again to reconnect. Tap **Bluetooth on** in Settings to restart into Wi-Fi mode. To move the knob to a different PC, hold the Bluetooth button while Bluetooth mode is on to clear its saved pairing, then enable Bluetooth again.

The installer defaults to AgentDeck port `9120`. If your companion uses a different port, pass `-CompanionPort` to the installer and `-BridgePort` to the pairing helper with that port number.

To enable weather, pass `-WeatherCity 'New York City' -WeatherLatitude 40.71 -WeatherLongitude -74.01` to the installer, substituting your city and coordinates. Restart Workstation after a location change. Forecasts use [Open-Meteo](https://open-meteo.com/en/docs). When it is unavailable, U.S. locations use the remaining hours in the [National Weather Service forecast](https://www.weather.gov/documentation/services-web-api).

## Use the knob after the firmware update

- The knob greets Vince in a different language each day. The home forecast shows current conditions, precipitation chance, and the high and low. The daily word alternates between Filipino (Tagalog) and advanced English. Uppercase syllables mark stress in the pronunciation guide. Tap Byte the pixel cat for a brief reaction. [Diksiyonaryo.ph](https://diksiyonaryo.ph/word/salamat) · [Tagalog pronunciation](https://www.tagaloglang.com/basic/tagalog-pronunciation/) · [Cambridge English Dictionary](https://dictionary.cambridge.org/dictionary/english/ephemeral)
- On **Agent sessions**, turn the wheel to browse projects. The wheel stops at each end of the list. Double-tap the session card at the first session for Home or at the last session for PC resources. With one or zero sessions, turn toward the page you want and double-tap. Each colored tick around the dial is a session, with the thicker tick marking your selection. Amber means attention, blue means working, and green means ready or finished.
- Press and hold a card marked **Hold to open** to focus its Orca terminal, or **Hold for worktree** to open the worktree containing a native Orca chat. The Windows companion must be running. The dashboard can stay closed.
- Swipe sideways to switch between Home, Agent sessions, PC resources, Weather, Dev ports, Focus timer, and Settings. The highlighted marker at the bottom shows your place. The wheel switches pages when you are off Agent sessions.
- **PC resources** shows Windows CPU, memory, and system-drive usage with remaining disk space. **Local dev ports** checks whether local TCP ports `3000`, `5173`, `8000`, and `8080` accept a connection.
- **Weather** shows current conditions, temperature in Fahrenheit, today's high and low, and today's peak precipitation chance. It refreshes every 15 minutes when the service is reachable.
- On the focus timer, tap **5 / 25 min** to choose a preset. Use **Start**, **Pause**, and **Reset** to control the timer. The ring tracks the time remaining.
- Handle prompts and approvals in the coding agent. The knob receives the agent, project, reported model, state, and timing.

## Files and recovery

The included factory-format firmware image targets the Guition JC3636K518C rotary model. Keep it with this kit for reinstalls. The original Claude settings backup is in `%LOCALAPPDATA%\AgentDeckWorkstation\backups` on each PC where the installer runs. The browser’s recent activity is available while the Workstation process is running.

[AgentDeck CLI guide](https://github.com/puritysb/AgentDeck/blob/master/docs/cli.md) · [Copilot CLI hooks](https://docs.github.com/en/copilot/how-tos/copilot-cli/customize-copilot/use-hooks) · [Orca hooks](https://orca.dev/docs/agents/hooks-memory)
