# Vince, this knob is yours

This round screen is a desk companion for the coding agents you run in Orca. The firmware on it is already current. Plug it into your Windows PC with a USB-C cable that carries data.

## Set it up once

1. Install [Node.js 22](https://nodejs.org/) or newer, PowerShell 7, and Microsoft Edge. Edge is the small AgentDeck window.
2. Install Orca and sign in to the accounts you want on the usage page.
3. Unzip this kit. In PowerShell, open the folder and run the installer. This example uses New York City weather. Change the city, latitude, and longitude if you want another place.

```powershell
./Install-Workstation.ps1 -WeatherCity 'New York City' -WeatherLatitude 40.71 -WeatherLongitude -74.01
```

When you sign in, a small AgentDeck window opens. It shows whether the knob is connected, the provider usage, and your sessions. You can close that window. The knob keeps working until you sign out. Open **AgentDeck Workstation** from the Start menu to bring the window back. There is no terminal to leave open.

A teal USB mark at the top means the knob is receiving data. **EXT** means it is on USB power. The short card is `Quick start.md`. Wi-Fi and Bluetooth were paired to the PC that prepared this knob, so pair them again on your PC if you want to run it from a charger. Those steps are in `Start here.md`.

## How to use it

Turn the wheel to move. On Agent sessions it scrolls through chats and continues onto the next page. Swipe sideways to change pages from any screen.

The pages run in this order: Home, Model usage, Agent sessions, PC resources, Weather, Dev ports, Focus timer, Music, Settings. A turn of the knob and a tap on the screen buzz. Music shows the song from a phone paired to the knob. Plug headphones or a speaker into the jack. Prev, Play, and Next are on that page. The wheel still moves between pages.

- Home greets you in a different language each day, then shows the forecast and one word. Filipino and English alternate by day. Tap the pixel cat.
- Model usage shows how much of each limit Orca reports for the providers you are signed into. It is not a separate row for every model name. When a provider sends a named bucket, such as Cursor Models, that name is the row. Tap a row to arm an alarm for the next time that window resets. Tap the same row to cancel. When it resets, the bell at the top lights on every page. Tap the row again to clear it. This knob has no speaker, so the alarm is the bell.
- Agent sessions shows one Orca chat: the name, and the latest reply or a short written choice list. Press and hold the card to open that chat in Orca. Choice buttons inside an Orca chat are not on the knob, so answer those in the chat.
- Settings has the brightness slider.

A bell with a number means a session needs you. A bell with no number means a usage alarm you set has gone off. A play mark means a session is working.

Signing out of Windows stops the knob connection until the next sign-in. The same small window is available from the Start menu while you are signed in.
