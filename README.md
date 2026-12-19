# Spindown XL

A tabletop game counter for the Waveshare ESP32-S3-Touch-LCD-7. Lay it flat in the middle of the table and tap the buttons to change the numbers.

It's the 7-inch, touchscreen version of [Spindown](https://github.com/jtruongdev/spindown), which runs on a small round screen with a knob. Spindown XL has the same games, with on-screen buttons where Spindown uses the knob:

- **Magic: The Gathering** for 1, 2 or 4 players, with life, commander damage, poison, a life history, and counters for mana, tokens and Scute Swarm.
- **Yu-Gi-Oh!:** Life Points for two players, with an LP history.
- **Riftbound:** a 1v1 points counter.
- **Digimon Card Game:** a memory gauge.

## How it works

### Home

The screen starts on the home page. Choose **Magic**, **Yu-Gi-Oh!**, **Riftbound** or **Digimon**. For Magic, choose **1 player**, **2 players** or **4 players** next (**Back** returns to the home page).

In a game, tap the round button in the middle of the screen to open that game's menu. Every menu has:

- **New game:** starts that game over.
- **Home:** back to the home page. Each game keeps its numbers while you're away, so you can go back to it.

The menu, the counters and the history each fill the screen. Tap **×** in the top-right corner to close them.

### Changing a number

Each player has a **−** button on their left and a **+** button on their right. Tap to change the number by 1, or hold to keep changing it.

While you tap, a small number by the total shows the change so far, such as **−3**. It disappears 2 seconds after your last tap.

Players across the table see their half or quarter of the screen upside down from your side, so it reads correctly for them. Their buttons are turned too: their **−** is still on their left.

### Magic: 4 players

Commander, 40 life each. The screen is split into quarters, one per player: **yellow** (top left), **teal** (top right), **purple** (bottom right) and **pink** (bottom left). The top two quarters are upside down.

- **Commander damage:** hold a quarter (anywhere but its buttons) for about half a second to see that player's commander damage. Every quarter turns to face that player. Their own quarter shows their **LIFE**. Each other quarter shows **CMDR DMG**: the damage they've taken from that quarter's player, in that player's colour. Change it with that quarter's buttons. Commander damage is also life loss, so their life changes by the same amount. Tap **×** in the middle to go back.
- Back on the life totals, each player's quarter shows the commander damage they've taken under their life, in each attacker's colour.
- **Poison:** in the menu, tap **Poison**. Each quarter shows its poison count in green, and its buttons change it. Tap **×** in the middle to go back. On the life totals, a player with poison has a green drop and count under their life.
- A player is out at **0 life**, **10 poison**, or **21 commander damage** from any one player: their number and edge turn dark grey. If the count comes back (for example, you undo a mistake), they return to normal.

Menu: **Mana**, **Tokens**, **Scute**, **Poison**, **New game**, **Home**.

### Magic: 2 players

A standard 1v1 game, 20 life each, with no commander damage. Player 1 (**purple**) has the bottom half and player 2 (**yellow**) the top half, upside down.

- **Poison:** as in 4 players. A player with poison has a green drop and count under their life.
- A player is out at **0 life** or **10 poison**.
- **History:** in the menu, tap **History** to see every life change in order, newest at the top. Player 1's changes are in the left column and player 2's in the right, each in their colour: the change (such as **−3**) next to the middle, and the life it left them on beside it. Taps in a row on one player are one entry, and changes that add up to nothing aren't recorded. Drag the list to scroll. The history keeps the last 100 changes and clears on **New game**.

Menu: **Mana**, **Tokens**, **Scute**, **Poison**, **History**, **New game**, **Home**.

### Magic: 1 player

Your own life in Commander, 40 to start, across the top of the screen.

Under it is a row of tiles, each with its own **−** and **+**:

- Four tiles for commander damage, one per commander: **yellow**, **teal**, **pink** and **purple**. Purple is you, since your own commander can damage you too. Commander damage also takes the same life off you.
- A green **poison** tile.

You're out at **0 life**, **10 poison** or **21 commander damage** from one commander: your number and edge turn dark grey.

Menu: **Mana**, **Tokens**, **Scute**, **History** (your life changes, newest first), **New game**, **Home**.

### Magic counters

