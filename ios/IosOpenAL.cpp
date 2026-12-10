// [CHOSEN, not recovered] iOS port (ios/README.md): the game's OpenAL is OpenAL Soft, built for
// iOS by ios/build.sh and linked into the app. BF2Audio asks for its functions by name, as it does
// from the OpenAL32.dll/BF2OpenAL.dll it loads on Windows (Sound/SoundEngine/Win32System.cpp, iOS
// arm). OpenAL Soft's alcGetProcAddress with no device answers every AL and ALC entry point and
// its extensions; referencing it here also makes the linker keep the library.
#define AL_LIBTYPE_STATIC
#include <AL/alc.h>

void* openbf2iosOpenALSymbol(const char* name)
{
    return name ? alcGetProcAddress(nullptr, name) : nullptr;
}
