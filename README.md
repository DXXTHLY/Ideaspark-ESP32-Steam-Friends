# AUDISTAT by DXXTHLY

### Steam friends, Spotify and a touch-screen stream deck for the ESP32

This started as a Steam friends list for the [ideaspark ESP32 with the built-in 1.9" screen](https://www.amazon.com/dp/B0D6QXC813). It's grown into **AUDISTAT**, a little desk display that does three things. You pick which one on its settings page:

- **Steam Friends**: who's online, what they're playing, and for how long
- **Spotify**: what you're listening to, with the album art
- **Buttons** *(2.8" touch screen only)*: a stream deck that presses keys on your PC over Bluetooth. Media keys, shortcuts, Discord and OBS hotkeys, websites, games and more

![AUDISTAT showing Steam friends and Spotify](images/hero.png)

**Actual Photos:**

<p align="center">
  <img src="images/Screenshot%202026-11-29%20173824.png" width="32%" alt="AUDISTAT showing Steam friends in game">
  <img src="images/Screenshot%202026-11-29%20173921.png" width="32%" alt="AUDISTAT showing Steam friends online">
  <img src="images/Screenshot%202026-11-29%20173940.png" width="32%" alt="AUDISTAT showing recently online friends">
</p>

**Actual Photos (2.8" touch screen build):**

<p align="center">
  <img src="images/touch-clock.jpg" width="24%" alt="2.8 inch AUDISTAT showing the clock">
  <img src="images/touch-buttons-1.jpg" width="24%" alt="2.8 inch AUDISTAT buttons, music and Discord page">
  <img src="images/touch-buttons-2.jpg" width="24%" alt="2.8 inch AUDISTAT buttons, streaming page">
  <img src="images/touch-buttons-3.jpg" width="24%" alt="2.8 inch AUDISTAT buttons, websites page">
</p>

**Videos of both builds:**

<p align="center">
  <a href="https://www.youtube.com/shorts/lJ3IRd8s5HE">
    <img src="https://img.youtube.com/vi/lJ3IRd8s5HE/hqdefault.jpg" width="49%">
  </a>
  <a href="https://www.youtube.com/shorts/h-j7XZZpLfY">
    <img src="https://img.youtube.com/vi/h-j7XZZpLfY/hqdefault.jpg" width="49%">
  </a>
</p>


**Want one ready to go?**
- [Buy a finished display on Etsy](https://www.etsy.com/listing/4455215621) [CURRENTLY DOWN]
- [Buy a case / stand on Etsy](https://www.etsy.com/listing/4458257561) [CURRENTLY DOWN]

**Got a 3D printer?** The button-less case/shell for the 1.9" board is free to print yourself: [Steam Friends Display Stand V4 on Cults3D](https://cults3d.com/en/3d-model/gadget/steam-friends-display-stand-v4-3d-printed-esp32-1-9-tft-display-holder-for-id)

---

## Which one should I build?

| | **1.9" ideaspark board** | **2.8" touch screen build** |
|---|---|---|
| What it is | One board with the screen built in | An ESP32 dev board wired to a 2.8" touch screen |
| Wiring | None | 16 jumper wires (20 with the SD card) |
| Steam Friends | ✅ | ✅ (6 friends a page) |
| Spotify | ✅ | ✅ |
| Buttons / stream deck | – | ✅ |
| Updates | USB, like before | **Wi-Fi, SD card or USB. No BOOT button, no opening the case** |
| SD card for big GIFs and button pictures | – | ✅ (optional) |

Both run the exact same AUDISTAT. It works out which screen it's on by itself.

## Server Edition (Minecraft player stats)

There's also a side version, **AUDISTAT Server Edition**, that follows players on a Minecraft server: their head, name and stats as a slideshow, a leaderboard, and a pop-up when someone gets kills. It still does everything the normal AUDISTAT does, on both boards.

<img src="images/server-screens-28.png" width="720" alt="AUDISTAT Server Edition on the 2.8 inch screen">

- [Install the Server Edition](https://dxxthly.github.io/Ideaspark-ESP32-Steam-Friends/server.html)
- [Server Edition guide](SERVER-EDITION.md) (setting it up, API keys and how often it updates)

---

## Everything it does

**Steam Friends mode**
- Shows your friends with their **real profile pictures**
- Sorted **in-game → online → away**, with coloured status dots and a count of each at the top
- Shows **what game** each friend is in, scrolling it if the name is long
- **Pop-ups** when a friend comes online, starts a game, switches games, stops playing or goes offline (each one can be turned on or off)
- **How long** someone's been playing ("for 1h 12m")
- **Spotlight** view: one friend at a time, with a big picture and a ring in their status colour
- **Recently online** page with how long ago each offline friend was last on
- Pages turn by themselves, with a smooth slide, or you tap the button

**Spotify mode**
- **Album art**, song, artist, album and which speaker or device it's playing on
- A **progress bar** that moves smoothly, with time played and time left
- The screen **takes its colours from the album cover**
- Podcasts work too
- When nothing's playing: a **big clock**, the date, your last song and **today's listening stats**
- **Screensavers** after a while: Matrix rain, Bouncing clock, Stars, Floating album art, **your own GIF**, or nothing (screen off)
- Logs in with Spotify's own secure method. No client secret and no third-party token sites.

**Buttons mode** *(2.8" touch screen)*
- Tap the screen and your buttons show up. Leave it alone and it goes back to a clock or screensaver
- Works as a **Bluetooth keyboard** called **AUDISTAT Deck**. Nothing to install on your PC
- **Media keys**, **shortcuts**, **F13–F24** for Discord / OBS / games, **typed text**, and **open any website, app or Steam game**
- **Up to 10 pages** of 12 buttons, swipe between them
- Set it all up from your phone or PC: label, colour, **69 icons** or **your own picture**, and **6 styles** (Rounded, Square, Circle, Outline, Glass, Neon)
- **Ready-made layouts** (Music + Discord, Streaming, Windows, Mac, Gaming, Websites), **save your own**, and **share** layout files with friends

**Everything**
- **Set up from your phone** by scanning a QR code. Nothing to type into the code.
- **Settings page** at `http://audistat.local` for everything below, with no re-uploading
- 6 colour themes (Steam blue, Midnight, Synthwave, Ocean, Ember, Mono), or **upload any photo** as the background
- Brightness, **night dimming** on a schedule, **12 or 24-hour clock**, **flip the screen** upside down, time zone
- A **status box** that tells you what's wrong in plain words, plus a Help section
- **Streamer-safe** settings page: personal details are blurred until you tap the 👁
- **Install from your browser**, or build it in Arduino IDE

---

## Install it

### The easy way: straight from your browser

1. Plug the board into your computer with a USB cable.
2. Open **[dxxthly.github.io/Ideaspark-ESP32-Steam-Friends](https://dxxthly.github.io/Ideaspark-ESP32-Steam-Friends/)** in **Chrome or Edge**.
3. Press the button for **your** board (**1.9" ideaspark** or **2.8" touch screen**) and pick it from the list.

That's it. No Arduino IDE, no libraries, no code to edit. Then go to [Set it up from your phone](#set-it-up-from-your-phone).

> Stuck on **"Connecting..."**? Hold the **BOOT** button on the ESP32 while you press Install, and let go once it starts. Some dev boards need this the first time. The 2.8" build never needs it again after that (see [Updating](#updating)).

### The Arduino IDE way

If you'd rather build it yourself or change the code:

1. In **Tools → Board → Boards Manager**, install **esp32 by Espressif** version **3.3.x** (3.3.13 works). Version 4.0.0 doesn't start properly yet.
2. Install three libraries from **Tools → Manage Libraries**: **ArduinoJson** (Benoit Blanchon), **TJpg_Decoder** (Bodmer) and **NimBLE-Arduino** (h2zero). The GIF player is already included in the folder.
3. Set up the **Tools** menu like this:

   | Setting | 1.9" ideaspark board | 2.8" touch screen build |
   |---|---|---|
   | Board | **ESP32 Dev Module** | **ESP32 Dev Module** |
   | Partition Scheme | **Huge APP (3MB No OTA/1MB SPIFFS)** | **Minimal SPIFFS (1.9MB APP with OTA/190KB SPIFFS)** |
   | Upload Speed | **115200** | **115200** |

   The 2.8" setting is what gives it room to update itself over Wi-Fi later, so don't skip it.

4. Open `AUDISTAT/AUDISTAT.ino` and press **Upload**. If it sits on "Connecting...", hold **BOOT** and let go when it says "Connected".

You don't need TFT_eSPI anymore, and there's no `User_Setup.h` to edit. The screen drivers are built in.

---

## The 2.8" touch screen build

### What you need

- **ESP32 dev board** (ESP-WROOM-32, micro USB): [the one I used](https://www.amazon.com/dp/B0DRBKM49W)
- **2.8" SPI touch screen**, 240×320 (sold as TPM408-2.8, MSP2807 and similar; ILI9341 or ST7789 + XPT2046): [the one I used](https://www.amazon.com/dp/B0C7427Q9S)
- **Jumper wires**: female-to-female for the straight connections, male-to-female for the breadboard
- **A small breadboard**, only to split 3 wires that go to more than one pin. A tiny solderable one is tidier inside a case: [like this](https://www.amazon.com/dp/B081MSKJJX)
- **Micro SD card** *(optional)*, FAT32, up to 32 GB, for lots of button pictures and big GIFs
- **Micro USB to USB-C adapter** *(optional)* if you'd rather use USB-C cables
- **A case** *(optional)*: I used the [2.8" TFT ILI9341 SPI Case by AlexSk on Thingiverse](https://www.thingiverse.com/thing:3461768). Anything works, even cardboard.

### Wiring

![2.8" touch screen wiring](images/wiring-28.png)

<img src="images/touch-wiring.jpg" width="320" alt="My 2.8 inch build wired up, before it went in the case">

*Mine, wired up and working before it went in the case.*

| Screen pin | ESP32 pin |
|---|---|
| VCC | **5V** (VIN) |
| GND | GND |
| CS | G15 |
| RESET | G4 |
| DC | G2 |
| LED | G32 |
| T_CS | G21 |
| SD_CS *(optional)* | G5 |
| **SCK**, **T_CLK**, SD_SCK | G18, through breadboard row 1 |
| **SDI (MOSI)**, **T_DIN**, SD_MOSI | G23, through breadboard row 3 |
| **SDO (MISO)**, **T_DO**, SD_MISO | G19, through breadboard row 5 |
| T_IRQ | not used |

A few things I learned the hard way:
- Keep the USB **unplugged** while wiring.
- VCC on **5V**. On 3V3 some of these screens glitch.
- Screen too dim? Move the **LED** wire from G32 to **3V3**. You lose the brightness slider, but it's always at full brightness.
- Inside a case, make sure no bare wire ends or pins touch each other.
- No resistors or anything else needed.

### First start

1. It asks you to **press 3 dots**, one at a time. Hold each one: a bar fills in the middle of the screen and it turns green when it's got it.
2. Then you get the setup QR code, same as the 1.9" board.

To redo the touch setup later, keep a finger on the screen while it starts, or press **Redo the touch setup** on the settings page.

---

## Set it up from your phone

There's nothing to type into the code. No Wi-Fi passwords, no API keys, no image arrays.

<img src="images/setup-qr.png" width="480" alt="Setup screen with QR code">

1. The screen shows **Set up AUDISTAT** with a QR code. Scan it with your phone, or join the Wi-Fi network **AUDISTAT-Setup**. If the code is hard to scan, tap **BOOT** (or the touch screen) and it fills the screen.
2. The setup page opens on its own (or go to **192.168.4.1**).
3. Pick **Steam Friends**, **Spotify** or **Buttons**, enter your Wi-Fi (2.4 GHz only), and press **Save**.

After that, everything lives at **http://audistat.local** on any phone or computer on your Wi-Fi. That covers colours, backgrounds, pop-ups, the GIF screensaver, Spotify login, your buttons and updates.

> **audistat.local not loading?** Some phones, PCs and networks don't do `.local` addresses. Use the **number address** instead (like `http://192.168.1.42`). It's in the pop-up the display shows for a few seconds when it starts, and at the bottom of the settings page. Bookmark it. After saving or updating, give it **about 30 seconds** to restart.

<img src="images/settings-page.png" width="320" alt="Settings page">

Your Wi-Fi name, Steam profile and Spotify details are blurred on that page, so it's safe to show on stream. Tap the 👁 to see them. Saved passwords and keys never get sent back to the page at all.

On the 2.8" board it's **one mode at a time**: Steam, Spotify **or** Buttons. The ESP32 doesn't have the memory to run Bluetooth at the same time as Steam or Spotify. In Steam and Spotify mode, tapping the screen does what the BOOT button does.

### Steam Friends mode

You need two things:

- **Your Steam profile.** Just paste your profile link. A custom URL name or your 17-digit ID works too.
- **A Steam Web API key.** It's free at [steamcommunity.com/dev/apikey](https://steamcommunity.com/dev/apikey). For "Domain", type anything, like `localhost`.

Your **Friends List** needs to be public: Steam → Edit Profile → Privacy Settings.

### Spotify mode

This takes about 3 minutes, once. Spotify only allows it with **Premium**, and each person makes their own (free) Spotify app:

1. Go to [developer.spotify.com/dashboard](https://developer.spotify.com/dashboard) and press **Create app**. The name can be anything.
2. Under **Redirect URIs** add exactly `http://127.0.0.1:8888/callback`. Tick **Web API**, then **Save**.
3. Copy the **Client ID** into the AUDISTAT settings page and press **Save** first.
4. Press **Log in with Spotify** and agree. You'll land on a page that doesn't load. That's normal! Copy the whole address from the address bar, paste it into the box on the settings page, and press **Connect**.

No client secret and no third-party token websites. The login stays on the display.

### Buttons mode (2.8" touch screen)

1. Pick **Buttons** on the settings page and press **Save**.
2. On your PC: **Settings → Bluetooth → Add device → Bluetooth**, and pick **AUDISTAT Deck**. There's nothing to press on the screen. The top of the button screen says **Connected** when it's paired.
3. Press **Edit your buttons** on the settings page (or go to `audistat.local/deck`).

<img src="images/button-editor.png" width="380" alt="Button editor">

For each button you pick a label, a colour, an icon or your own picture, and what it does:

| Action | What it's for |
|---|---|
| **Media key** | Play/pause, next, previous, volume up/down, mute |
| **Shortcut** | Anything like `CTRL+SHIFT+M` or `WIN+D`. Click the box and press the keys to record it |
| **Hotkey (F13–F24)** | Keys no keyboard has, so they never clash. Bind them in Discord (**User Settings → Keybinds**), OBS (**Settings → Hotkeys**), games, soundboard apps... Ones you've already used are hidden from the list |
| **Open a website, app or game** | `https://youtube.com`, `spotify:`, `steam://rungameid/730`... Websites open in **your default browser**, whatever it is (Opera, Chrome, Firefox...). On Windows it uses the Run box, on a Mac Spotlight (set **Your computer** under Style) |
| **Type some text** | Types it out, with Enter after if you want |
| **Go to page** | Next, previous, or a page number |

Handy ones:
- **Clip the last 30 seconds / minute**: give a button your recorder's clip hotkey (NVIDIA: `ALT+F10`, Xbox Game Bar: `WIN+ALT+G`, or the replay buffer hotkey in OBS / Medal). The length is set in that app.
- **Soundboard**: any soundboard app that lets you bind sounds to hotkeys works with F13–F24.
- **Discord mute / deafen**: bind F13 and F14 in Discord's Keybinds.

The editor also has **ready-made layouts**, **My layouts** (save what's on the display and switch back later, kept in your browser), and **Download / Load a layout file** to share setups with people. Page 2 of the default layout comes with a couple of my links (the 143X Discord and Mantle). Change or delete them like any other button.

Button pictures are shown at the button's size (74×68), so a bigger picture won't look any sharper. Without an SD card there's room for about 15 of them; with one, as many as you like.

---

## Updating

### 2.8" touch screen build: no cable, no BOOT button

After the first install, the touch build updates itself. You never have to open the case again. Get the update file one of two ways:

- **Download it** from the [installer page](https://dxxthly.github.io/Ideaspark-ESP32-Steam-Friends/) (**update file** link under "Updating?"), or
- **Make it in Arduino IDE**: set **Board** and **Partition Scheme** in Tools first (same as when installing), then **Sketch → Export Compiled Binary**. It saves `AUDISTAT.ino.bin` in `build/esp32.esp32.esp32/` inside the sketch folder (**Sketch → Show Sketch Folder**).

Then install it any of these ways:

| How | Steps |
|---|---|
| **Wi-Fi** | Settings page → **Update AUDISTAT** → pick the file → **Install update**. The screen shows a progress bar and restarts. If it says it failed, press Install again. |
| **SD card** | Copy `AUDISTAT.ino.bin` onto the card, put it in, restart. It installs itself and renames the file so it doesn't install twice. |
| **USB** | Open the [USB update page](https://dxxthly.github.io/Ideaspark-ESP32-Steam-Friends/update.html) in Chrome or Edge, press **Connect and update** and pick the display. Close Arduino's Serial Monitor first. Takes about 3 minutes. |

Your settings, logins and buttons stay. Don't use Arduino's **Upload** button on the touch build after the first install: it needs BOOT again and wipes the storage the updates use.

### 1.9" ideaspark board

Press its **Install** button on the installer page again. When it asks whether to erase the board, say **no** to keep your settings and logins. Or upload it from Arduino IDE with **Huge APP** like before.

---

## What it looks like

### Steam Friends

| | |
|---|---|
| ![Friends list](images/steam-friends.png) | ![Pop-up](images/steam-popup.png) |
| Friends sorted by **in-game → online → away**, with their profile pictures | **Pop-ups** when someone comes online or starts a game |
| ![Spotlight](images/steam-spotlight.png) | ![Themes](images/steam-themes.png) |
| **Spotlight**: one friend at a time, with how long they've been playing | 6 colour themes, or your own picture (this is Synthwave) |

### Spotify

| | |
|---|---|
| ![Now playing](images/spotify-now-playing.png) | ![Clock](images/spotify-clock.png) |
| Album art, progress and which speaker it's on. The colours come from the album. | When the music stops: a big clock, your last song and today's listening |

**Screensavers** come on after a while with nothing playing: Matrix rain, Bouncing clock, Stars, Floating album art, **your own GIF**, or nothing at all. Grab any GIF off GIPHY and upload it on the settings page. Big ones get shrunk to fit right in your browser. On the 2.8" screen GIFs fill the whole screen, and with an SD card they can be up to about 4 MB.

![Screensavers](images/screensavers.png)

### Buttons (2.8" touch screen)

![Buttons](images/touch-buttons.png)

*(All screenshots are just mock-ups. Friends list will actually show your friends pictures unless they do not have one or their account itself is private)*

---

## The BOOT button (and the touch screen)

The 1.9" board only has the one button, so it does a few jobs. On the 2.8" build in Steam or Spotify mode, **tapping or holding the screen** does the same thing.

| | Steam Friends | Spotify |
|---|---|---|
| **Tap** | Next page / next friend | Show the last song |
| **Hold 1 second** | List ↔ Spotlight | Preview the screensaver |
| **Hold BOOT 5 seconds** | Back to setup | Back to setup |

In Buttons mode, a tap brings up your buttons (the first tap only wakes it, it never presses a button), and BOOT puts them away.

*I understand the case does not have two buttons/slots for the buttons on the screen as the original version did not need them. These buttons also don't NEED to be used as it sits on the desk. If you have a 3D print for this, I wouldn't mind checking it out. Link me!*

---

## What's new

### AUDISTAT v1.5
- **AUDISTAT Server Edition**: a side version that follows players on a Minecraft server, with their heads, stats, a leaderboard and pop-ups. See the [Server Edition guide](SERVER-EDITION.md)
- The USB update page works out which version is on your display (normal or Server Edition) and grabs the right update file
- The button editor page is stored smaller on the board, which leaves more room for future updates

### AUDISTAT v1.4
- **2.8" touch screen support**: any ESP32 dev board + a 2.8" SPI touch screen (ILI9341 or ST7789), found automatically
- **Buttons mode**: a Bluetooth stream deck with up to 10 pages, 69 icons, your own pictures, 6 styles, ready-made layouts, saved layouts and shareable layout files
- **Open websites, apps and Steam games** from a button, in whatever browser you use
- **Updates over Wi-Fi, SD card or USB** on the touch build, with no BOOT button
- **SD card support** for big GIFs and lots of button pictures
- **Full-screen GIFs** on the 2.8" screen, and a "Nothing (screen off)" screensaver
- Steam fills the 2.8" screen (6 friends a page) and loads the next page's pictures before it slides in
- The settings page shows the display's number address, and comes back by itself after a restart

### AUDISTAT v3 (compared to the old Ideaspark-ESP32-Steam-Friends v2.0)

- **Setup from your phone** with a QR code, instead of typing your Wi-Fi and keys into the code or the generator tool
- **Spotify mode**, with album art, colours from the album, a clock when nothing plays, listening stats and screensavers
- **Real profile pictures** for friends, sorted by in-game, online and away
- **Pop-ups** when friends come online, start a game, switch games or stop
- **How long** each friend has been playing, a **Spotlight** view and a **Recently online** page
- **Backgrounds without the 0x0000 arrays**: 6 built-in themes, or upload any photo from your phone and it gets fitted for you
- **GIF screensavers** from any GIF
- Night dimming, 12/24-hour clock, flip the screen, and a time zone picker
- A **status box** on the settings page that tells you what's wrong (bad key, private friends list, weak Wi-Fi...), plus a Help section
- Anti-aliased text, smooth page slides, and no more flicker
- **Install from your browser**, no Arduino IDE needed
- **No TFT_eSPI setup**: the screen driver is built in

### Privacy

AUDISTAT logs nothing. It has no accounts, no tracking and no servers of mine. Your Wi-Fi password, Steam key and Spotify login are saved only on the display, and it only talks to Steam or Spotify directly (the Server Edition also talks to the server stats service you pick). **Reset everything** on the settings page wipes it all.

The QR codes only hold the setup hotspot name or the display's address on your home network, so they're fine to show in videos. Just don't press the 👁 buttons on the settings page while recording.

---

## Troubleshooting

The settings page tells you most of this itself, but here are the common ones:

| Problem | Fix |
|---|---|
| "Sketch too big" | Tools → Partition Scheme → **Huge APP** (1.9") or **Minimal SPIFFS (1.9MB APP with OTA)** (2.8") |
| Stuck on "Connecting..." / "Wrong boot mode" | Hold **BOOT** while it says Connecting, let go when it says Connected |
| "Unable to verify flash chip connection" / "serial noise" | Tools → Upload Speed → **115200**, close the Serial Monitor, try again. On the 2.8" build, unplug the screen's VCC wire during the upload |
| Compiles but never starts (2.8") | Use the **esp32 3.3.x** board package, not 4.0.0 |
| Board doesn't show up in the browser installer | Try another cable (some only charge). On Windows, install the CH340 or CP210x USB driver |
| `audistat.local` won't open | Wait 30 seconds after a restart. Use the number address from the start-up pop-up or the bottom of the settings page. Same Wi-Fi as the display, and no VPN |
| 192.168.4.1 won't open | It only works during setup, while you're joined to **AUDISTAT-Setup** |
| "Can't reach Steam / Spotify" | Check the **Check** line on the screen. A weak *signal* means move it closer to the router. On the 2.8" build, make sure **Buttons** isn't the mode picked |
| Spotify stuck on "Finishing the login" | Press **Save** after pasting the Client ID, *then* log in |
| Spotify: "Invalid redirect URI" | The Redirect URI in your Spotify app has to be exactly `http://127.0.0.1:8888/callback` |
| Spotify: "Spotify said no" | Needs Premium, and you have to log in with the same account you made the app with |
| 2.8" screen white, glitchy or mirrored | Check CS, DC, RESET, SDI and SCK. VCC on 5V. Mirrored or odd colours: settings page → **Screen** |
| 2.8" screen too dim | Turn off **Dim at night** or raise Brightness. Still dim: LED wire to 3V3 |
| Touch is off | Settings → **Redo the touch setup**, and press the dots with a fingernail |
| Buttons do nothing on the PC | The top of the button screen says if it's connected. Re-pair **AUDISTAT Deck** in your PC's Bluetooth settings (remove it there and press **Forget paired computers** first) |
| Update failed | Press Install again. Or use the USB update page |

Still stuck? Come ask in the [Discord](https://discord.com/invite/dg43fxqKPq).

---

## Hardware

- **1.9" board:** [ideaspark ESP32 with the 1.9" 170×320 LCD (Amazon)](https://www.amazon.com/dp/B0D6QXC813). ESP32-WROOM, 16 MB flash, CH340 USB, ST7789 screen. No wiring, it only uses the BOOT button that's already on the board.
- **1.9" case:** [free to print on Cults3D](https://cults3d.com/en/3d-model/gadget/steam-friends-display-stand-v4-3d-printed-esp32-1-9-tft-display-holder-for-id), or [buy one on Etsy](https://www.etsy.com/listing/4458257561)
- **2.8" build:** see [What you need](#what-you-need)

---

## Older versions

The old v2.0 (TFT_eSPI, background images converted to C arrays, and the PC generator tool) is still on the releases page if you want it:

- [v2.0 Generator tool](https://github.com/DXXTHLY/Ideaspark-ESP32-Steam-Friends/releases/tag/ideaspark-esp32-wroom-no-setup)
- [v2.0 Full program / source](https://github.com/DXXTHLY/Ideaspark-ESP32-Steam-Friends/releases/tag/ideaspark-esp32-wroom-steam-friends-tracker)

You don't need either of them for AUDISTAT.

---

## Credits

Made by **DXXTHLY** · [GitHub](https://github.com/DXXTHLY) · [Discord](https://discord.com/invite/dg43fxqKPq) · [143X](https://dsc.gg/143x) · [Mantle](https://mantlesoftware.net)

Thanks to the people behind these:
- [ArduinoJson](https://arduinojson.org/) by Benoit Blanchon
- [TJpg_Decoder](https://github.com/Bodmer/TJpg_Decoder) by Bodmer
- [NimBLE-Arduino](https://github.com/h2zero/NimBLE-Arduino) by h2zero (the Bluetooth keyboard)
- [AnimatedGIF](https://github.com/bitbank2/AnimatedGIF) by Larry Bank (Apache 2.0, included in `AUDISTAT/src/AnimatedGIF`)
- [Inter](https://rsms.me/inter/) typeface by Rasmus Andersson (SIL Open Font License)
- [ESP Web Tools](https://esphome.github.io/esp-web-tools/) for the browser installer
- [AlexSk](https://www.thingiverse.com/AlexSk/designs) for the [2.8" TFT ILI9341 SPI Case](https://www.thingiverse.com/thing:3461768) my touch screen build lives in

Licensed under the MIT License. See [LICENSE](LICENSE).