Opened from a Magic game's menu. **Reset** sets that counter back to 0. The counters keep their values while you're away, and **New game** in any Magic game resets them.

- **Mana:** a tile each for white, blue, black, red, green and colourless mana.
- **Tokens:** a tile each for **tapped**, **summoning sick** and **untapped** tokens. At the start of your turn, tap **New turn** to move every tapped and summoning-sick token to untapped.
- **Scute Swarm:** one count, with **−**, **+** and **Double** (up to 999,999).

### Yu-Gi-Oh!

Life Points for a two-player duel, 8000 each. Player 1 (**blue**) has the bottom half and player 2 (**red**) the top half, upside down.

- Each side has **−1000** and **−100** on the left and **+1000** and **+100** on the right. For example, 2500 damage is **−1000** twice, then **−100** five times.
- A player on 0 LP has lost: their number and edge turn dark grey.
- **History:** in the menu, tap **History** to see every LP change in order, newest at the top, as in 2-player Magic.

Menu: **History**, **New game**, **Home**.

### Riftbound

A points counter for a 1v1 game of Riftbound.

- The screen is split in two, one half per player. The top half is upside down for the player across the table.
- Each player's points go from 0 to 20.
- Along each player's edge, a bar of 8 segments, one per point needed to win, fills from that player's left as they score.
- A player wins at **8 points** if they're ahead of their opponent: their number and bar turn gold. If both players are on 8 or more and tied, neither has won yet.

Menu: **New game**, **Home**.

### Digimon

