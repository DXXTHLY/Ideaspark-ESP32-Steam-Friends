# AUDISTAT — by DXXTHLY

A little desk screen for the ESP32 board with the built-in 1.9" screen. On its settings page, you pick what it shows:

**Steam Friends**
- Who's online and what they're playing, with their profile pictures
- Sorted: **in-game → online → away**, plus a "Recently online" page
- Pop-ups when friends come online or start a game, and how long they've been playing
- A Spotlight view with one big friend at a time

**Spotify**
- What you're listening to, with **album art**, progress bar and which speaker it's on
- The screen **takes its colours from the album art**
- When nothing is playing: a big **clock** with today's listening stats
- After a while: a **screensaver**. Pick from Stars, Bouncing clock, Matrix rain, Floating album art, or **your own GIF**

**Both modes**
- Set up from your phone by scanning a QR code. **No coding, and no passwords or keys in the code.**
- 6 colour themes, or upload your own background picture
- Night dimming, 12h/24h clock, flip the screen upside down

> 🔒 **Private by design.** AUDISTAT logs nothing, and has no accounts, tracking, analytics or servers. Your Wi-Fi password, Steam key and Spotify login are saved only on the display itself, and it only ever talks to Steam or Spotify directly. **Reset everything** on the settings page wipes it all.

---

## What you need

- The ideaspark ESP32 board with the built-in 1.9" screen
- A USB cable
- Arduino IDE
- No wires. It only uses the **BOOT** button that's already on the board.

---

## Step 1: Install two libraries (one time)

In Arduino IDE: **Tools → Manage Libraries…** Search for and install:

1. **ArduinoJson** (by Benoit Blanchon)
2. **TJpg_Decoder** (by Bodmer)
(The GIF player, AnimatedGIF by Larry Bank, is already included in the AUDISTAT folder, so there's nothing else to install.)

You do **not** need TFT_eSPI, and there's no `User_Setup.h` to edit.

---

## Step 2: Pick the right settings

In the **Tools** menu:

| Setting | Choose |
|---|---|
| Board | **ESP32 Dev Module** |
| Partition Scheme | **Huge APP (3MB No OTA/1MB SPIFFS)** ← important |
| Upload Speed | **115200** |
| Port | the COM port your board shows up on |

> **These two matter.** With the default partition you'll get *"Sketch too big"*. A faster upload speed can fail with *"Unable to verify flash chip connection"*.

---

## Step 3: Upload

1. Unzip and open the `AUDISTAT` folder. Keep all the files together.
2. Open `AUDISTAT.ino`.
3. Press **Upload** (the → arrow).

The screen shows **"Set up AUDISTAT"** with a QR code.

---

## Step 4: Set it up from your phone

1. **Scan the QR code** with your phone camera, or join the Wi-Fi network **AUDISTAT-Setup**.
   Hard to scan? **Tap BOOT** and the code fills the whole screen.
2. A setup page pops up. If it doesn't, open **192.168.4.1** in your browser.
3. Choose **Steam Friends** or **Spotify**, and fill in your **Wi-Fi** (2.4 GHz only).
4. Fill in the part for the mode you chose (see below) and press **Save**.

> **192.168.4.1 only works during setup.** After that the hotspot turns off and the page lives at **http://audistat.local**, or at the number shown on the screen. Some Android phones don't support `.local`, so use the number on those.

### Steam Friends mode
- **Your Steam profile:** paste your profile link, custom name, or 17-digit ID.
- **Steam Web API key:** free at **https://steamcommunity.com/dev/apikey** (for "Domain" type anything, like `localhost`).
- Your **Friends List** must be **Public**: Steam → Edit Profile → Privacy Settings.

### Spotify mode (about 3 minutes, once)
Spotify only allows this with **Spotify Premium**. Each person makes their own free Spotify "app", which is just a key that lets *your* AUDISTAT see what *you're* playing.

1. Go to **https://developer.spotify.com/dashboard**, log in and press **Create app**.
2. Name and description: anything (like *AUDISTAT*).
3. Under **Redirect URIs** add exactly: `http://127.0.0.1:8888/callback` and press **Add**.
4. Tick **Web API**, agree to the terms, and press **Save**.
5. Copy the app's **Client ID** into the AUDISTAT setup page and press **Save**.
6. Once AUDISTAT is on your Wi-Fi, open **http://audistat.local** and press **Log in with Spotify** → **Agree**.
7. You'll land on a page that **doesn't load**. That's normal! Copy the **whole address** from the address bar, paste it into the box on the settings page and press **Connect**.

That's it. No client secret and no outside websites. The login stays on the display and lasts until you log out.

---

## The BOOT button

| Do this | Steam Friends | Spotify |
|---|---|---|
| **Tap** | Next page / next friend | Show the last song for a moment |
| **Hold ~1 second** | Switch list ↔ Spotlight | Preview the screensaver (tap to end) |
| **Hold 5 seconds** | Back to setup | Back to setup |

---

## Your own background or GIF

On **http://audistat.local**:
- **Background picture:** pick any photo (JPG, PNG, iPhone photos). Your browser shrinks it to fit before sending. Then choose **My picture** under Colours.
- **Screensaver GIF** (Spotify mode): any GIF, from GIPHY or anywhere. Big or long ones are **shrunk to fit the screen right in your browser** before they're sent. If you drop a GIF into the background picture box by mistake, it gets moved to the GIF box automatically.

Personal details on the settings page (Wi-Fi name, Steam profile, Spotify Client ID) are **blurred**, so it's safe to show on stream. Tap the 👁 next to a box to see it. Saved passwords and keys are never sent back to the page at all, so nobody else on your Wi-Fi can read them.

---

## If something goes wrong

The settings page has a **status box** at the top that says what's wrong, and a **Help** section at the bottom.

| Problem | Fix |
|---|---|
| **"Sketch too big" / "text section exceeds available space"** | Tools → Partition Scheme → **Huge APP (3MB No OTA/1MB SPIFFS)** |
| **"Unable to verify flash chip connection"** | Tools → Upload Speed → **115200**. Close the Serial Monitor; try another cable or port. |
| **192.168.4.1 won't load** | Only during setup, while joined to **AUDISTAT-Setup**. Afterwards use audistat.local. |
| **Spotify: "INVALID_CLIENT: Invalid redirect URI"** | In your Spotify app's settings, the Redirect URI must be exactly `http://127.0.0.1:8888/callback`. |
| **Spotify: "Spotify said no"** | Needs **Spotify Premium**, and you must log in with the same account that made the app. |
| **Spotify: playing, but the display says nothing is** | Turn off **Private session** in Spotify. |
| **"Can't reach Steam / Spotify"** | Read the **Check** line on the screen or settings page: weak *signal* → move it closer to the router; *server FAIL* but *web ok* → your network blocks it. |
| **Upside down** | Settings page → **Turn screen upside down**. |
| **Error while compiling** | Copy the orange error text and send it to me. |

---

## Credits

Made by **DXXTHLY**: [GitHub](https://github.com/DXXTHLY) · [Discord](https://discord.com/invite/dg43fxqKPq)

Text uses the [Inter](https://rsms.me/inter/) typeface by Rasmus Andersson (SIL Open Font License 1.1).
GIFs are played with [AnimatedGIF](https://github.com/bitbank2/AnimatedGIF) by Larry Bank (Apache License 2.0, included in `src/AnimatedGIF`), and pictures are decoded with TJpg_Decoder by Bodmer.
