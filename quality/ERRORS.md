# swiiSU error log

Made from `errors.json`. Before every delivery: `python3 quality/check.py`. Nothing is delivered unless everything passes.

## Decisions that always hold
- Everything in the project is in English: the app, documents and tests. No translations.
- Keep the bottom menu from version 0.2: colored line icons, white pill with a gradient ring, plain L and R text.
- The selection glides to the next item in about a tenth of a second and never lags behind the buttons. It doesn't rotate.
- The light theme is the default. Dark uses the same layout.
- It must run well on a Switch 1 without overclock: no live blur, no heavy effects.
- It must be the front end of the console itself: a replacement for the HOME Menu, like a super theme. Replacing only the Homebrew Menu is not enough, and must never be described as if it were the real thing.
- The user chooses features before they are applied.
- The name is swiiSU, in capitals SWIISU, since Beta 1.6. Before that it was SwitchU. The GitHub repository is public.
- Game pictures and iiSU's icons are downloaded by the app, never included in delivered files.
- Deliveries: an app to test on the PC, and the source for GitHub.
- The README starts with a complete installation guide that works without internet and after formatting the card. It is updated with every version, and a copy is on the card and in the install kit.
- Launching a game looks like the console's own: the screen fades to the color of the theme, then the game starts.
- flipSU may stand in the list of recent games, but never takes the Recently played tile.
- The drawing app is called flipSU. It is flat and simple, without drop shadows.
- Boot files: the user wants the tested new package3 put in place with each version (asked for 0.12.0). The original is always kept on the card and in the kit, and the reply says how to put it back.
- The apps are called flipSU ("Flipnote-based homebrew"), boostSU, cheatSU ("Cheat Engine for Nintendo Switch Games, based on swiiSU."), Activity Logbook, tico-nect and swiiSU UPDATER.
- X menus go from the shortest to the longest choice; Close it is always first while the game is open.
- Never open a screen of Nintendo for something swiiSU can do itself.
- The guide holds the complete installation, from an empty card to the finished console.
- Every screen of Nintendo gets a counterpart in swiiSU. Nintendo's own stays reachable as the last line, for what is still missing.
- A fan project without profit, free as a base for others. Everything used, by the user or by Claude, is credited to its maker in romfs/credits.txt.
- It must work on the firmware in use and on every later one. With each new firmware the system part is looked at before the console is updated.
- A freshly formatted console with a fresh Atmosphere can install it without errors: the published files hold everything it needs.
- Whoever uses an older version can always update to the newest one, also across a change of names, and can go back.
- App icons are simple: one sign and the name in the project's own typeface, drawn by tools/make_tool_icons.py.
- The pages on GitHub state the minimum versions: firmware 23.0.1 and Atmosphere 1.12.2, and for every newer firmware the Atmosphere it needs.
- Nobody has to turn the HOME Menu on again after an update. A version must be enough for a complete update, also for whoever still uses the old name.
- Everything the user sets stays until the user no longer wants it. No update of swiiSU, of a pack or of Atmosphere may take it away.
- Drawings are kept in /custom/flipSU, a folder that other apps leave alone.
- fileSU reads, renames, moves, copies and deletes. Parts of the system can only be looked at and copied. Deleting asks twice, and before the first use a notice has to be accepted: every change is at the user's own risk.

