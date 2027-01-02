# swiiSU
The front end of a Nintendo Switch running Atmosphère: Switch games, emulated games, homebrew and system controls in one place, as the console's own HOME Menu. **Version: Beta 1.8.** Its eight apps are boostSU (overclock), cheatSU (cheats), flipSU (drawing), fileSU (files), syncSU (the same folders on PC and server), Activity Logbook, tico-nect (emulators) and swiiSU UPDATER.

| Works with | |
|---|---|
| Console | Nintendo Switch 1 |
| Firmware | **23.0.1 at least.** Also built for 23.5.0 and 23.6.0, which have not been tried on a console yet |
| Atmosphère | **1.12.2 at least**, and 1.12.3 at least for firmware 23.6.0. With emuMMC. Made on the CNX pack 23.5.0-2 |

A personal project modeled on iiSU, the Android launcher. It has no connection to iiSU, contains none of its code, and does not include its artwork. No games, emulators, keys or firmware are included.

## Install
**The published files and their step-by-step guide are on the branch `main`** (`docs/COMO INSTALAR.md` here). The steps below also cover the optional start-up pictures, which are not part of the published files.

The whole way, from an empty SD card to the finished console. **To update from an older version, go straight to step 5.**

Everything of swiiSU is in **`swiiSU-install-kit-1.zip`** and **`swiiSU-install-kit-2.zip`**, kept on the PC. Extract both **into the same folder**. Nothing in these steps needs internet. Allow about an hour for a new card (most of it is waiting for copies), or ten minutes for an update.

| In that folder | What it is |
|---|---|
| `1 - Copy to the SD card` | swiiSU, its three apps and the Hekate pictures |
| `2 - Boot pictures (CNX 23.5.0-2 only)` | The start-up pictures, and the original file |
| `3 - Source` | The project itself, for a later version |
| `GUIDE.html` | This guide. Opens in any browser, also offline |

### What you need
- The Switch 1 that already starts custom firmware (with a modchip, or an early model started with a jig and a payload). This guide does not cover the chip.
- An SD card of **128 GB or more** (an emuMMC alone takes about 30 GB), and a card reader or a USB-C cable.
- A Windows PC with 7-Zip or the built-in unzip.
- The **CNX pack 23.5.0-2**: Atmosphère, Hekate and their files. Keep its zip next to the kit, so you never need to look for it.
- The two kits above.

| Word | Meaning |
|---|---|
| Hekate | The menu before the console starts. Payloads, backups and the SD card are handled there |
| Atmosphère | The custom firmware |
| sysMMC | The system inside the console |
| emuMMC | A copy of that system on the SD card. Everything here happens on it, and the console's own system stays as it is |

### Before you format a card that is in use
Formatting erases **everything on it, and emuMMC is on it**. Copy these folders to the PC first:

| Folder | Holds |
|---|---|
| `emuMMC` | The whole emuMMC: its games, users and saves. The most important one |
| `Nintendo` | Installed games of the original system |
| `config/swiisu` | Your Home, settings and pictures |
| `custom` | Your own pictures and songs, and in `custom/flipSU` everything you draw |
| `backup` | Your save copies, a small second copy of your settings, and what syncSU put aside |
| `JKSV`, `save` | Other save copies |
| `roms`, `retroarch`, `switch` | Emulated games, emulators and homebrew |
| `atmosphere/contents` | Mods and cheats |
| `backup` | The NAND backup made by Hekate, if it is still there |

An emuMMC lives in files (a folder such as `emuMMC/SD00`, like the one this project was made on) or in a hidden partition. Files are copied like any other folder. A **partition is not visible on the PC**: in Hekate use *Tools > Backup eMMC*, switch on *SD emuMMC Raw Partition*, and back up both entries.

### Step 1 - Format the card
1. In Hekate: *Tools > Partition SD Card*, leave the emuMMC size at 0, then *Next Step* and *Start*. This makes one big **FAT32** partition. On the PC, a tool such as guiformat does the same; Windows' own formatter does not offer FAT32 for large cards.
2. exFAT also works, but breaks more easily when the console crashes. Prefer FAT32.

### Step 2 - Atmosphère and Hekate
1. Put the card in the PC. Hekate can also show it by cable: *Tools > USB Tools > SD Card*.
2. Extract the **CNX pack** and copy **its contents** to the root of the card. Afterwards the card has the folders `atmosphere`, `bootloader` and `switch` directly in it, not inside another folder.
3. The pack always goes **before** swiiSU, because it brings files that swiiSU replaces.
4. Had folders saved? Put them back now. If Windows asks about files in `atmosphere` or `bootloader`, keep the pack's version.
5. Eject the card, put it in the console and start it. Hekate should appear.

### Step 3 - Back up the console (once, on a new console)
1. In Hekate: *Tools > Backup eMMC > eMMC BOOT0 & BOOT1*, then *eMMC RAW GPP*. The second takes 30 to 60 minutes and needs about 30 GB free.
2. If it stops for lack of space, move the files to the PC and start it again: it continues where it was.
3. Copy the folder `backup` to the PC **and keep it for good**. It is the only sure way back if the console's own memory is ever damaged. Then delete it from the card.