A memory gauge for the Digimon Card Game, from [memory_gauge](https://github.com/jtruongdev/memory_gauge).

- Memory runs along the track from **10** on Player 1's side (left, blue), through **0**, to **10** on Player 2's side (right, red). **Tap a spot on the track** to move memory there, or use the arrow buttons to move it one step at a time.
- The big number is the memory, in the colour of the side it's on. The bar along the bottom edge is blue for Player 1's side and red for Player 2's, and half and half at 0.
- Under the track, the gauge shows whose turn it is and that player's turn number, such as **PLAYER 2   TURN 3**:
  - The turn passes when memory moves onto the other player's side.
  - The turn number counts each player's own turns, so both players have a turn 1, a turn 2 and so on.
  - At the start of a game, it shows **TURN 1** with no player, because the gauge doesn't know who's going first. The first time memory moves onto a player's side, the gauge treats the first player's turn as over: that player is shown with **TURN 1**.
  - Changes in a row count as one action. If you overshoot onto the other player's side and come back within 2 seconds, the turn isn't passed.
- While memory changes, a small number beside it shows the total change so far: **+N** on the right, **−N** on the left. It disappears 2 seconds after the last change.

Menu: **New game**, **Home**.

## Hardware

- [Waveshare ESP32-S3-Touch-LCD-7](https://www.waveshare.com/wiki/ESP32-S3-Touch-LCD-7): 800×480 display, GT911 capacitive touch, 8 MB flash, 8 MB PSRAM.

The board has two USB-C ports, **UART** and **USB**. Either one can flash the firmware. Log messages go to the **UART** port, which shows up as a **CH343** serial device (`1A86:55D3`).

## Building and flashing

You build the firmware on your computer and copy it to the board over USB-C. The first time takes about 10 minutes, most of it downloading tools. After that, a flash takes under a minute.

1. **Install PlatformIO.** The easiest way is the **PlatformIO IDE** extension for [Visual Studio Code](https://code.visualstudio.com/). If you'd rather use the command line, install [PlatformIO Core](https://docs.platformio.org/en/latest/core/installation/index.html).
2. **Get the code.** Clone this repository, then open its folder (the one that contains `platformio.ini`) in VS Code.
3. **Connect the board** with a USB-C cable that carries data, to the port marked **UART**.
4. **Build and flash.** In VS Code, click the right-arrow (**→**) button in the blue status bar. On the command line, from the project folder:

   ```sh
   pio run -t upload
   ```

   If more than one device is connected, name the port, for example `pio run -t upload --upload-port COM6`.

The board restarts on its own and shows the home page.

To see log messages from the board, open the serial monitor at 921600 baud (the plug icon in VS Code's status bar, or `pio device monitor`). Close the monitor before you flash again: an open monitor keeps the port busy and the upload fails.

### Troubleshooting

| Problem | What to try |
|---|---|
| No port appears | Try a different USB-C cable (it might be charge-only) or a different USB port on your computer. |
| `Could not open port`, `Access is denied` or `port is busy` | Another program is using the port. Close any serial monitor, then try again. |
| The upload stalls at `Connecting...` | Hold the **BOOT** button, tap **RESET**, release **BOOT**, then flash again. |
| The screen stays black | Check the serial log for errors. The backlight is switched on by the CH422G IO expander in `src/board/board.cpp`. |

## Testing from your computer

`tools/devctl.py` taps the screen and takes screenshots over the UART port, so you can check a change without touching the board:

```sh
python tools/devctl.py COM6 reset tap 205 200 tap 400 230 shot two-players.png
```

Commands run in order: `tap X Y`, `hold X Y MS`, `wait MS`, `shot FILE.png`, `who X Y` (which object a tap there reaches), `perf` (LVGL time per loop), `mem` (free memory) and `reset` (restart the board, back to the home page). It needs `pyserial`, which PlatformIO's Python already has: run it with `~/.platformio/penv/Scripts/python` (Windows) or `~/.platformio/penv/bin/python` (macOS and Linux).

## Configuration

| Setting | Location |
|---|---|
| Starting life, life limit, lethal commander damage and poison, player colours | `src/mtg.h` |
| 4-player seats and colours (`SEATS`) | `src/mtg4.cpp` |
| 1-player commander colours (`COMMANDER_COLORS`) | `src/mtg1.cpp` |
| Change indicator hide delay (`DELTA_HIDE_MS`) | `src/ui_common.h` |
| Hold-to-repeat timing | `board_init` in `src/board/board.cpp` |
| Life history length (`HISTORY_MAX`) | `src/history.h` |
| Mana and token colours and names (`MANA`, `TOKENS`) | `src/tools_ui.cpp` |
| Yu-Gi-Oh! starting LP and steps (`YGO_START_LP`, `YGO_SMALL_STEP`, `YGO_BIG_STEP`) | `src/games.h` |
| Riftbound victory score and point limit (`RIFT_VICTORY`, `RIFT_MAX`) | `src/games.h` |
| Digimon memory limit (`MEMORY_LIMIT`) | `src/games.h` |
| Display pins and timings | `src/board/lcd.h` |

## Project layout

```
src/
  main.cpp          setup and main loop
  app.*             home and Magic pages, game menus, the menu button
  panel.*           a player's area: number, − and + buttons, change indicator, badges
  mtg.h             Magic rules, limits and player colours
  mtg1.cpp          Magic, 1 player
  mtg2.cpp          Magic, 2 players
  mtg4.cpp          Magic, 4 players
  history.*         life history and its screen
  tools_ui.*        mana, token and Scute Swarm counters
  games.h           Yu-Gi-Oh!, Riftbound and Digimon settings
  ygo.cpp           Yu-Gi-Oh! Life Points
  riftbound.cpp     Riftbound points
  memory_gauge.cpp  Digimon memory gauge
  ui_common.h       shared colours, sizes and widget helpers
  fonts.*           Montserrat Bold at any size
  assets/           the embedded font and the poison drop image
  board/            display, touch, IO expander, LVGL setup and the serial test commands
assets/             the font subset and its licence
tools/
  devctl.py         tap and screenshot the board over serial
  ttf_to_c.py       embeds the font subset as C
  make_drop_image.py draws the poison drop
include/lv_conf.h   LVGL configuration
platformio.ini      build settings
```

To regenerate the assets:

```sh
python tools/ttf_to_c.py assets/Montserrat-Bold-subset.ttf montserrat_bold_ttf src/assets/montserrat_bold_ttf.c
python tools/make_drop_image.py 26 36 src/assets/poison_drop.c
```

## Credits

- **Font:** [Montserrat](https://github.com/JulietaUla/Montserrat) Bold, SIL Open Font License 1.1 (`assets/OFL.txt`).
- **Graphics:** [LVGL](https://lvgl.io/) 9.2, with [LovyanGFX](https://github.com/lovyan03/LovyanGFX) for the display and touch.

This is a fan-made tool. It is not affiliated with or endorsed by Wizards of the Coast, Konami, Bandai or Riot Games.
