# AgentDeck Workstation feature record

| Feature | Status | Evidence |
| --- | --- | --- |
| Local Windows browser dashboard | Verified live | Checked the redesigned view in the browser with live rows, status counts, and the Active, Needs attention, and Finished filters. Includes agent filter, project search, and run history. |
| Claude Code lifecycle feed | Installed | Added status-only hooks and checked all existing Claude hook groups against the backup. A fixture appeared in the dashboard and AgentDeck roster as working. |
| GitHub Copilot CLI lifecycle feed | Installed | Added a separate user hook file. Orca’s existing Copilot hook file is present. A fixture appeared in both surfaces as needing attention. |
| Live Orca sessions | Verified live | Read live Codex and Cursor sessions from Orca and verified the dashboard connection to AgentDeck. The model is shown when the source provides it. |
| Open in Orca | Installed | Checked that a live Cursor row resolves to its exact terminal. For structured chats, the button targets the worktree. Opening a real terminal or worktree from the dashboard has not been exercised. |
| Press and hold to open in Orca | Relay verified | A simulated knob press opened a live Cursor terminal and returned success. The same gesture opens the worktree for native chats. The physical long press has not been exercised. |
| AgentDeck Wi-Fi link | Verified | The new firmware booted and registered directly with the Windows companion after the update. The knob reported five live roster entries, two working. |
| Rotary navigation and horizontal swipes | Installed | The wheel turns through the Agents list and continues to the previous or next page past either end. Swipes also change pages. The physical wheel still needs a hands-on check. |
| Battery and brightness | Installed | All nine pages share a top row: battery estimate or external power, the live USB, Bluetooth, or Wi-Fi link, and counts for sessions that need attention or are working. A bell with no number is a usage-reset alarm. Settings adjusts the knob backlight with PWM. |
| Model usage | Installed | The second page lists provider windows and named buckets from `orca account list`, capped at five rows. A live encode showed Codex, Grok, Cursor Models, and an AntiGravity account count. Claude stays hidden until Orca reports a percent. |
| Usage reset alarm | Installed | Tap a usage row to arm the soonest reset, tap again to cancel, and tap while the bell is lit to clear it. The board has no speaker, so the alarm is the status bell. |
| Agent sessions view | Installed | One large card shows the chat name, agent, and color-coded status, plus the latest assistant line and up to two choices when that line asks a question. Sessions are ordered by urgency. |
| Round session ring | Included in firmware | Static, color-coded ticks show each session. The brighter, thicker tick follows the selection. The session card uses the same accent. |
| PC resources | Included in firmware | CPU, memory, system-drive usage and free capacity are sampled on the local Windows PC. |
| Weather | Configured for New York City on this PC | Current temperature and conditions, today's high and low, and precipitation chance in a round-screen layout. The handoff installer accepts a location. |
| Local dev ports | Included in firmware | Tracks whether ports 3000, 5173, 8000, and 8080 are listening on the PC. |
| 5- and 25-minute focus timer | Installed | Includes start, pause, reset, and completion indication. |
| Vibration | Installed | Each counted detent and each finger-down buzzes the DRV2605L. The usage alarm stays silent. |
| Music page | Installed | The page before Settings shows a phone track and Prev, Play, and Next. Audio comes out of the headphone jack. The wheel still changes pages and does not set volume. |
| Round Wi-Fi and display settings | Installed | Centered Wi-Fi and bridge details, brightness, and reset and reboot buttons. Checked fit against the 360 × 360 circular area and verified the knob reconnected after the flash. |
| Windows handoff kit | Ready | Includes the quick start, Vince's gift note, pairing helper, and the firmware image flashed on this knob. At sign-in the companion starts without a terminal and a small Edge app window opens with the dashboard and knob controls. |
| Six-screen visual refresh | Included in firmware | Larger Montserrat headings, a shared gradient background and page markers, color-coded live gauges, a countdown ring, and grouped settings. Animations run on page entry or metric updates. |
| Vince’s home screen | Included in firmware | Boots to a multilingual daily greeting, conditions and precipitation chance, alternating Filipino and advanced English vocabulary, and an interactive pixel cat. |
| USB-C and Wi-Fi connection modes | Included in firmware | USB-C carries power and data. Wi-Fi mode uses the saved PC pairing. The sessions page names the active transport, and both transports can send the Orca open request. |
| Bluetooth Low Energy | Verified on Windows | Pair in Windows Settings with the PIN shown on the knob, then connect in the Workstation dashboard in desktop Chrome or Edge. The knob received PC metrics and weather over Bluetooth with Wi-Fi off. The same link carries session data and Orca requests. |

The hook fixtures exercised the installed handlers and data path. A fresh session in each work agent is the live check for that agent’s hook loading. The dashboard and hook installer here target Windows-native Claude Code and Copilot CLI sessions. The browseable activity list is scoped to the current dashboard run.