### Step 4 - emuMMC
**If you put your `emuMMC` folder back in step 2, it is already there**: only check 3.
1. In Hekate: *emuMMC > Create emuMMC > SD File*. It copies the console's system to the card; allow 20 to 40 minutes.
2. When it is done, *Close*.
3. In *emuMMC > Change emuMMC*, choose the one under *SD File*. The emuMMC page must now say **Enabled**.
4. Go to *Launch* and choose **ATMOSPHERE**. In *System Settings > System*, the version ends in **E**: that means emuMMC. **S** means the console's own system; in that case, go back to 3.
5. The firmware on the emuMMC must be **at least 23.0.1**, and not newer than your Atmosphère supports. If it is older, update it with the pack's own tool (Daybreak, in the Homebrew Menu) before going on.

### Step 5 - Copy swiiSU
1. Open `1 - Copy to the SD card` in the kit.
2. Select **everything inside it** and copy it to the root of the card. Choose **Replace the files** when asked.
3. Check that these exist: `switch/swiisu/swiisu.nro` and `ulaunch/bin/uMenu/main`.
4. Hekate now shows swiiSU's icons and background.

### Step 6 - Start-up pictures
The two pictures that appear while Atmosphère starts are inside its file `package3`. The file in the kit has only those two replaced.

Only with **CNX 23.5.0-2**, whose `atmosphere/package3` belongs to Atmosphère 1.12.2. **With any other pack, skip this step**: the file would not fit.
1. Copy `package3` from `2 - Boot pictures` into the `atmosphere` folder of the card and replace the one there.
2. If the console ever stops right after choosing ATMOSPHERE, put `package3-original` back under the name `package3`. Nothing in the console itself is changed.

The first version of this file (0.10.0) did stop the console. This one, made in another way in 0.11.0, passes the kernel's own unpacking code on a PC.

### Step 7 - Turn it on
1. Put the card in the console and start **ATMOSPHERE** from Hekate.
2. Hold **R** while opening any installed game. The Homebrew Menu opens; choose **swiiSU**. Without an installed game, as on a console that was just formatted, open the Album instead; that is enough for this step.
3. Go to **System > HOME Menu > Turn on and restart**.
4. The console now starts straight into swiiSU, and the **HOME** button comes back to it.

### Step 8 - Set it up
1. **With `config/swiisu` put back**, your Home is already as you left it. Skip to 4.
2. **Starting fresh**, the setup guide asks for the theme, the background and what to put on Home.
3. Connect to Wi-Fi: **System > Settings > Internet > Choose a network** (or the Wi-Fi tile). Covers and console icons then arrive by themselves. Optional free accounts for more artwork: **System > Online accounts**.
4. **Your user**: touch the name at the top left to change its name and picture, or to add another.
5. **Emulators**: put RetroArch in place with its own files (`/switch/retroarch_switch.nro` and `/retroarch`), and games in `/roms/<system>`. The first time you open a PSP, N64, Dreamcast, Saturn, GameCube, DS or 3DS game, choose which of your games lends its memory (also under **System > App memory**).
6. **Controllers**: **System > Controllers** pairs any controller, DualSense and Xbox included.
7. **Your own pictures and music** go in the folder `custom` on the card, which the first start makes. They can then stand on Home: **A** on an empty space > *Custom*.
8. Press **+** for brightness, volume, menu sounds, music, theme and background.

### Check that all is well
| Look at | It should be |
|---|---|
| After choosing ATMOSPHERE | Two pictures in swiiSU's look, then your Home |
| **HOME** inside a game | The game shrinks into its tile, and opens again with **A** |
| **System > System information** | Firmware 23.0.1, Atmosphère 1.12.2, emuMMC |

### Update swiiSU
Repeat step 5 with the newer kit, and step 6 if you use the start-up pictures. Settings and Home stay. **Coming from SwitchU, the name up to Beta 1.5**: the first start moves everything from `/config/switchu` to `/config/swiisu`, gives the apps their new folders and removes the old files; there is nothing to do by hand. *Put the previous version back* in the updater also brings the old names back. The part that runs behind the HOME Menu is replaced by itself on the first start, and the next restart uses it.

### Update the pack, Atmosphère or the firmware
1. Update swiiSU first, and open it once. SwitchU Beta 1.5 and older stop on firmware 23.6.0 before any way back works.
2. Update the pack. The CNX Updater empties `/config` and deletes the folder of the HOME Menu while it works. In its list of files to preserve, a mark means **remove**: leave `swiisu`, `ulaunch`, `backup` and `custom` unmarked.
3. Repeat step 5, because a pack puts its own Hekate pictures back. Step 6 only if the pack is still 23.5.0-2: our `package3` belongs to Atmosphère 1.12.2, and a newer firmware does not start with it.
4. Open swiiSU once from the Album or the Homebrew Menu. It puts your settings back from `/switch/swiisu/.keep` and takes its place as the HOME Menu again; restart when it asks. With another firmware than before it asks first. If it doesn't start, see below and wait for a matching version.

