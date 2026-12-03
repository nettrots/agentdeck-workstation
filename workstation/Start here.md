# AgentDeck Workstation for Windows

If you are setting this knob up for the first time, start with [For Vince](For%20Vince.md).

AgentDeck Workstation shows live local Orca sessions, including Codex and Cursor, alongside Windows-native Claude Code and GitHub Copilot CLI activity. Search by project, filter by agent or status, and use **Open terminal** or **Open worktree** to jump into Orca. Model names appear when the source reports them.

## Set up on another Windows PC

1. Install Node.js 22 or newer, PowerShell 7, and Microsoft Edge. Extract this ZIP to a folder and open PowerShell there. Edge provides the AgentDeck window. Orca must be installed and signed in before sessions and model usage can appear.
2. Choose a connection mode and start AgentDeck as shown below.
3. Run `./Install-Workstation.ps1`. This adds status hooks alongside existing Claude Code and Copilot CLI configuration for your Windows user. Open fresh Claude Code or Copilot CLI sessions so their hooks load. Keep Orca running to show its sessions.
4. The installer starts the companion when you sign in and opens a small AgentDeck window. The window shows the knob connection, provider usage, and session controls. Closing it leaves the knob running. Open **AgentDeck Workstation** from the Start menu to show it again. Signing out stops it until the next sign-in. The commands below are only for changing connection mode.

### USB-C desk setup

Plug the knob directly into the PC with a USB-C data cable. The sign-in tasks already run USB mode. Start AgentDeck in USB mode by hand only when those tasks are stopped:

```powershell
npx.cmd --yes --package @agentdeck/bridge@2.1.6 agentdeck daemon start --loopback
```

The sign-in tasks already run USB mode and open the AgentDeck window. The cable supplies power and data. The window says **Knob USB** and the port name when the connection is up. On the knob, **Agent sessions** shows **USB CONNECTED**. If Windows does not see an ESP32 USB Serial Device, flip the USB-C plug at the knob and reconnect it.

To read the companion log in a console, stop the sign-in task so only one process owns the USB port:

```powershell
Stop-ScheduledTask -TaskName 'AgentDeck Workstation'
& "$env:LOCALAPPDATA\AgentDeckWorkstation\Start Workstation.cmd" USB
```

Run `Start-ScheduledTask -TaskName 'AgentDeck Workstation'` when you want the sign-in task to own it again.

### Wi-Fi setup

Start AgentDeck in Wi-Fi mode:

```powershell
npx.cmd --yes --package @agentdeck/bridge@2.1.6 agentdeck daemon start --local
```

Connect the knob with its USB data cable and run `./Pair-AgentDeck-Knob.ps1` once. Choose a 2.4 GHz network that can reach the PC. Leave the AgentDeck sign-in tasks running. Once paired, the knob can use a USB charger for power. Look for **WI-FI CONNECTED** on Agent sessions.

To switch AgentDeck modes, stop it with `npx.cmd --yes --package @agentdeck/bridge@2.1.6 agentdeck daemon stop`, then start the mode you want. The Workstation sign-in task can keep running. A previous successful Wi-Fi pairing can be reused on the same PC and network. Weather uses the PC's internet connection in both modes.

### Bluetooth setup

1. Leave the AgentDeck sign-in tasks running. They already use USB mode.
2. Give the knob USB power. On its **Settings** screen, tap **Enable Bluetooth**. The knob restarts into Bluetooth mode. Open **Settings** again for the six-digit PIN.
3. In Windows, open **Settings → Bluetooth & devices → Add device → Bluetooth**. Choose **Vince Knob** and enter the PIN shown on the knob. If the PIN has expired, enable Bluetooth again on the knob.
4. Open the AgentDeck window from the Start menu, click **Connect Bluetooth**, and choose **Vince Knob**. Leave that window open during Bluetooth use. The sessions page shows **BLUETOOTH CONNECTED**.
5. After a reboot, click **Connect Bluetooth** again to reconnect. Tap **Bluetooth on** in Settings to restart into Wi-Fi mode. To move the knob to a different PC, hold the Bluetooth button while Bluetooth mode is on to clear its saved pairing, then enable Bluetooth again.

The installer defaults to AgentDeck port `9120`. If your companion uses a different port, pass `-CompanionPort` to the installer and `-BridgePort` to the pairing helper with that port number.

