# AUDISTAT Server Edition

A side version of AUDISTAT that follows players on a game server. Each player gets their own page with their Minecraft head, name and stats, then there's a leaderboard, and a pop-up when someone gets kills. It works on the 1.9" ideaspark board and the 2.8" touch screen build, and Steam Friends, Spotify and Buttons are all still there.

![The Server Edition on the 2.8" screen](images/server-screens-28.png)

![The Server Edition on the 1.9" board](images/server-screens-19.png)

*(The heads are real, the stats in these pictures are made up.)*

---

## Setting it up

### 1. Install it

Open **https://dxxthly.github.io/Ideaspark-ESP32-Steam-Friends/server.html** in Chrome or Edge, pick your board and press **Install**. Then set up Wi-Fi like normal (scan the code on the screen).

Already have AUDISTAT on a 2.8" touch build? You don't need a cable: grab **AUDISTAT-server.ino.bin** from the release and use **Update AUDISTAT** on the settings page.

### 2. Pick "Server stats"

Open the settings page (the address is on the screen) and pick **Server stats**.

<img src="images/server-step1-mode.png" alt="Pick Server stats" width="420">

> Can't open `audistat.local`? Type the number address shown on the screen instead (like `http://192.168.1.57`). Right after a restart, give it about 30 seconds.

### 3. Get a free API key and paste it in

1. Make a free account at **[donutstats.org](https://donutstats.org)**.
2. Go to **[donutstats.org/account](https://donutstats.org/account)** and make an API key.
3. Copy it and paste it into **API key** on the settings page.
4. Pick your DonutStats plan. If you didn't buy one, it's **Free**.

<img src="images/server-step2-key.png" alt="Paste your key and pick your plan" width="420">

Your key is saved only on the display. Until you add one, the screen says **Add your API key**.

### 4. Pick who to follow

It comes with these players already in the list:

| Shows on screen | Minecraft username |
|---|---|
| DrDonut | DrDonutt |
| Wizox | W1zoX_ |
| Farex | Farex_x |
| Jettism | Jettism |
| DXXTHLY | contactx |
| Qndres | Qndres |
| ohnePixel | EricLamont |
| Steak | Steakwad |
| Dream | Dream |

Change them to anyone you like, up to 16. Put one player on each line. The **last word is their Minecraft username** and anything before it is the name shown on the screen:

```
Steak Steakwad        → shows "Steak", looks up Steakwad
Dr Donut DrDonutt     → names can have spaces
Dream                 → one word is used for both
```

<img src="images/server-step3-players.png" alt="The players list" width="420">

Press **Save**. After about 30 seconds the player pages show up. A username that's spelled wrong shows **Username not found** on its page.

---

## How often it updates

Each player is **one lookup**. DonutStats looks up one player at a time, so AUDISTAT spreads the lookups out so your key never goes over its hourly limit. The settings page tells you how often your players update.

| Plan | Lookups an hour | With 9 players, each one updates about every |
|---|---|---|
| Free | 60 | 11 minutes |
| Basic | 1,000 | 1 minute |
| Pro | 10,000 | 1 minute |

- **Fewer players means faster updates.** On Free, 3 players update about every 3 minutes.
- **Want everyone to update about once a minute?** You need **Basic** or higher (that covers all 16 players). Upgrades are in the DonutStats store.
- When the display starts, it looks everyone up straight away so the screen fills, then slows down for the rest of the hour to make up for it.
- If the limit is ever reached (say, after lots of restarts), the screen says **Waiting for the hourly limit** and carries on by itself.
- DonutStats only refreshes its own copy of the stats every so often. **"Updated 30m ago"** on a page means DonutStats' copy is that old.

---

## Good to know

- **Next page:** tap the screen (2.8") or press BOOT (1.9"). **Hold** to jump to the leaderboard. Pages also move on by themselves.
- **Leaderboard:** pick what it ranks by on the settings page (money, kills, K/D, playtime and more).
- **"Today" and the 7-day money graph** start empty and fill in day by day, starting the first midnight after you set it up. They're kept when the display restarts.
- **Pop-ups:** the kills pop-up works with any key. DonutStats doesn't say who's online, so the online and offline pop-ups only work with a key from **/api** in the game (pick *DonutSMP (key from /api in the game)* under **Server**).
- **Going back to normal AUDISTAT:** install it from the [main installer](https://dxxthly.github.io/Ideaspark-ESP32-Steam-Friends/). Your settings stay.

---

Fan-made. Not affiliated with or endorsed by DonutSMP or DonutStats.