### If the console doesn't start properly
Try these in order. None of them touches games or saves.

| Try | How |
|---|---|
| Nintendo's menu, from the console | Hold **L and R** while it starts |
| Wait | After three failed starts in a row it goes back by itself |
| Nintendo's menu, from the PC | Delete the file `/atmosphere/contents/0100000000001000/exefs.nsp`. Only this file: themes live in the same folder |
| It stops right after choosing ATMOSPHERE | Put `package3-original` back, see step 6. It is also on the card, in `/config/swiisu/backups` |
| Frozen on a black screen | Hold the power button for 12 seconds, then start again |

Then send `/config/swiisu/log.txt`, `log-previous.txt` and, if it exists, `log-crash.txt`.

## As the HOME Menu
- **HOME** while playing suspends the game and opens swiiSU. HOME again goes back to the game. The open game is marked *Open*; press **X** on it, and *Close it* is the first choice. The other choices follow from short to long. Opening another game, also an emulated one, asks before closing it.
- Sleep, restart and power off are in Quick settings (**+**). Album, controllers, Mii Editor, users and internet settings are in System. The eShop is part of the normal HOME Menu: turn swiiSU off for that.
- **System > Settings** has the console's own settings: screen, TV, sound, internet, controllers, sleep, data, clock, language and more (**L / R** changes the section, left and right change a value). Not in there: system updates and factory reset, which don't go well with a modded console, and parental controls and stick calibration, which only exist in Nintendo's own menu.
- **System > Album** shows your screenshots and videos in the theme you use. **A** opens a picture large, **X** puts it on Home, copies it to `/custom` or deletes it. Videos play in Nintendo's album (**Y**).
- **App memory** lets emulators use a real game's memory. Without it, apps open with limited memory. An app opened with full memory is closed from Home with **X**.

### Users
Touch the name at the top left, or go up from the top row and press **A**. Everything happens on swiiSU's own screens:
- switch user, change the name (up to 10 characters) or the picture, add a user, remove one;
- **My profile** (also in System) shows your picture, your experience points (one for every minute played) and a short text about you (**X** changes it). **Y** also changes the shape of the picture and adds one social network: choose it, type your user name, and the link is made for you, with your games by hours beside them. **A** on a game opens its page in the Activity Logbook;
- pictures come from ready-made shapes, your games, `/config/swiisu/pictures`, a GIF from flipSU, or `/custom`. Your own pictures open in a tool where you move and enlarge them and see the result as a circle, a rounded square and a square. A GIF moves in swiiSU; the console itself keeps its first picture.

Removing a user asks twice, and its saves can't be opened afterwards. The one playing can't be removed. Friends, online status and linking a Nintendo account need Nintendo's servers and stay in Nintendo's own menu.

