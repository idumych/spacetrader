# Space Trader

**Trade, fight and fly your way to a fortune among 120 star systems**, natively on
[Renku OS](https://github.com/RenkuOS/Source) (a fork of Haiku), on
[VitruvianOS](https://v-os.dev) (V\OS), a BeOS-like OS based on Linux, and on Linux
through [Hokku](https://github.com/idumych/hokku).

A port of Pieter Spronck's Space Trader 1.2.2 for Palm OS. You start with a Gnat,
1000 credits and a galaxy of systems that each want different goods. Buy cheap,
sell dear, upgrade your ship, and decide what to do about the police, the pirates
and the traders you meet on the way. The original game code runs unchanged in its
rules; the screens are a new front end written against the BeAPI, drawn as a
trading console: riveted metal panels, a glowing star chart, green LCD readouts,
seven-segment counters, a hull gauge and a big Warp button.

> **[Download Space Trader 0.1.0](https://github.com/idumych/spacetrader/releases/latest)**
>
> | Platform | File | Install |
> |---|---|---|
> | Renku OS x86_64 | `spacetrader-0.1.0-1-x86_64.hpkg` | `pkgman install ./spacetrader-0.1.0-1-x86_64.hpkg` |
> | Renku OS arm64 | `spacetrader-0.1.0-1-arm64.hpkg` | `pkgman install ./spacetrader-0.1.0-1-arm64.hpkg` |
> | VitruvianOS 0.7, amd64 / arm64 | `spacetrader_0.1.0-1_amd64.deb` / `_arm64.deb` | `sudo apt install ./spacetrader_0.1.0-1_amd64.deb` |
> | Linux x86_64 / aarch64 (glibc 2.39+) | `SpaceTrader-0.1.0-x86_64.AppImage` / `-aarch64.AppImage` | `chmod +x SpaceTrader-0.1.0-x86_64.AppImage && ./SpaceTrader-0.1.0-x86_64.AppImage` |
>
> Every file is listed with its checksum in `SHA256SUMS` on the release page.
> [Platforms](#platforms) says how each was tested.

## Where it comes from

Space Trader was written by **Pieter Spronck** for Palm OS (version 1.2.2, 2002) and
released under the GNU General Public License, version 2 or later. This port
imports its C source from
[videogamepreservation/spacetrader](https://github.com/videogamepreservation/spacetrader)
(the same code as [bytesuji/spacetrader](https://github.com/bytesuji/spacetrader),
plus the licence and headers); the first commit is that import, unchanged apart from
line endings.

- **The game is the original's:** `src/core/` is Spronck's C code, with its Palm OS
  user interface fenced off and a small shim standing in for the Palm calls it
  still makes. Prices, encounters, quests, special events and scoring all come
  from it.
- **The screens are new:** `src/haiku/` is a native front end that lays the game
  out for a desktop as one console: the galactic chart, the target's LCD and the
  Warp button on the left, the docked screens behind lit tab keys on the right, a
  status strip of counters and gauges along the bottom, and encounters in a
  porthole window of their own.
- **The art is new:** the ships, the chart, the console panels, the encounter
  animations and the app icon are new, drawn in code. The original's pictures, by Alexander Lawrence, are
  **not** used and are not covered by the GPL, so the Palm resource files are not in
  this repository.

This port is **not affiliated with or endorsed by Pieter Spronck**. It follows the
[Haiku Human Interface Guidelines](https://www.haiku-os.org/community/getting-involved/designing/):
sentence case for the original's Title Case labels, standard menus and shortcuts,
settings in `~/config/settings/Space Trader`.

## Features

**Trading**
- **Galactic chart:** all 120 systems, your fuel range, wormholes, the system you're
  tracking; click a system to see its size, tech level, government, police and
  pirates, and the cost of the warp.
- **Market:** buy, sell and dump goods, with the target system's prices next to
  this one's, so you can see the profit before you warp.
- **Shipyard:** fuel, repairs, an escape pod, fifteen ship types to buy (with trade-in),
  weapons, shields and gadgets to buy and sell.
- **Bank:** loans and insurance.
- **System:** news, special events and crew for hire.
- **Commander:** your status, ship, quests and special cargo.

**Encounters**
- **Police, pirates and traders** in their own window: attack, flee, surrender,
  submit to inspection, bribe, trade or ignore, as in the original.
- **Animated fights** seen through a porthole: laser bolts coloured by weapon,
  shield bubbles that flash when hit, hull hits with sparks, damage marks on the
  hull, ships that explode into debris, and police lights; LED bars for both
  ships' hull and shields, and the log in a green terminal.
- **Plunder** a beaten ship, and jettison cargo when you need the room.

**The rest of the game**
- New commander with difficulty and skill points, high scores, retiring,
  the end-of-game screens, a saved current game and snapshots to switch between,
  and the original's settings and help texts.

## Screenshots

Taken on Renku OS x86_64 in a VM.

| | |
|---|---|
| ![The welcome screen with a Wasp over a star field](docs/screenshots/renku-welcome.png) | ![The galactic chart next to the Market tab](docs/screenshots/renku-main-market.png) |
| **Welcome**: the first screen of a new install | **Chart and market**: a target picked, its prices beside this system's |
| ![A police Firefly with its lights on summons the player to an inspection](docs/screenshots/renku-police.png) | ![A pirate Gnat explodes under the player's laser](docs/screenshots/renku-explosion.png) |
| **Police**: an inspection, lights flashing | **Pirates**: a pirate Gnat explodes |
| ![The Bounty alert over the pirate's debris](docs/screenshots/renku-bounty.png) | ![The Plunder window with the victim's cargo](docs/screenshots/renku-plunder.png) |
| **Bounty**: 300 credits for the pirate | **Plunder**: steal from a ship that surrendered |
| ![The Shipyard's list of ships for sale, with the Hornet's details](docs/screenshots/renku-shipyard-ships.png) | ![The Commander tab's status page](docs/screenshots/renku-commander.png) |
| **Shipyard**: ships for sale, with trade-in prices | **Commander**: skills, money, kills and record |
| ![The Royal Times newspaper](docs/screenshots/renku-news.png) | ![The Bank tab with a loan taken](docs/screenshots/renku-bank.png) |
| **Newspaper**: the local headlines | **Bank**: loans and insurance |
| ![The Settings window](docs/screenshots/renku-settings.png) | ![The New commander window with skill points shared out](docs/screenshots/renku-new-commander.png) |
| **Settings**: the original's options in one window | **New commander**: name, difficulty and skills |
| ![The main window on VitruvianOS, with the chart and the Market tab](docs/screenshots/vos-main-market.png) | ![The main window on Linux through Hokku, with the System tab](docs/screenshots/linux-system.png) |
| **VitruvianOS**: the same console on V\OS 0.7 | **Linux**: the AppImage, drawn by Hokku |

## Status

| Part | State |
|---|---|
| Game core (`src/core/`) | `make test`: a bot plays 400 random games of up to 1000 steps under the address and undefined-behaviour sanitizers, with save and load, on the host |
| Main window: chart, warp, Market, System | Works on Renku x86_64: tested by hand |
| Shipyard | Works on Renku: repairs, fuel, ships list, buying a ship, buying and selling equipment |
| Bank | Works on Renku: loans, paying back, insurance tested |
| Commander | Works on Renku: status, ship, quests, special cargo tested |
| Encounters | Works on Renku: police (with lights), traders, pirates, fights, bounty, scooping, explosions tested |
| Plunder, jettison, special events, newspaper, settings, new commander | Work on Renku: tested by hand |
| High scores, retiring, game-over screens, hiring and firing crew, snapshots | Works on Renku |
| Packages | Built in GitHub CI: the Renku `.hpkg`s cross-compiled against Renku's own packages, the `.deb`s against a VitruvianOS SDK, the AppImages with Hokku |

**Where it differs from the original:** the docked screens are tabs beside the chart
instead of separate screens; the whole window is drawn as a console instead of the
Palm's black-and-white forms; encounters have animated fights; labels are in
sentence case; all pictures are new. The game's own windows (the newspaper,
Settings, New commander, special events, the end of a game) are drawn as the
console too; alerts and the amount dialogs are plain Haiku ones.

## Platforms

| Platform | State |
|---|---|
| Renku OS x86_64 | Tested by hand in a VM; the 0.1.0 package installed and run there |
| Renku OS arm64 | The 0.1.0 package installed and run on Renku's arm64 nightly in an emulated VM |
| VitruvianOS 0.7, amd64 | The 0.1.0 package installed and run in a VM |
| VitruvianOS 0.7, arm64 | The 0.1.0 package installed and run in an emulated VM |
| Linux x86_64 | The AppImage started under X11 and Wayland in CI and here, with a saved game |
| Linux aarch64 | The AppImage started under X11 and Wayland in CI on arm64 runners |

## Using it

Start Space Trader from the Deskbar's Applications menu (or run `SpaceTrader` from
where you built it). Click **New game** on the welcome screen, share out your skill
points, then pick a system on the chart and click **Warp**. The game saves itself
when you quit and carries on where you left off.

| Keys | Action |
|---|---|
| Alt+N | New game |
| Alt+S | Save snapshot |
| Alt+1 … Alt+5 | System, Market, Shipyard, Bank, Commander tab |
| Alt+H | Help on this tab |
| Alt+, | Settings |
| Alt+Q | Quit |

Saved games and high scores are in `~/config/settings/Space Trader`.

## Building

Release packages are built in GitHub CI (`.github/workflows/`). By hand, on
Renku OS (or Haiku), with `gcc`, `make` and `haiku_devel` installed:

    make            # ./SpaceTrader
    make install    # copies it to ~/config/non-packaged/apps

On any host with a C compiler:

    make test                     # the bot plays 400 games under ASan and UBSan
    sh tools/haiku-typecheck.sh   # checks src/haiku against Haiku's headers (needs .haiku-headers)

`make obj/test/make-save` builds a test aid that writes a saved game set up for
trying screens that are hard to reach by playing (a strong ship, the Plunder screen,
a shipyard, being destroyed, Utopia); see `tests/make-save.c`.

## How it's built

- `src/core/` is Spronck's C code. Its Palm OS UI is fenced off with `#ifdef PALM_UI`;
  `PalmShim.c` provides what the game still needs from Palm OS (strings, memory,
  random numbers, forms and alerts) and calls the front end through the `ui_*` hooks
  in `UiHooks.h`. `Resources.c` holds the original's alerts, strings and forms,
  generated from its resource file by `tools/extract-resources.py`.
- The game still decides which form is current and which buttons show; the front end
  shows each Palm form as a tab, a window or a dialog laid out from the form's
  resources, and draws the original's screen text with native controls.
- `src/haiku/` is the BeAPI front end: `MainWindow` (chart and tabs),
  `EncounterWindow` and `EncounterView` (the fight and its animations, fed by the
  core's `ui_shot` hook), `ShipArt` (the fifteen ships as vector drawings).
- `tests/bot.c` plays random games against the core with no UI at all.

The commit messages describe each step of the port.

## Licence

GNU General Public License, version 2 or later; see [COPYING](COPYING).
Copyright 2000–2002 Pieter Spronck (the game); 2026 Ian Dumych (the port, the
Haiku front end and its art).
