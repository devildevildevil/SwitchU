# SwitchU
A front end for a Nintendo Switch 1 running Atmosphère inspired by iisu: Switch games, emulated games, homebrew and system controls in one place, as the console's own HOME Menu. **Beta 1.**

Step-by-step installation, in Portuguese: **[COMO INSTALAR.md](COMO%20INSTALAR.md)**

| In this repository | |
|---|---|
| `SD card` | Everything that goes on the console's SD card. Copy its contents to the root of the card |
| `COMO INSTALAR.md` | The installation guide |
| [Releases](../../releases) | The same files, one by one. SwitchU Updater reads them |

The project's source is on the branch `source`.

| Works with | |
|---|---|
| Console | Nintendo Switch 1 |
| Firmware | 23.0.1 |
| Atmosphère | 1.12.2, with emuMMC |

## The apps
| App | What it does |
|---|---|
| **SwitchU** | The HOME Menu itself, and the same as an ordinary app |
| **Boostchu** | Overclock on and off, or a battery saver, with a guard that looks after the console |
| **Cheatchu** | Cheats for the open game, offline only |
| **Flipnotchu** | Drawing and animation |
| **Activity Logbook** | What you played, when and for how long |
| **tico-nect** | Downloads TICO's emulators from their own page and connects them for easy access |
| **SwitchU Updater** | Updates SwitchU, its apps and your other homebrew over the internet |
| **Achievements and RetroAchievements ready** | connect your account and track your own progress |

## Boostchu
- **Off, Boost, Battery saver.** Boost never goes above 1785 MHz for the processor and 921 MHz for graphics, and less in handheld.
- It works only while a game or emulator is open. After a restart it is off, unless you choose otherwise.
- It turns itself off when the chip gets too hot, the battery runs low, a game or app crashes, the console refuses the speed, or the temperature can't be read. SwitchU tells you why on Home.
- Games and consoles that need it carry a small bolt. Before they open, SwitchU asks, and says how steady they run even with Boost. That is a rough guide, not a measurement.
- Every overclock is at your own risk.

## Updating
**System > SwitchU Updater > SwitchU and its apps.** This page is private, so the console needs a key once: a fine-grained token for this repository only, with *Contents: Read-only*. The app shows how. Every file is compared and checked, only what changed is downloaded, and *Put the previous version back* undoes it.

## Credits
- The part behind the HOME Menu is [uLaunch](https://github.com/XorTroll/uLaunch) 1.2.6 by XorTroll (GPL-2.0), built with a patch that is on the branch `source`.
- Boostchu follows the way [sys-clk](https://github.com/retronx-team/sys-clk) by the RetroNX team sets speeds ("beer-ware").
- Emulators come from [TICO](https://github.com/ticohq/tico) by danfromtico, cheats from [switch-cheats-db](https://github.com/HamletDuFromage/switch-cheats-db).

A personal project inspired on iiSU visuals. It has no connection to iiSU, and includes no games, emulators, keys or firmware.