It uses the system part of [uLaunch](https://github.com/XorTroll/uLaunch) 1.2.6 by XorTroll (GPL-2.0), built with our patch `home/system-part.patch`, which prevents freezes when a game is suspended or HOME is pressed while one starts, in `/ulaunch/bin/uSystem` and `/ulaunch/bin/uLoader`; `home/menu.json` comes from the same project. Nothing is written to the console's own memory.

## flipSU
Draw page after page and watch them move. An app of our own, flat and simple, in the spirit of the old handheld one; it counts as a game in the *Recent games list*, but never takes the *Recently played* tile. The original could not be ported: its source was never published and it only runs on its own console.
- **Files:** a new one is called *Untitled*, with the date and time it was made; those stay whatever name you give it. On the main page, press **X**, touch the three dots, or hold a finger on a flipnote to open, rename, duplicate, share or delete it. The hints at the bottom are buttons too.
- **Drawing:** finger, or left stick with **A** (**B** erases). Pen, eraser, patterns, fill, line, select and move; five sizes, eight colors, two layers, and the pages before showing through.
- **Buttons:** **L / R** pages (R at the end makes a new one), **-** play, **Y** undo, **right stick** redo, **ZL** color, **ZR** layer, **X** tools with the buttons, **+** menu.
- **Layers:** front and back, at the bottom left. The buttons below show only the layer you draw on, swap the two, make them one, or empty the one you draw on.
- **Sound:** four sounds per page out of twelve, and music from `/custom/flipSU/music`. There is no microphone recording.
- **Old flipnotes:** put `.ppm` files from the handheld in `/custom/flipSU/old`, then *Open old flipnotes*. Their sounds and music come along.
- **Sharing:** a moving picture (GIF) in `/custom/flipSU/shared`. On Home, choose an empty space, then *Add to this space > Picture*, and it moves there. Drawings save themselves in `/custom/flipSU`.

## fileSU
Looks through the SD card, and through what can be read of the console's own memory. **System > fileSU**.
- **A** opens a folder, a picture or a text; **X** shows everything else: rename, move, copy, details, new folder, delete. **Y** chooses several at once. Any file can also be looked at byte by byte.
- **At your own risk:** a notice before the first use has to be accepted.
- **Deleting asks twice.** The second time, **A** keeps the files. There is no trash.
- **What belongs to the system can't be changed:** Atmosphère (the folders of mods and cheats are yours), Hekate, the emuMMC, Nintendo's folders, the start files, and swiiSU with its apps and settings. Every change asks `source/guard.cpp` for every single file. The console's memory is only read.
- Nothing is replaced: when a name is taken, the newcomer gets a number.

## syncSU
Keeps folders the same on the console, a PC and a server. The other side runs [Syncthing](https://syncthing.net) 1.x or 2.x. **System > syncSU**; the steps are in `docs/README.md`.
- **Finding each other:** devices announce themselves on the network. *Search harder* asks every address for networks that hide them. An address, an ID, a page for the phone and a code to scan do the rest. A server somewhere else is found by its address, or by its ID over Syncthing's public lookup (not tried on a console yet). Relays are not used.
- **Three ways:** both directions, only send, only receive. Folders that belong to the console, such as the album, are only sent.
- **Several devices** can share one folder, so a server can stand between the PC and the console.
- **Nothing gets lost:** what others replace or delete waits in `/backup/syncsu` for 30 days; two changes that did not know of each other stay as two files; a power cut in the middle is put right at the next start; if the folder, or more than half of it, is suddenly gone, it asks before anything is deleted elsewhere.
- **Only while it is open.** The console stays awake as long as something is on its way.
- **Protected:** TLS 1.3, and each device is known by its key. Strangers get no further than the greeting. This console's key, devices and folders are in `/switch/syncsu`, with a second copy in `/backup/syncsu/.keep`.
- It speaks the Block Exchange Protocol of Syncthing by itself (`apps/syncsu/bep.cpp`), over wolfSSL, which `tools/get_wolfssl.sh` fetches. The tests run against the real program when `SWU_SYNCTHING` names it: `quality/sync_check.py`.

## cheatSU
Cheats for the game that is open. Start a game, load your save, press **HOME**, then **X** on it > *Cheats* (or **System > cheatSU**). **Only for games played alone and offline.** Save in the game first.
- The first time, it gets the cheats of this game by itself from [switch-cheats-db](https://github.com/HamletDuFromage/switch-cheats-db); it receives the game's title ID. All credits go to the authors of the cheats.
- Cheats for your exact version are used as they are. Otherwise the cheats of other versions, online and on the card, are moved to yours: pointers by finding the distance where most of them lead somewhere, program changes only when the original instructions are known and stand in exactly one place. That is a good guess, not a promise.
- New cheats are always **off**. **A** turns one on or off, **-** turns all off, **X** looks for more. What is on is remembered.
- **Y**, *Make one yourself*, works without internet. Money, items, points: type the number, let it change, type the new one. Health, energy, time: say whether it went up or down (needs up to 1.8 GB on the SD card for a short time).
- Cheats are saved in Atmosphere's own format in `/atmosphere/contents/<title id>/cheats`.

## boostSU
Overclock on and off. **System > boostSU**, or the *Boost* tile on Home, where **A** changes the mode.
| Mode | On the dock | Handheld |
|---|---|---|
| Off | Nintendo's speeds | Nintendo's speeds |
| Boost | 1785 / 921 / 1600 MHz | 1581 / 460 / 1600 MHz (614 for graphics on newer models), 1785 / 768 / 1600 while charging |
| Battery saver | 816 / 384 / 1331 MHz | 816 / 230 / 1065 MHz |

- A small background part in `/atmosphere/contents/00FF0000B0057C10` sets the speeds, only while a game or emulator is open. With Boost off it isn't running at all, and after a restart it is off unless you choose *After a restart*.
- **It stops by itself** when the chip is at 78 °C for five seconds or at 84 °C once, the battery is at 15% or the console reports too little power, a game or app crashes, the speed isn't accepted five times, or the temperature or the SD card can't be read. The normal speeds come back first; then swiiSU explains why, as soon as you are on Home.
- **Games:** each one can always, or never, use Boost (**X** on a game > *Boost*, or *Games* in boostSU). Those that need it carry a bolt, and swiiSU asks before they open. How steady a game runs with Boost is a rough guide from what people report.
- TICO's GameCube and Wii emulator raises the speed by itself; *watched by Boost* then only looks after the console.
- sys-clk also sets speeds, so boostSU asks to turn it off. The way speeds are set follows sys-clk, by the RetroNX team ("beer-ware" license).
- Every overclock is at your own risk.

## Hekate pictures
`python3 tools/make_boot_art.py <folder>` draws the menu icons, the background and the boot screens in swiiSU's look. They go to `/bootloader/res`; the install kit has them ready.
Two more pictures of the pack are hidden inside `/atmosphere/package3`. `python3 tools/boot_pictures.py <package3> <new package3>` replaces only those two, keeps every size as it was, and unpacks the result the way the console's kernel does.

## Activity Logbook
A spiral notebook about what you play, in the spirit of the Nintendo 3DS's Activity Log. Open it in System, in Homebrew, or with a second **A** on the *Top played* tile; the first **A** shows the five in detail.
- **Right page:** every game, emulated game and app you opened, with its place and how many times (*12x*). **Y** sorts by time, by times opened or by last played.
- **Left page:** icon, name, description, play time, times played, average, first and last day, and a diagram by **day, week or year** (**L / R**). Left and right turn to earlier and later periods.
- **X** sets the numbers of one item to zero, after two questions. swiiSU then counts from zero everywhere. Nintendo's system offers no way to change its own log, so the total on Nintendo's profile page stays as it was. To undo a reset, delete its line in `/config/swiisu/activity-reset.txt`.
- Switch games come from the console's own log, so their past is there from the start. Emulated games and apps are counted from version 0.13.0 on; hours from before stay in the total, without days in the diagram.

- **+** changes the colors of the cover, the pages, the accent and the two bookmarks. **B** closes the book. When you open it, it fades in from white, lies closed for a second and then opens.

## tico-nect
[TICO](https://github.com/ticohq/tico) is a separate emulation launcher by ticohq. Its emulators can start games right from swiiSU. **System > tico-nect** (also a step of the setup guide) downloads them from the project's own GitHub pages; nothing of TICO is inside this kit.
1. Choose your consoles. Those you have games for are already selected.
2. **Download and install.** Each emulator is 10 to 60 MB and is checked before it is put in `/tico/modules`.
3. Play. A console without a RetroArch core uses the new emulator by itself; for the others, press **X** on a game > *Choose emulator*.

| It adds | It leaves alone |
|---|---|
| Emulators for the consoles you chose | swiiSU's theme, icons, sounds and Home |
| Consoles: 3DS, Wii, PS2, Virtual Boy, WonderSwan, 32X, SG-1000, Atari 2600, MSX, ColecoVision, NAOMI | TICO's own theme, sound packs and console packs |
| Games in `/tico/roms/<console>` and covers in `/tico/assets/covers` | Your saves, settings and games |
| TICO itself, if you want it | RetroArch |

- These emulators need full memory: choose a game under **System > App memory** first.
- **BIOS files** are yours to add, in `/tico/system/<emulator>`. PlayStation and PlayStation 2 need one.
- **3DS, GameCube, Wii and PS2 are heavy** for a console that is not overclocked.
- **Saves:** start one game from TICO itself first. From then on swiiSU and TICO use the same saves. Before that, games started here keep theirs in `/tico/saves/<console>`.
- Leaving a game through the emulator's own menu opens TICO, if it is installed. **HOME** always comes back to swiiSU.
- *Your emulators* updates or removes them.

## swiiSU UPDATER
**swiiSU and its apps** come from the releases of this project, straight from its public page. No key is needed. Every file on the card is compared with the newest release, only what differs is downloaded, and nothing is replaced before everything has arrived and was checked. *Put the previous version back* undoes it, and an update that was cut short is finished at the next start.

For other homebrew it compares the homebrew on the card with the newest release on each project's own GitHub page, checks the download, and installs it. Your settings and switched-off modules stay as they are. *Put the previous version back* undoes an update. When a project has a new owner it asks first.
Atmosphere itself is only shown: its files are in use while the console runs, so the app that manages your pack (CNX Updater or AIO Switch Updater) is opened for it.

## Controllers
With a PlayStation controller, every button in swiiSU and its apps shows as on that controller: ○ is A, × is B, △ is X, □ is Y, and L1 to R3, Options and Create (or Share) for the rest. In color for PlayStation 4, in one color for PlayStation 5, like the real ones. **Settings > Controllers > Button pictures** says what was found and who told it; if it is wrong, choose the pictures yourself there.

**Settings > Controllers > Controllers** (or the Controllers tile) is swiiSU's own page for them: **Pair a new controller** searches for 40 seconds, the list shows player, connection and battery. **A** on a controller shakes it, gives it another player number, disconnects it or opens **Change the buttons**. There every button gets another job; after saving, swiiSU asks if the buttons still work and puts the old ones back after 15 seconds without an answer. Joy-Con are changed on Nintendo's screen.

**Amiibo** (**Settings > System**): look at one, change its name, restore it, erase a game's data or its owner. Only the first owner of a new amiibo is still set on Nintendo's screen.

### What still opens a screen of Nintendo
| Screen | Why |
|---|---|
| Mii editor | swiiSU has no Mii editor of its own yet |
| New software for Joy-Con and Pro Controller | Only Nintendo's own program may write it safely |
| Buttons of Joy-Con, holding one Joy-Con sideways, first owner of an amiibo | Not in swiiSU yet |
| Nintendo account, friends, eShop, parental controls | Need Nintendo's servers or its PIN |

DualSense, DualShock 4 and Xbox One/Elite 2 controllers work over Bluetooth through [MissionControl](https://github.com/ndeadly/MissionControl). **System > Controllers** shows whether it is on and how to pair.

## Music
**System > Music** has two built-in tracks, the volume, and **Off**, which stops it completely. The volume of the **menu sounds** is separate, in Quick settings (**+**).

**From the PC:** choose *Choose a file on the PC…*. An address appears; open it in any browser on a PC or phone in the same network, pick an MP3 (up to 60 MB), and it plays in a loop right away. The five newest stay in the list; a sixth takes the place of the oldest. The address works only while that screen is open.

*Choose from the custom folder…* lists the music in `/custom`. Files in `/config/swiisu/music` show up by name as well. If one has *iiSU* in its name, it is used until you choose another.

## Start it as an app
Without turning on the HOME Menu: hold **R** while opening any installed game, then pick swiiSU in the Homebrew Menu. Opening it through the Album gives it too little memory.

## Console icons
**System > Console icons** (also offered in the setup guide) downloads iiSU's Starter Pack from their GitHub page, 24 MB, and keeps only what your consoles need, about 5 MB in `/config/swiisu/platforms`. Without internet, put `iiSU_StarterPack.zip` (version 1.2.0) in `/config/swiisu` and use the same menu. The icons switch between light and dark with the theme.

## Home
Pages of 7 x 3 spaces, empty until you fill them.
- **A** on an empty space adds something. **Hold A** on a tile to pick it up, then move it; **B** puts it back. With a finger: press, hold and drag.
- **Undo** and **redo** appear beside the bottom-left menu after a change, for five seconds and up to three steps: touch them, or press the **left** and **right stick**.
- One new page can be made at a time, and only while another icon stays on the page before it.
- **X** > *Resize and adjust* sets width and height separately, and the picture. **Fit the picture** shows a frame with the exact shape of the tile: drag the picture, pinch it, or use the stick, with **ZR** closer and **ZL** farther. **L / R** or the slider turn it between -90 and 90 degrees, **X** and **-** mirror it, and **Y** starts over. The cover, wide picture, logo and sound clip are here too.
- **X** on the **clock** changes its style (digital, hands, minimal, split flaps, words), 12 or 24 hours, seconds, date, colors and size. From two spaces high, the clock stands upright.
- While the page in view has a clock, battery or Wi-Fi tile, the same item disappears from the top right. On other pages it stays.
- **Text** tiles hold up to six lines. **X** on one changes each line's words, size, typeface (eight), weight, slant, underline, color, side and place, and the color of the tile, also see-through.
- **Custom** tiles come from `/custom` on the card: `.png`, `.jpg`, `.webp`, `.bmp`, moving `.gif` (up to 1024 x 1024 and 4 MB), and music as `.mp3`, `.ogg` or `.wav`. **A** on a song plays it once and brings the usual music back; **A** again stops it, and **Y** makes it repeat. **X** > *Replace the picture* or *Replace the song* puts another file in the same place.
- **Descriptions:** in the carousel, **X** > *Edit description*. It shows right below the name; leave it empty to get the original back.
- Sharp covers and wide pictures for Switch games arrive by themselves when there is internet (api.nlib.cc, no account; it receives the games' title IDs). Turn this off in Appearance > *HD Switch pictures*.
- The tile of the most recent game shows one large picture, with a reflection passing over it every 9 seconds.
- **ZL / ZR** changes page, **L / R** changes tab, **B** opens All apps.
- Starting a game fades the screen to the theme's color, like the console does. Going to Home shrinks the game into its tile; going back fades into the game's last picture.
- **Tabs:** Home, Switch, Homebrew (emulated consoles first, then apps), Collections, Achievements, System.
- In the **Switch** tab, games come first from A to Z, then homemade titles. If one is in the wrong part: **X** > *Sorted as*.
- The last tile in **Collections** makes a new one and lets you fill it. Inside a collection, *Edit the games in this collection* stands below the list. When the last row isn't full, its items grow wider until it is; **X** > *Fill the last row* turns that off for one collection. **Right stick** changes the layout of this tab only: grid, carousel or list.
- Recently played shows Switch and emulated games only.
- A **collection** with more than one game shows their covers one after the other, in random order: each drifts a little and fades into the next. *Resize and adjust* can remove the background behind its name.
- In **System**, hold **A** (or **X** > *Move*) on an option to put it somewhere else. *Quick settings* is not listed there; it can stand on Home as a *System tool*.
- **Pictures** on tiles can be .jpg, .png or .gif; a GIF moves. Behind see-through parts lies the color of the screen. *Resize and adjust* > **Filter** blurs a picture or turns it into large pixels, and **Amount** says how much. Files from `/custom` are chosen from a list with a preview beside it.
- The **Wi-Fi** tile opens swiiSU's own **Internet** window, the same as **Settings > Internet > Choose a network**. **Search for networks nearby** is the first line (**Y** does the same), and networks appear while it searches. **A** on a new network asks for the password with swiiSU's keyboard; on a saved one it connects, changes the password, forgets it, or opens **Address, DNS and proxy**. Hidden networks and airplane mode are there too. A password that did not work is not kept, and passwords are never written to the card. If the search finds nothing, the first line says why, and `/config/swiisu/diagnostics.txt` on the card keeps the console's answers, without names or passwords.
- **Editing a collection** has two parts, changed with **L / R**: *Choose* adds and removes games, *Order* moves them (**A** picks one up, **A** puts it down; a finger can hold and drag). A collection opened from Home looks and works the same as in the Collections tab.
- **Text tiles** can use the typeface *Lemon Milk* by Marsnev, free for use without profit. Choose it and press **Get Lemon Milk**: swiiSU fetches it from its maker's page into `/custom/fonts`. Your own pictures go in `/config/swiisu/pictures`.
- The **keyboard** is swiiSU's own: finger, or **A** type, **B** delete, **Y** space, **ZL** shift, **ZR** symbols and accents, **L / R** cursor, **+** done, **X** cancel. The key left of Space (or **-**) changes the language: English, Portuguese, Japanese, Korean, and signs from the 90s and 2000s such as ★ and ♪. In Japanese, *変換* turns kana into kanji; in Korean, letters join into syllables by themselves.
- **Find a cover** in the X menu searches by name, without an account: libretro for emulated games, the Homebrew App Store for apps, and Wikipedia. **Y** tries another name. Covers that clearly match arrive by themselves.
- Special tiles: recently played, recent games list, top played (by hours), achievements, collections, picture, custom, text, clock, battery, Wi-Fi.

## Save transfer
**System > Save transfer.** Works between the original system (sysMMC) and emuMMC on the same console.
A running system can only reach its own saves, so copies meet on the SD card:
1. Start custom firmware on the side that has the save. Open swiiSU > Save transfer > **Y** *Copy all to SD*, or pick one game.
2. Restart into the other side, open swiiSU there, and choose **X** *Bring in*.

A save brought into sysMMC is the same one the original firmware uses. The original firmware itself cannot run swiiSU.
- Every copy is checked after it is made. Before a save is replaced, a safety copy is kept (listed as *Undo*). If writing fails, the previous save is put back.
- Only game saves are handled, never system data. Close the game completely first. The game must be installed on the side you bring the save into.
- **Running custom firmware on sysMMC while online can get a console banned.** Use airplane mode there, and keep a NAND backup.
- Copies are in `/backup/swiisu/saves`, which packs leave alone.

## Artwork, sound and achievements
**X** on a game > *Adjust* (on Home: *Resize and adjust*) sets its cover, wide picture, logo and sound clip. **System > Download artwork** fills in what is missing.
- Box art for emulated games comes from the libretro thumbnails and needs no account; file names should follow the usual No-Intro / Redump names.
- **iiDB**, iiSU's own artwork database, gives iiSU-style icons, wide pictures, logos, console art and sound clips. Get your free key on your profile at iisu.network. If it isn't sure which game you have, it asks you: X on the game > *Adjust*.
- Wide pictures, logos and Switch games can also come from SteamGridDB with a free key. Achievements need a free RetroAchievements account and its web API key.
- Enter them in **System > Online accounts**, or in `/config/swiisu/accounts.ini` (`iidb_key=`, `steamgriddb_key=`, `retroachievements_user=`, `retroachievements_key=`). They are stored as plain text on the SD card, so don't share that file.
- Sound clips: `.mp3`, `.ogg` or `.wav` in `/config/swiisu/sounds`; the first 20 seconds are used.
- Play time for homebrew and emulators is an estimate: the time between opening an app from swiiSU and coming back.

## Achievements for Switch games
RetroAchievements has no Switch games, so **Achievements > Switch games** has two sources:
- **swiiSU's own goals**, for every game and for the whole library: opening it, coming back, and hours played. They come from the console's play log, so the past counts too. Nothing to install.
- **[Greeny](https://github.com/JhondyDario/Greeny)**, a separate project by JhondyDario, unlocks achievements *inside* some games while you play. It is optional and not part of the kit: it adds a part that runs in the background, only supports the games on its list, and is best installed when a game of yours is on it. If it is on the card, its achievements show up here. swiiSU only reads its files.

## In place of the Homebrew Menu
**System > Homebrew Menu > Turn on.** swiiSU takes the place of the Homebrew Menu (`/hbmenu.nro`), so opening homebrew opens swiiSU, and closing an app or emulator comes back to it. Your current menu is first copied to `/config/swiisu/hbmenu-original.nro` and checked.

To go back to normal, any one of these works:
- **System > Homebrew Menu > Turn off and go back to normal.**
- Hold **L** while swiiSU opens to start the original menu instead, just that once.
- On a PC, copy `/config/swiisu/hbmenu-original.nro` over `/hbmenu.nro`.

It does not touch Nintendo's HOME Menu, the console's memory or any Atmosphere setting. The HOME button still opens the normal HOME Menu.
After updating, put the new file at `/switch/swiisu/swiisu.nro` and open it once; the installed copy updates itself.

## Look and speed
Quick settings (**+**) has **Theme** (*Light*, *Dark*, or *3dee*, which follows the menus of the Nintendo 3DS: white glossy panels, a glowing blue cursor and speech bubbles for names) and **Background** (color only, shapes, game art). Appearance has the rest.
**Carousel**: the game's wide picture or cover fills the right side and fades into the color of your theme on the left. In Collections, the covers inside follow each other, pale and without moving.
**Haptic feedback** (Quick settings, 0 to 3) is the small shake when you type, press **A** or move a tile.
**Effects: Automatic** removes shadows and drifting if the console can't keep up. Lightest setup: Background *Color only* and Effects *Light*.
Ready-made copies of covers and backgrounds are kept in `/config/swiisu/cache`. They are made quietly in the background after the first start or a new download, so nothing has to be prepared when you reach a game (System > Download artwork > *Clear prepared pictures* removes them).
Handheld draws at 720p, the dock at up to 1080p. When nothing moves, swiiSU draws at half rate, or about once a second with *Color only* and *Light*.

## Folders on the SD card
| What | Where |
|---|---|
| Homebrew | `/switch` |
| Your own game backups | `/roms/<system>`, such as `/roms/snes`, `/roms/gba`, `/roms/psx` |
| RetroArch cores | `/retroarch/cores` |
| Covers | `/roms/<system>/media/covers`, or an ES-DE `downloaded_media` folder in `/ES-DE` |
| Your own icons (used first) | `/config/swiisu/art/<system id>/<file name>.png` |
| Pictures, GIFs and music for Home | `/custom` |
| Play log of emulated games and apps, and resets | `/config/swiisu/activity.txt`, `activity-reset.txt` |
| Pictures and tile banners for Home (older place) | `/config/swiisu/pictures` |
| Names and descriptions | ES-DE `gamelist.xml` |
| Settings | `/config/swiisu/swiisu.cfg` |

System ids and accepted folder names are in `source/library.cpp`.

## PC preview from source
`cmake -B build-pc && cmake --build build-pc && ./build-pc/swiisu` (SDL2, SDL2_ttf, SDL2_image, libcurl).
`tools/make_demo.py` rebuilds the invented demo library.

## If something goes wrong on the console
After a crash, swiiSU opens once without pictures (safe start). After two in a row it opens the original Homebrew Menu instead. Holding **L** while it starts always does that too.

Send `/config/swiisu/log.txt` (and `log-previous.txt`). They show each start step and how smooth every screen was, with no names, keys or games. If the menu has to stop because of an error, it keeps that log as `log-crash.txt` and starts again by itself; an open game stays open, and **HOME** goes back to the menu. The same happens if it doesn't respond for 45 seconds. After a crash, also send the newest file in `/atmosphere/crash_reports`.

## Error log
`quality/ERRORS.md` lists every mistake made so far, its cause and the rule that prevents it; `quality/errors.json` is the source. `python3 quality/check.py` runs one test for each, without internet. Nothing is delivered unless all pass. Start there when continuing this project in a new chat.

## How it is built
| File | Job |
|---|---|
| `source/main.cpp` | Interface |
| `source/library.cpp` | Finding games and apps, saved choices |
| `source/art.cpp` | Loading covers in the background |
| `source/pack.cpp` | Reading the Starter Pack zip |
| `source/gfx.cpp` | Drawing |
| `source/platform_switch.cpp` | Everything that talks to the console |
| `source/screens.inl` | Carousel, cards, saves, media, achievements, setup |
| `source/tiles.inl` | Fitting pictures, text, custom files, top played |
| `source/activity.cpp` | Play log and resets |
| `source/milestones.inl` | Goals for Switch games, reading Greeny |
| `source/dee.hpp` | The 3dee theme |
| `source/tico.cpp`, `unzip.cpp` | TICO's emulators, and unpacking with little memory |
| `source/users.inl` | Users, pictures for them, and the clock tile |
| `source/keys.hpp`, `typing.hpp` | The keyboard and its languages |
| `source/receive.cpp` | Receiving a song from the PC |
| `source/saves.cpp` | Copying and checking saves |
| `source/online.cpp`, `net.cpp` | iiDB, other artwork and RetroAchievements |
| `source/clip.cpp` | Sound clips |
| `source/platform_pc.cpp` | PC stand-in |
| `source/kit.hpp` | The shared look of the five apps |
| `apps/cheatsu`, `apps/updates`, `apps/flipsu`, `apps/logbook`, `apps/tico`, `apps/boost`, `apps/filesu`, `apps/syncsu` | cheatSU, Updates, flipSU, Activity Logbook, tico-nect, boostSU, fileSU and syncSU (`make APP=cheatsu` and so on) |

## Build it again
Uploading `swiiSU-source.zip` to the GitHub repository starts the build by itself (`.github/workflows/make-nro.yml`); the result is `swiiSU-sd-card.zip` under Releases. With devkitPro installed, `make` works too. `tools/make_kit.py` puts the install kit together, and `tools/make_guide.py` turns this file into the offline guide.

## Credits and use
swiiSU is a fan project without profit or commercial use. Anyone may download it, change it and build something better for themselves on it; please keep the credits, and keep the license of every part. Everyone whose work is in it, or made it possible, is in **[CREDITS.md](docs/CREDITS.md)** and on the console under **Settings > System > Credits**. The list lives in `romfs/credits.txt`; `tools/make_credits.py` writes the document from it. Nothing is added to swiiSU without its line there.