## Errors and risks
| No. | Version | What happened | Cause | Rule |
|---|---|---|---|---|
| E01 | 0.4 | Large tiles vanished for a moment | Rounding pushed the picture coordinates slightly out of range, and SDL dropped the whole shape. | Always keep the coordinates between 0 and 1. |
| E02 | 0.5 | A menu used memory that was already freed | The menu was rebuilt while its own function was still running. | Copy the function before calling it. |
| E03 | 0.5 | Bulk save transfer could use someone else's save | Copies were used by date, without looking at whose they were. | The same user's save always comes first. |
| E04 | 0.5 | A failed save write must not lose the previous save | Known risk: the card or the system can fail halfway through. | Safety copy before, check after, and roll back if anything fails. |
| E05 | 0.4 | Drew at 1080p in handheld mode | The dock's resolution was always used. | 720p in handheld. Up to 1080p only on the dock. |
| E06 | 0.6 | An SD card failure emptied the library | An incomplete read was accepted as if it were the whole library. | If reading fails, or the card is missing, the app opens, keeps the old library and tries again. |
| E07 | 0.6 | Dots on small i letters vanished | Automatic font hinting merged the dot with the letter. | Keep hinting off and check every size in use. |
| E08 | 0.6 | Names cut off on the System tab | The new font is wider than the old one. | Names use up to two lines and never end in dots. |
| E09 | 0.6 | Text hard to read over game art | The layer over the art was too weak: in light with dark covers and, found later by this test, in dark with light covers. | At least 4.5 to 1 contrast behind the game's name, in both themes. |
| E10 | 0.6 | The iiDB key may only go to iiDB | Known risk: the pictures are on another address. | Never send the key when downloading pictures. |
| E11 | 0.6 | Damaged Starter Pack zip | Known risk: a download can stop halfway. | Check every file in the zip and refuse damaged ones. |
| E12 | 0.6 | Renaming the project must not lose settings | The folders changed from Mare to another name. | Bring along the old folder, settings and paths. |
| E13 | 0.4 | The bottom menu was replaced against the user's wish | The icons were redone in iiSU's style, but the previous ones were better. | The bottom menu must match the approved picture. |
| E14 | 0.3 | The selection glided and rotated | An invented animation, unlike iiSU. | The selection jumps at once, with a still gradient. |
| E15 | 0.6 | The icon generator broke | Two functions with the same name in one file. | Run the whole generator and compare with the current icons. |
| E16 | 0.6 | Settings lost when closing right after a change | Known risk: they are now written in the background. | Finish writing before closing or opening a game. |
| E17 | 0.6 | Delivered files containing things they shouldn't | Known risk: keys and other people's pictures sit close to the project files. | The zips never contain accounts, iiSU's icons or real game covers. |
| E18 | 0.6 | A new feature making the app heavier | Version 0.5 painted more per frame than 0.4. | Fixed limits for painting and processing per frame, with 6000 games. |
| E19 | 0.6 | Old name showing in the app | The project used to be called Mare. | No text in the app shows the old name. |
| E20 | 0.6 | Code that only works on the PC | Known risk: the Switch version uses another library. | Check all code against the Switch library before delivering. |
| E21 | 0.6 | Opened from another folder, the app had no text or icons | Fonts were looked for in the folder the app was called from, not beside the app. | Look beside the app. If something is missing, say so instead of opening incomplete. |
| E22 | 0.6 | A test was approved with an incomplete picture | The tests ran without fonts and icons, and nobody looked at the approved picture. | Check that the reference picture is complete, and look at it before approving. |
| E23 | 0.6.1 | Project files written in Portuguese | The language of the chat was mistaken for the language of the project. | Chat in the user's language. Everything in the project stays in English. |
| E24 | 0.6.1 | The source on GitHub built nothing | It had to be extracted before uploading. The user uploaded the closed zip, so no build started. Extracted, its 172 files would also pass the website's limit of 100 at a time. | One zip is all the user uploads. The build unpacks it by itself. |
| E25 | 0.6.3 | A crash on the console with nothing to go on | Known risk: until 0.6.2 the app left no trace of what it was doing. | Every start step and the smoothness of each screen go to log.txt, without private details. |
| E26 | 0.6.3 | Crash when showing the first game cover on the console | The console's old picture library (SDL2_image 2.0.4) jumps to a random address when saving a JPEG fails. The PC has a newer one, so it never showed up there. Also, the icon size reported by the system was trusted. | Prepared pictures are written with our own code. Sizes from the system are always checked against the buffer. |
| E27 | 0.6.3 | Stuck in a crash loop as the Homebrew Menu | The same cover was loaded again at every start, and nothing noticed the crashes. | After one crash the app opens without pictures. After two in a row, the original Homebrew Menu opens instead. |
| E28 | 0.7.0 | The HOME Menu fails to open and the console is stuck | Risk: as the HOME Menu, a failure at the start would repeat forever, with no other menu to go to. | Starts are counted before anything can fail. The first failure opens without pictures, the third removes only our file and restarts with Nintendo's menu. Holding L and R while the console starts does the same. |
| E29 | 0.7.0 | Turning the HOME Menu on or off damages themes or other files | Risk: NXThemes and other mods keep files in the same folder. | Only exefs.nsp is ever added or removed. A different one is kept beside it and comes back afterwards. |
| E30 | 0.6.4 | Blurry or badly framed pictures on large tiles | The console's own icons are 256 pixels wide, and prepared pictures stopped at 512. | Each tile asks for as many pixels as it shows. Sharp covers and wide pictures come from the internet, without an account, and never replace the user's own. |
| E31 | 0.7.0 | Music that keeps playing or skips | Risk: long songs, damaged files, and sound still open while a game starts. | Songs are read little by little and loop without a gap. A damaged file is silence. Off means nothing is read or played. |
| E32 | 0.7.0 | A suspended game is lost without asking | Risk: only one game can be open, so opening another closes the first. | Opening another game asks first. Opening the same one goes back to it. |
| E33 | 0.7.0 | Menus with a longer text, such as Download artwork, made the console stutter | The text was measured again for every row in every frame, and the whole screen behind the menu was painted again too. On the PC nobody notices. | Measured text is remembered. While a menu is open, the screen behind it is one kept picture. |
| E34 | 0.7.1 | Returning to a game hides the animation or loses the game | Risk: the system part brings the game forward the moment it is asked. | The game is asked to come forward only after its picture fills the screen. Without a picture of the game, a plain fade is used. |
| E35 | 0.7.0 | Games without a cover, and no way to add one without an account | Covers were only found when the file name matched exactly. | Names are compared by their words. A cover is placed by itself only on a clear match, never a different number of the same series. Everything else is offered by name. |
| E36 | 0.8.0 | A game could freeze after going to HOME | The system part opened the menu before the console had handed over the screen | The menu is opened only after ChangeIntoForeground, and the game comes back only after the menu has closed. The build uses the patched system part |
| E37 | 0.8.0 | Going to HOME and back was slow, and the growing tile was a flat color | A long zoom that used a picture which was not loaded yet | Only short movements between the game and the menu, a quarter of a second at most, and never with a picture that is not loaded |
| E38 | 0.8.0 | The cheat engine must not invent or damage anything | New in 0.8 | Found on a made-up game: numbers, hidden values, permanent cheats, moved cheats. A failed step keeps the last list |
| E39 | 0.8.0 | An update could leave homebrew half installed | New in 0.8 | Check the contents, write everything next to the old files, swap, and roll back on any failure. Settings, switched-off modules and Atmosphere stay untouched. A new owner needs a yes |
| E40 | 0.8.0 | Tools must work beside a suspended game | New in 0.8 | Cheats opens from the game without closing it. No file in apps/ is called main.cpp: the build would skip it |
| E41 | 0.9.0 | Going back to a game came out of nowhere | Only the way to the menu had a movement | The same movement both ways: the last picture grows out of the tile. It is drawn plainly near full size, where rounded drawing left a hole |
| E42 | 0.9.0 | Apps showed up as recently played | Everything that was opened counted | Recently played shows Switch games and emulated games only |
| E43 | 0.9.0 | Making cheats took too long | Every cheat had to be found by hand | Online cheats for the exact version first, then other versions moved to it. New cheats are always off, and the file stays within the limits of Atmosphere |
| E44 | 0.9.0 | Hekate pictures must be readable by Hekate | New in 0.9 | 32 bits, bottom-up, 54 byte header, exact sizes, boot screens turned on their side |
| E45 | 0.10.0 | The console froze on a black screen when HOME was pressed while a game started | Two locks of the system part were taken in opposite orders by two threads, which then waited for each other forever | One order for all locks, no slow work while holding them, and HOME within 1.5 s of a start is done afterwards |
| E46 | 0.10.0 | The screen flashed when going back to a game | The game only got the screen after the menu was completely gone | The game takes its place behind the menu before the menu closes |
| E47 | 0.10.0 | A moved icon ended up many pages away | Every step over the edge made another page | One new page at a time, and only when at least one icon that is not being held stays on the page before |
| E48 | 0.10.0 | A change on Home could not be taken back | New in 0.10 | Undo, then redo, up to three steps, offered for five seconds without moving the other menus |
| E49 | 0.10.0 | The user in the corner could not be used | It was only a picture | Touch it, or go up from the top row |
| E50 | 0.10.0 | An emulated game opened over a suspended game | Only Switch games asked | Every kind of game asks and closes the one before. In the X menu, "Close it" comes first and does not ask again |
| E51 | 0.10.0 | Flipnote must never lose a drawing | New in 0.10 | Damaged files are refused without a crash, drawings are saved while working and on the way out |
| E52 | 0.10.0 | How to install was forgotten between uses | The README began with how to build | The installation comes first, in the README and in an offline page |
| E53 | 0.10.0 | Pictures of the pack still showed while starting | They are inside package3, compressed | Only the two pictures change, checksums are renewed and unpacking is tried before writing |
| E54 | 0.11.0 | The console stopped while starting with our package3 | The packed picture used runs that overlap their own source. The kernel copies upwards, our own check copied downwards and saw nothing wrong | No overlapping runs, exactly the sizes of the original, and a check that copies like the kernel. Tried with the kernel's own function before delivery |
| E55 | 0.11.0 | A PSP game crashed the console | RetroArch ran with the small memory of an applet; the PSP emulator needs that of a real game | Heavy consoles ask once which game lends its memory, and never start without it |
| E56 | 0.11.0 | A drawing could not be put on Home | New in 0.11 | GIFs from flipSU are listed under Picture and play at their own speed; damaged files are harmless |
| E57 | 0.11.0 | Nintendo's keyboard looked out of place | It is a system screen and cannot be themed from here | Our own keyboard everywhere: finger or buttons, with accents |
| E58 | 0.11.0 | Collections were plain, with the name cut off | They borrowed one still picture and one line | The covers of the collection pass slowly from right to left under a pale veil, and names get two lines at every size |
| E59 | 0.11.0 | flipSU had heavy shadows, and layers were hard to work with | It used the launcher's look | Flat and simple, with layer buttons at the bottom left |
| E60 | 0.12.0 | The names of earlier versions stayed behind | The project was renamed twice | Settings, folders and apps move over by themselves; an old app goes only once the new one is there; the old name appears nowhere else |
| E61 | 0.12.0 | Changing the user name froze the console | Nintendo's user screen crashed inside its own applet (playerSelect, 2003-0008) when opened from another HOME Menu | Users are handled on our own screens with the account service; pictures are plain JPEG under 128 KB; removing asks twice |
| E62 | 0.12.0 | Descriptions could not be changed, and the X menu had no order | New in 0.12 | Descriptions sit right below the name and are edited in the carousel; menus go from short to long |
| E63 | 0.12.0 | The time, battery and Wi-Fi were shown twice | The tiles and the top right did not know of each other | What has a tile on Home is hidden at the top right; the clock has styles of its own |
| E64 | 0.12.0 | Music could only be added by taking the card out | New in 0.12 | A page on the home network takes MP3 files only, with a code in its address; five songs stay, the oldest goes first |
| E65 | 0.12.0 | The keyboard knew only one language | New in 0.12 | Five keyboards, each complete, tested letter by letter; every key gives a small answer |
| E66 | 0.12.0 | flipSU's main menu ignored the finger | Touch anywhere in the hints meant Back | Hints are buttons, rows have three dots, holding works too; new files are Untitled with the time they were made |
| E67 | 0.12.0 | Lists did not show what was played most | New in 0.12 | Top played sorts by hours |
| E68 | 0.12.0 | The covers of a collection passed side by side | It was built as a strip | One cover at a time, drifting and fading into the next in random order; one game alone stays still |
| E69 | 0.13.0 | Moving to a game whose picture had not loaded froze and shut down the console | The graphics memory was full; refused pictures were used or given up for good, and a driver error ended in the error screen | Every refused picture frees memory, waits and comes back; nothing draws a missing one; a fatal error in HOME writes log-crash.txt and restarts only the menu |
| E70 | 0.13.0 | The backgrounds of some games never appeared | The first picture was decoded only on arrival, and one refusal marked it as missing | Every picture gets its ready copy in the background as soon as the library is known |
| E71 | 0.13.0 | The Quick settings could not be scrolled with a finger | Menus moved only with the focus | Every menu longer than the screen follows the finger and keeps rolling |
| E72 | 0.13.0 | Clock, battery and Wi-Fi stayed hidden at the top on every page | Any tile anywhere hid them | Only tiles on the page in view take them away; removing the tile brings them back |
| E73 | 0.13.0 | The Continue tile showed a small icon on top of the same picture | It was drawn like the smaller tiles | One large picture, with a reflection passing from left to right every 11 seconds |
| E74 | 0.13.0 | Placing a picture in its tile was guesswork | Three separate sliders | A frame with the exact shape of the tile; drag, pinch or stick, ZL and ZR |
| E75 | 0.13.0 | Text on Home could not be written or formatted | There was no such tile | Text tiles hold up to six lines, each with its own size, weight, color, side and underline |
| E76 | 0.13.0 | Own files had no simple place on the card | Pictures and music lived in folders of swiiSU | /custom is made on the first start and offered under Custom: pictures, GIFs and music |
| E77 | 0.13.0 | Collections were filed under Emulation | The tab grew out of the emulators | Emulated consoles stand among the homebrew; Collections have their own tab with a folder |
| E78 | 0.13.0 | A letter popped up above every touched key | It copied phone keyboards | A buzz is enough |
| E79 | 0.13.0 | Numbers in the Activity Logbook must be true, and go only after two questions | The console keeps its own play log and offers no way to change it | Reset stores the moment and the totals, and everything in swiiSU counts from there; never claim that Nintendo's own log was changed |
| E80 | 0.13.0 | My profile only listed games | It was a plain list | Player, hours and bio on the left, games on the right; a game opens its page in the logbook |
| E81 | 0.13.0 | The System page came up empty | A comment at the end of a line swallowed the statement behind it | No statement may stand behind a comment |
| E82 | 0.13.0 | Text must stay readable in every theme | A new theme changes every color | 3dee passes the same contrast check as light and dark, in the front end and in the apps |
| E83 | 0.13.0 | Switch games had no achievements | RetroAchievements covers no Switch games | Own goals from real play time; Greeny's files are only read, with its name and link in view |
| E84 | 0.14.0 | The screen went black during a download | The whole file was collected in memory; a failed request for more memory ended the menu from the wrong thread, without a word in the log. The console could also fall asleep meanwhile | Large downloads go straight to the SD card; whatever fails inside a task becomes a message; no automatic sleep while it runs; a watchdog writes down a freeze and restarts the menu |
| E85 | 0.14.0 | The split-flap clock only swapped its numbers, and tall clocks stayed wide | There was no moving flap, and the shape of the tile was ignored | The upper half falls over the middle and shows the new number on its back; from two spaces high, hours stand above minutes |
| E86 | 0.14.0 | Text lines had one typeface and could only move up | The menu grew row by row | Eight typefaces, italic, up and down; tiles written before keep their look |
| E87 | 0.14.0 | A picture on a tile could not be turned or mirrored | The frame only moved and scaled | Any angle from -90 to 90 degrees and both mirrors, and the tile never shows an empty corner |
| E88 | 0.14.0 | A song on a tile always repeated, and background music came only from the PC | Everything went through the looping background player | A tile plays once unless Y turns the loop on, then the usual music returns; the music menu also lists the custom folder |
| E89 | 0.14.0 | A collection could only be made from a game's menu | No entry in the Collections tab | The last tile makes a new one and opens the list to fill it |
| E90 | 0.14.0 | Homebrew stood between the Switch games | Everything was sorted by name alone | Games from A to Z, then homemade titles; the user can correct a title |
| E91 | 0.14.0 | The list in the logbook was small and the app closed abruptly | Rows ignored the lines of the paper | An item fills the space between two lines and leaves the next free; the book closes and fades out |
| E92 | 0.14.0 | A picture tile had to be removed to show another file | No such choice in its menu | Replace the picture keeps place and size |
| E93 | 0.14.0 | Emulators had to be found and copied by hand | swiiSU knew only RetroArch and single apps | tico-nect fetches them from the project itself, checks each file, and leaves theme, saves and settings alone; TICO is never bundled |
| E94 | Beta 1 | An overclock can harm the console when nobody watches it | Speeds stay up when a game crashes, the battery runs low or the chip gets hot | One background part both sets the speeds and watches: normal speeds first, then the reason; never above sys-clk's limits; it only runs while Boost is on |
| E95 | Beta 1 | Boost could stop, or be needed, without the user knowing | Only the background part knew | swiiSU explains every automatic stop once, turns Boost off, and asks before a game that needs it |
| E96 | Beta 1 | swiiSU could only be updated by taking the card out | The updater knew only other projects | It compares every file with the newest release, checks all downloads before replacing anything, finishes what was cut short, and never sends the key anywhere but GitHub |
| E97 | Beta 1 | The X button at the bottom of the logbook did nothing under a finger | The same touch opened the menu and closed it again | A touch that opened a menu on an own screen never lands on that menu |
| E98 | Beta 1 | Light stuck out of the round ends in the 3dee theme | A low strip can't be as round as the shape under it | Strips of light start where the curve allows it |
| E99 | Beta 1 | A collection could only be changed game by game | No way to its list from inside, and one layout for all tabs | The last tile inside edits it; the Collections tab has its own grid, carousel or list |
| E100 | Beta 1 | The profile had one look | Fixed circle and hours | Points, picture shape and one link, made from the user name alone |
| E101 | Beta 1 | An app of ours could be forgotten in a build, on Home or in an update | Names stand in several places | One test compares them all |
| E102 | Beta 1.1 | The updater stopped halfway: GitHub answers only 60 questions an hour without a key | Every file of an update counted as a question to GitHub's API | Updates come from the public download page; the API and a key are only the second way |
| E103 | Beta 1.1 | swiiSU closed by itself: GAVE UP, 214 of 294 MB in use | An allocation failed on the picture thread, and nothing caught it | Memory is kept aside and given back when an allocation fails; a picture that doesn't fit waits and is asked for again |
| E104 | Beta 1.2 | Settings of the console were missing, and the Wi-Fi tile only opened the side menu | swiiSU replaces the menu that holds Nintendo's settings | System > Settings changes them directly; the tile opens the list of networks |
| E105 | Beta 1.2 | See-through pictures and logos had something behind them | The first color of a GIF was painted even when it was invisible, and app icons are JPEGs | The color of the screen lies behind them; our logos are drawn from PNGs without a tile |
| E106 | Beta 1.2 | Collections left holes in the last row | Every tile had the same width | The last row fills the width, with a switch for each collection |
| E107 | Beta 1.2 | A GIF as a user picture stood still | The console only stores still pictures of users | swiiSU remembers the file and plays it |
| E108 | Beta 1.2 | STUCK for 20 seconds after closed normally | Going back to a game puts it in front at once, and the menu then waited for the graphics while cleaning up | Everything is saved first, then the menu ends without cleaning up the graphics, and a watcher ends it after four seconds |
| E109 | Beta 1.3 | Buttons were always named as on a Nintendo controller | Names were written into every text and hint | Texts write {A}; one place knows how the controller in hand names and draws it |
| E110 | Beta 1.3 | A collection looked different from Home, and its games had a fixed order | The look depended on the tab, not on what was open | One look for a collection wherever it was opened; Edit has a part for the order |
| E111 | Beta 1.3 | Filters had one strength, and a user picture always took the same part | Fixed values | An amount for filters and a tool that shows the picture in all three shapes |
| E112 | Beta 1.4 | PlayStation controllers still showed Nintendo's buttons on the console | Only one list was asked who made the controller, and when that call failed nothing said so | Ask several places, write the answer to the log, and give the user a setting |
| E113 | Beta 1.4 | A white band stood in the middle of the Collections tab | The fade started where a wide picture was already showing on its left | The color of the theme covers everything left of the fade, the same as for games |
| E114 | Beta 1.4 | Choosing Wi-Fi left swiiSU for Nintendo's screen | There was no page of our own | Search, connect and forget in swiiSU; the screen never waits for the network; a wrong password is not kept |
| E115 | Beta 1.5 | The Wi-Fi search found nothing and said nothing | One command was asked once, half a second after the search began, and an unreadable answer looked like no networks | Ask every command again and again while searching; show a search line with its result or the reason; keep the console's answers in diagnostics.txt |
| E116 | Beta 1.5 | The controller in use was still not recognized, and no trace was left | Only the first player was asked, by Bluetooth address, and the log of that start was gone after two more | Ask for the controller touched last; use its missing serial number and MissionControl's folders when addresses don't match; show on screen who told what |
| E117 | Beta 1.5 | Pairing, button layout, amiibo and DNS left for Nintendo's screens | swiiSU only opened those screens | Own pages; a layout that locks the user out undoes itself after 15 seconds |
| E118 | Beta 1.5 | The picture of a collection faded out on the left and changed at its own pace | Made like the pages of games | The whole cover on the whole screen, read from the same clock as the tile |
| E119 | Beta 1.5 | Work of others was used without naming all of them | Credits were written by hand in several places | One list for the console and GitHub; a check compares it with what the source really uses |
| E120 | Beta 1.6 | The HOME Menu would not start on firmware 23.6.0 | The system part was built with a library that knows firmware up to 23.5.0 and ends itself on anything newer, before swiiSU's own way back to Nintendo's menu is running | Build the system part with the library of the newest Atmosphere, and never end because a firmware is newer than the library. Look at this with every new firmware, before the console is updated |
| E121 | Beta 1.6 | A new name could have locked out everybody on Beta 1.5 | Its updater refuses the whole list of files when a single one lies in a folder it does not know | Every release keeps update.json with the old folders beside swiisu.json with the new ones. The new version moves everything on its first start, and putting the old version back also brings the old names back |
| E122 | Beta 1.6 | The guide left out a console without games | It said to hold R while opening a game, and a formatted console has none | Every step of the guide is followed on an empty card with plain Atmosphere before a release |
| E123 | Beta 1.6 | After an update, the way back to Nintendo's menu would have done nothing | The part in use was only recognized when it had the size of the newest one. Beta 1.6 is the first public version that brings a new part, so turning off, L and R and the three failed starts would all have been skipped | Our part is recognized in every version by size and SHA-256, kept in home-part.txt. The first start after an update or after going back puts the right one in use. Every new part must be known to the version after it |
| E124 | Beta 1.7 | The update of a pack erased the user's Home, pictures, drawings and keys | The CNX Updater (4.2.4, since 3.3.1) cleans the SD card before it installs: it empties /config completely, without showing it in its list, and everything of swiiSU lay there alone | Nothing of the user exists only in /config. A second copy lies in /switch/swiisu/.keep, the small files also in /backup/swiisu, copies of game saves in /backup/swiisu/saves. An emptied folder is noticed by the missing keep.txt and filled again before anything else happens |
| E125 | Beta 1.7 | After the update of a pack the console no longer started with swiiSU | The same updater deletes /atmosphere/contents/0100000000001000, where the HOME Menu lies, all boot2.flag files, and brings its own hbmenu.nro | What the user turned on stays on until the user turns it off: HOME Menu, Homebrew Menu and Boost at the start are noted and put back. Only when the file alone is gone, or the firmware is another one, swiiSU asks first |
| E126 | Beta 1.7 | The console crashed when HOME was pressed after leaving swiiSU or tico-nect | The network was opened and never closed. Under the Homebrew Menu all apps share one process, so several unclosed clients piled up in the console's network service, which stopped with 2162-0002 and took the console along. That this was the cause follows from the order in the logs, there is no proof inside Nintendo's service | Close everything that was opened before leaving, in every app. Never hand the loader a file that is not there: it ends the console with 2347-0003 |
| E127 | Beta 1.7 | A new installation never offered the HOME Menu | The setup guide ended with the Homebrew Menu. Who set swiiSU up again after the update of a pack believed it was complete, and the console kept starting with Nintendo's menu | The last step of the guide turns the HOME Menu on and offers the restart |
| E128 | Beta 1.5 | swiiSU crashed when a Switch game was opened | The screen is painted once into a kept picture. The graphics memory was full, SDL does not report that, and drawing into such a picture ends the app | Every picture to draw into is made in one place that asks the driver whether it got memory. Without it the screen is painted the plain way |
| E129 | Beta 1.8 | Everything drawn in flipSU was lost with the settings folder | Drawings lay in /config/swiisu/flipnote, and a pack emptied /config | What the user makes lives in the user's own folder: /custom/flipSU. Earlier drawings move there by themselves, a file with the same name gets a number, and tiles follow |
| E130 | Beta 1.8 | A file browser could delete the system, or delete by accident | A new app that changes files | guard.cpp says what belongs to the system, and every change asks it for every single file, whatever the screen offers. Deleting asks twice, and the second time A keeps the files. Nothing is ever replaced: the newcomer gets a number. The memory of the console is only read. The notice has to be accepted before the first use |

## Adding an error
1. Write a test in `check.py` or `unit.cpp` that fails while the error is there.
2. Fix the error and see the test pass.
3. Add the entry to `errors.json`. An error without a test makes the check fail.
