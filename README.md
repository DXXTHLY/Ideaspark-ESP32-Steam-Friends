# Ideaspark-ESP32-Steam-Friends

### Now called **AUDISTAT**: Steam friends *and* Spotify on the ideaspark ESP32 1.9" board

This started as a Steam friends list for the [ideaspark ESP32 with the built-in 1.9" screen](https://www.amazon.com/dp/B0D6QXC813). It's grown into **AUDISTAT**, a little desk display that does two things. You pick which one on its settings page:

- **Steam Friends**: who's online, what they're playing, and for how long
- **Spotify**: what you're listening to, with the album art

![AUDISTAT showing Steam friends and Spotify](images/hero.png)

**Actual Photos:**

<img width="630" height="427" alt="image" src="https://github.com/user-attachments/assets/ada97511-4215-456e-b143-d10a689eecee" />
<img width="658" height="466" alt="image" src="https://github.com/user-attachments/assets/e13eda58-38f2-4f91-8820-62f4b58841a5" />
<img width="628" height="430" alt="image" src="https://github.com/user-attachments/assets/12b426b8-d9ea-4c67-95b7-3b232b56f08d" />


**Want one ready to go?**
- [Buy a finished display on Etsy](https://www.etsy.com/listing/4455215621) [CURRENTLY DOWN]
- [Buy a case / stand on Etsy](https://www.etsy.com/listing/4458257561) [CURRENTLY DOWN]

**Got a 3D printer?** The button-less case/shell is free to print yourself: [Steam Friends Display Stand V4 on Cults3D](https://cults3d.com/en/3d-model/gadget/steam-friends-display-stand-v4-3d-printed-esp32-1-9-tft-display-holder-for-id)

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
- **Screensavers** after a while: Matrix rain, Bouncing clock, Stars, Floating album art, or **your own GIF**
- Logs in with Spotify's own secure method. No client secret and no third-party token sites.

**Both modes**
- **Set up from your phone** by scanning a QR code. Nothing to type into the code.
- **Settings page** at `http://audistat.local` for everything below, with no re-uploading
- 6 colour themes (Steam blue, Midnight, Synthwave, Ocean, Ember, Mono), or **upload any photo** as the background
- Brightness, **night dimming** on a schedule, **12 or 24-hour clock**, **flip the screen** upside down, time zone
- A **status box** that tells you what's wrong in plain words, plus a Help section
- **Streamer-safe** settings page: personal details are blurred until you tap the 👁
- **Install from your browser**, or build it in Arduino IDE
- Everything runs on the board alone: **no wiring**, just the BOOT button that's already on it

---

## Install it

### The easy way: straight from your browser

1. Plug the board into your computer with a USB cable.
2. Open **[dxxthly.github.io/Ideaspark-ESP32-Steam-Friends](https://dxxthly.github.io/Ideaspark-ESP32-Steam-Friends/)** in **Chrome or Edge**.
3. Press **Install AUDISTAT** and pick the board from the list.

That's it. No Arduino IDE, no libraries, no code to edit. Then go to [Set it up from your phone](#set-it-up-from-your-phone).

### The Arduino IDE way

If you'd rather build it yourself or change the code:

1. Install two libraries from **Tools → Manage Libraries**: **ArduinoJson** (Benoit Blanchon) and **TJpg_Decoder** (Bodmer). The GIF player is already included in the folder.
2. Set up the **Tools** menu like this:

   | Setting | Choose |
   |---|---|
   | Board | **ESP32 Dev Module** |
   | Partition Scheme | **Huge APP (3MB No OTA/1MB SPIFFS)** |
   | Upload Speed | **115200** |

3. Open `AUDISTAT/AUDISTAT.ino` and press **Upload**.

You don't need TFT_eSPI anymore, and there's no `User_Setup.h` to edit. The screen driver is built in.

---

## Set it up from your phone

There's nothing to type into the code. No Wi-Fi passwords, no API keys, no image arrays.

<img src="images/setup-qr.png" width="480" alt="Setup screen with QR code">

1. The screen shows **Set up AUDISTAT** with a QR code. Scan it with your phone, or join the Wi-Fi network **AUDISTAT-Setup**. If the code is hard to scan, tap **BOOT** and it fills the screen.
2. The setup page opens on its own (or go to **192.168.4.1**).
3. Pick **Steam Friends** or **Spotify**, enter your Wi-Fi (2.4 GHz only), and press **Save**.

After that, everything lives at **http://audistat.local** on any phone or computer on your Wi-Fi. That covers colours, backgrounds, pop-ups, the GIF screensaver, Spotify login and so on. Some Android phones don't do `.local` addresses, so use the number the screen shows when it starts.

<img src="images/settings-page.png" width="320" alt="Settings page">

Your Wi-Fi name, Steam profile and Spotify details are blurred on that page, so it's safe to show on stream. Tap the 👁 to see them. Saved passwords and keys never get sent back to the page at all.

### Steam Friends mode

You need two things:

- **Your Steam profile.** Just paste your profile link. A custom URL name or your 17-digit ID works too.
- **A Steam Web API key.** It's free at [steamcommunity.com/dev/apikey](https://steamcommunity.com/dev/apikey). For "Domain", type anything, like `localhost`.

Your **Friends List** needs to be public: Steam → Edit Profile → Privacy Settings.

### Spotify mode

This takes about 3 minutes, once. Spotify only allows it with **Premium**, and each person makes their own (free) Spotify app:

1. Go to [developer.spotify.com/dashboard](https://developer.spotify.com/dashboard) and press **Create app**. The name can be anything.
2. Under **Redirect URIs** add exactly `http://127.0.0.1:8888/callback`. Tick **Web API**, then **Save**.
3. Copy the **Client ID** into the AUDISTAT settings page.
4. Press **Log in with Spotify** and agree. You'll land on a page that doesn't load. That's normal! Copy the whole address from the address bar, paste it into the box on the settings page, and press **Connect**.

No client secret and no third-party token websites. The login stays on the display.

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

**Screensavers** come on after a while with nothing playing: Matrix rain, Bouncing clock, Stars, Floating album art, or **your own GIF**. Grab any GIF off GIPHY and upload it on the settings page. Big ones get shrunk to fit right in your browser.

![Screensavers](images/screensavers.png)

*(All screenshots are just mock-ups. Friends list will actually show your friends pictures unless they do not have one or their account itself is private)*

---

## The BOOT button

The board only has the one button, so it does a few jobs:

| | Steam Friends | Spotify |
|---|---|---|
| **Tap** | Next page / next friend | Show the last song |
| **Hold 1 second** | List ↔ Spotlight | Preview the screensaver |
| **Hold 5 seconds** | Back to setup | Back to setup |

*I understand the case does not have two buttons/slots for the buttons on the screen as the original version did not need them. These buttons also don't NEED to be used as it sits on the desk. If you have a 3D print for this, I wouldn't mind checking it out. Link me!*

---

## What's new (AUDISTAT v3)

The whole thing has been rebuilt. Compared to the old (Ideaspark-ESP32-Steam-Friends v2.0):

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

AUDISTAT logs nothing. It has no accounts, no tracking and no servers of mine. Your Wi-Fi password, Steam key and Spotify login are saved only on the display, and it only talks to Steam or Spotify directly. **Reset everything** on the settings page wipes it all.

---

## Troubleshooting

The settings page tells you most of this itself, but here are the common ones:

| Problem | Fix |
|---|---|
| "Sketch too big" | Tools → Partition Scheme → **Huge APP** |
| "Unable to verify flash chip connection" | Tools → Upload Speed → **115200**, and close the Serial Monitor |
| Board doesn't show up in the browser installer | Try another cable (some only charge). On Windows, install the CH340 USB driver. Holding **BOOT** while connecting helps too. |
| 192.168.4.1 won't open | It only works during setup, while you're joined to **AUDISTAT-Setup** |
| "Can't reach Steam / Spotify" | Check the **Check** line on the screen. A weak *signal* means move it closer to the router. |
| Spotify: "Invalid redirect URI" | The Redirect URI in your Spotify app has to be exactly `http://127.0.0.1:8888/callback` |
| Spotify: "Spotify said no" | Needs Premium, and you have to log in with the same account you made the app with |

Still stuck? Come ask in the [Discord](https://discord.com/invite/dg43fxqKPq).

---

## Hardware

- **Board:** [ideaspark ESP32 with the 1.9" 170×320 LCD (Amazon)](https://www.amazon.com/dp/B0D6QXC813). It's the board this project is built for: ESP32-WROOM, 16 MB flash, CH340 USB, ST7789 screen.
- **Case:** [free to print on Cults3D](https://cults3d.com/en/3d-model/gadget/steam-friends-display-stand-v4-3d-printed-esp32-1-9-tft-display-holder-for-id), or [buy one on Etsy](https://www.etsy.com/listing/4458257561)
- No wiring needed. It only uses the BOOT button that's already on the board.

---

## Older versions

The old v2.0 (TFT_eSPI, background images converted to C arrays, and the PC generator tool) is still on the releases page if you want it:

- [v2.0 Generator tool](https://github.com/DXXTHLY/Ideaspark-ESP32-Steam-Friends/releases/tag/ideaspark-esp32-wroom-no-setup)
- [v2.0 Full program / source](https://github.com/DXXTHLY/Ideaspark-ESP32-Steam-Friends/releases/tag/ideaspark-esp32-wroom-steam-friends-tracker)

You don't need either of them for AUDISTAT.

---

## Credits

Made by **DXXTHLY** · [GitHub](https://github.com/DXXTHLY) · [Discord](https://discord.com/invite/dg43fxqKPq)

Thanks to the people behind these:
- [ArduinoJson](https://arduinojson.org/) by Benoit Blanchon
- [TJpg_Decoder](https://github.com/Bodmer/TJpg_Decoder) by Bodmer
- [AnimatedGIF](https://github.com/bitbank2/AnimatedGIF) by Larry Bank (Apache 2.0, included in `AUDISTAT/src/AnimatedGIF`)
- [Inter](https://rsms.me/inter/) typeface by Rasmus Andersson (SIL Open Font License)
- [ESP Web Tools](https://esphome.github.io/esp-web-tools/) for the browser installer

Licensed under the MIT License. See [LICENSE](LICENSE).
