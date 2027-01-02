#pragma once
// A second copy of everything the user made, where the updaters of packs leave it alone.
// The CNX Updater (since 3.3.1) cleans the SD card before it installs: it empties /config completely and takes /atmosphere/contents/0100000000001000 away, without showing either in
// its list. What lies in /switch/<app> and /backup stays. So the settings folder is only the place to work in, and nothing may exist there alone.
namespace keep {
int bring();                     // the settings folder was emptied: everything comes back. How many files, 0: nothing was missing
void mirror(bool quick = false); // quick: only the small files at the top, for the moment of leaving
void one(const char* file);      // this file changed or is gone, and the console may restart any moment: the second copy follows at once
void stop();                     // a copy that is still running ends after its current file
}
