// [CHOSEN, not recovered] OpenBF2's start-up on iOS/iPadOS (ios/README.md).
//
// An iOS app gets no command line and no terminal. The game's arguments come from
// Documents/OpenBF2-options.txt (written with the defaults the first time), the game folder
// (Documents/Battlefield 2) becomes the working folder, as the Mac setup app's launch contract
// asks (docs/macos-write-paths.md), and stdout/stderr go to Documents/openbf2-log.txt.
#pragma once

namespace openbf2ios {

// Replaces argc/argv with the program's name and the options file's arguments, sends the
// output to the log file, enters the game folder and checks that the game's files are there.
// False (after telling the player what is missing) when the game can't start.
bool prepareLaunch(int& argc, char**& argv);

} // namespace openbf2ios