To enable weather, pass `-WeatherCity 'New York City' -WeatherLatitude 40.71 -WeatherLongitude -74.01` to the installer, substituting your city and coordinates. Restart Workstation after a location change. Forecasts use [Open-Meteo](https://open-meteo.com/en/docs). When it is unavailable, U.S. locations use the remaining hours in the [National Weather Service forecast](https://www.weather.gov/documentation/services-web-api).

## Use the knob after the firmware update

- The knob greets Vince in a different language each day. The home forecast shows current conditions, precipitation chance, and the high and low. The daily word alternates between Filipino (Tagalog) and advanced English. Uppercase syllables mark stress in the pronunciation guide. Tap Byte the pixel cat for a brief reaction. [Diksiyonaryo.ph](https://diksiyonaryo.ph/word/salamat) · [Tagalog pronunciation](https://www.tagaloglang.com/basic/tagalog-pronunciation/) · [Cambridge English Dictionary](https://dictionary.cambridge.org/dictionary/english/ephemeral)
- On **Agent sessions**, turn the wheel to browse chats. The card shows the chat name and one line for the agent's latest reply, or the written choices when that reply asks a question. The knob lists Orca sessions. Windows Claude and Copilot hook reports stay in the AgentDeck window and leave it about 8 minutes after they stop reporting, unless one is waiting for permission. Keep turning past the first session for Model usage, or past the last session for PC resources. Each colored tick around the dial is a session, with the thicker tick marking your selection. Amber means attention, blue means working, and green means ready or finished.
- Press and hold a card marked **Hold to open** to focus its Orca terminal, or **Hold for worktree** to open the worktree containing a native Orca chat. The Windows companion must be running. The AgentDeck window can stay closed.
- Swipe sideways to switch between Home, Model usage, Agent sessions, PC resources, Weather, Dev ports, Focus timer, Music, and Settings. The highlighted marker at the bottom shows your place. The wheel switches pages when you are off Agent sessions. A turn and a tap buzz.
- **Music** shows the track from a phone paired to the knob. Plug headphones or a speaker into the jack. Prev, Play, and Next control that playback. The wheel still changes pages.
- Every page shows a status row at the top: battery, then the live link, then session counts. **EXT** means external power. The link is teal for USB, violet for Bluetooth, blue for Wi-Fi, and an amber warning when no companion is attached. A bell with a number counts sessions that need you. A bell with no number means a usage window you armed has reset. A play mark counts sessions that are working. The brightness slider is in **Settings**.
- **Model usage** is the second page. It lists the provider windows and model buckets Orca reports with a used percent, including extra accounts. Orca does not send a separate row for every model name. Where a provider reports buckets, such as Cursor Models, those names are the rows. Tap a row to arm a reset alarm for its soonest window, tap it again to cancel, and tap it when the bell is on to clear the alarm. This knob has no speaker, so the alarm is the top bell on every page. The page refreshes about once a minute.
- **PC resources** shows Windows CPU, memory, and system-drive usage with remaining disk space. **Local dev ports** checks whether local TCP ports `3000`, `5173`, `8000`, and `8080` accept a connection.
- **Weather** shows current conditions, temperature in Fahrenheit, today's high and low, and today's peak precipitation chance. It refreshes every 15 minutes when the service is reachable.
- On the focus timer, tap **5 / 25 min** to choose a preset. Use **Start**, **Pause**, and **Reset** to control the timer. The ring tracks the time remaining.
- Handle prompts and approvals in the coding agent. The knob shows the agent, chat name, state, and the latest line Orca reports. The buttons inside an Orca chat are not included in that report, so a choice has to be tapped in the chat.

## Files and recovery

The included factory-format firmware image targets the Guition JC3636K518C rotary model. Keep it with this kit for reinstalls. The original Claude settings backup is in `%LOCALAPPDATA%\AgentDeckWorkstation\backups` on each PC where the installer runs. Recent activity is in the AgentDeck window while you are signed in.

[AgentDeck CLI guide](https://github.com/puritysb/AgentDeck/blob/master/docs/cli.md) · [Copilot CLI hooks](https://docs.github.com/en/copilot/how-tos/copilot-cli/customize-copilot/use-hooks) · [Orca hooks](https://orca.dev/docs/agents/hooks-memory)
