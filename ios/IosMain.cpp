// [CHOSEN, not recovered] OpenBF2's entry point on iOS/iPadOS (ios/README.md). SDL_main.h turns
// main() below into SDL_main and supplies the real main(), which starts UIKit and then calls it on
// the main thread. The engine's own client entry (Game/Main/BF2.cpp) is openbf2EngineMain there.
#include <SDL3/SDL_main.h>

#include "IosAudioSession.h"
#include "IosLaunch.h"

int openbf2EngineMain(int argc, const char** argv); // Game/Main/BF2.cpp

int main(int argc, char* argv[])
{
    if (!openbf2ios::prepareLaunch(argc, argv))
        return 1;
    openbf2ios::startAudioSession();
    return openbf2EngineMain(argc, const_cast<const char**>(argv));
}
