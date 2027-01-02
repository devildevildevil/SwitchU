# swiiSU
*Called SwitchU up to Beta 1.5. Updating from there moves everything to the new names by itself.*
A front end for a Nintendo Switch 1 running Atmosphère inspired by iisu: Switch games, emulated games, homebrew and system controls in one place, as the console's own HOME Menu. **Beta 1.7.**

Step-by-step installation, in Portuguese: **[COMO INSTALAR.md](COMO%20INSTALAR.md)**

| In this repository | |
|---|---|
| `SD card` | Everything that goes on the console's SD card. Copy its contents to the root of the card |
| `COMO INSTALAR.md` | The installation guide |
| `CREDITS.md` | Everyone whose work is in swiiSU |
| [Releases](../../releases) | The same files, one by one. swiiSU UPDATER reads them |

The project's source is on the branch `source`.

## Minimum versions
| | Minimum | |
|---|---|---|
| **Firmware** | **23.0.1** | Older ones were never tried and are not supported |
| **Atmosphère** | **1.12.2** | Older ones were never tried and are not supported |
| **Console** | Nintendo Switch 1 that already starts Atmosphère | Not for the Switch 2 |
| **System** | emuMMC | The one it was made and tried on |

| Your firmware | Atmosphère, at least | State |
|---|---|---|
| 23.0.1 | 1.12.2 | Every version up to Beta 1.5 was tried on the console |
| 23.5.0 | 1.12.2 | Built for it, not tried on a console yet |
| 23.6.0 | 1.12.3 | Built for it, not tried on a console yet |

Beta 1.6 ran on a console with firmware 23.0.1 and Atmosphère 1.12.3. Beta 1.7 was tested on a PC only, and nobody has seen its new HOME Menu part on a console yet. If anything goes wrong, hold **L and R** while the console starts: Nintendo's menu comes back.

> **SwitchU Beta 1.5 and older can't be the HOME Menu on firmware 23.6.0**: the console does not reach any menu. Update to swiiSU first, open it once, and only then update the firmware.

## The apps
| App | What it does |
|---|---|
| **swiiSU** | The HOME Menu itself, and the same as an ordinary app |
| **boostSU** | Overclock on and off, or a battery saver, with a guard that looks after the console |
| **cheatSU** | Cheats for the open game, offline only |
| **flipSU** | Drawing and animation |
| **Activity Logbook** | What you played, when and for how long |
| **tico-nect** | Downloads TICO's emulators from their own page and connects them for easy access |
| **swiiSU UPDATER** | Updates swiiSU, its apps and your other homebrew over the internet |
| **Achievements and RetroAchievements ready** | connect your account and track your own progress |

## boostSU
- **Off, Boost, Battery saver.** Boost never goes above 1785 MHz for the processor and 921 MHz for graphics, and less in handheld.
- It works only while a game or emulator is open. After a restart it is off, unless you choose otherwise.
- It turns itself off when the chip gets too hot, the battery runs low, a game or app crashes, the console refuses the speed, or the temperature can't be read. swiiSU tells you why on Home.
- Games and consoles that need it carry a small bolt. Before they open, swiiSU asks, and says how steady they run even with Boost. That is a rough guide, not a measurement.
- Every overclock is at your own risk.

## Updating
**System > swiiSU UPDATER > swiiSU and its apps.** Every file is compared and checked, only what changed is downloaded, and *Put the previous version back* undoes it.

## What you set up stays
Some packs clean the SD card when they update. The CNX Updater empties the folder `/config` and removes the HOME Menu of swiiSU, without listing either. From Beta 1.7 on, nothing is lost:
- Your Home, pictures, drawings, settings and keys have a second copy in `/switch/swiisu/.keep`. A smaller one, without keys, is in `/backup/swiisu`, together with your copies of game saves.
- **After updating the pack, open swiiSU once** from the Album or the Homebrew Menu. Everything is put back by itself, and after a restart the console starts with swiiSU again.
- To really start from zero, delete `/config/swiisu`, `/switch/swiisu/.keep` and `/backup/swiisu`.

## A fan project, free for everyone
swiiSU is made by a fan, for fans. It has **no profit and no commercial purpose**, and nobody may be charged for it.

**Anyone may download it, use it, change it and take it as the base for their own project**, one that fits them better. The source is on the branch `source`. Two things are asked:
- keep the credits, and add your own;
- respect the license of every part. uLaunch and our patch to it are GPL-2.0, and the typefaces, services and libraries belong to their makers.

## Credits
None of this would exist without the work of others. **[CREDITS.md](CREDITS.md)** names everyone, what of theirs is used, and under which license. The same list is on the console under **Settings > System > Credits**. Above all:
- [uLaunch](https://github.com/XorTroll/uLaunch) 1.2.6 by XorTroll is the part behind the HOME Menu, built with a patch that is on the branch `source`.
- [iiSU](https://iisu.network) by the iiSU Network inspired the look.
- boostSU follows the way [sys-clk](https://github.com/retronx-team/sys-clk) by the RetroNX team sets speeds.
- Emulators come from [TICO](https://github.com/ticohq/tico) by danfromtico, cheats from [switch-cheats-db](https://github.com/HamletDuFromage/switch-cheats-db) by HamletDuFromage and the authors of the cheats.
- The typefaces are Cal Sans UI by Mark Davis for Cal.com, and Lemon Milk by Marsnev, which the console fetches from its maker's page.

Something of yours is here without credit, or should not be here? Open an issue and it will be corrected.

swiiSU has no connection to Nintendo, iiSU or any project named here, and includes no games, emulators, keys or firmware.
