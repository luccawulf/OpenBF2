// [CHOSEN, not recovered] iOS port (ios/README.md): the app's audio session (IosAudioSession.mm).
#pragma once

namespace openbf2ios {

// Sets up and starts the audio session and resumes OpenAL Soft after iOS interrupts it. Called
// once at launch, before the game opens its sound device.
void startAudioSession();

} // namespace openbf2ios
