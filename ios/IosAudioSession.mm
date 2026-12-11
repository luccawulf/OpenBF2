// [CHOSEN, not recovered] iOS port (ios/README.md): the app's audio session, and OpenAL Soft
// brought back after iOS interrupts it. Built with ARC.
//
// OpenAL Soft's iOS output (a RemoteIO audio unit) stops when iOS interrupts the app's audio (a
// call, Siri, another app, the system taking the session) and does not start again by itself:
// sources keep "playing" but nothing is mixed (0.3.0 device test). Here the session is set up and
// activated before the game opens its device, the device is paused at an interruption's start and
// resumed at its end, on a route change and when the app comes back to the front.
#include "IosAudioSession.h"

#define AL_LIBTYPE_STATIC
#define AL_ALEXT_PROTOTYPES
#include <AL/alc.h>
#include <AL/alext.h>

#import <AVFoundation/AVFoundation.h>
#import <UIKit/UIKit.h>

#include <cstdio>

namespace openbf2ios {
namespace {

ALCdevice* currentDevice()
{
    ALCcontext* context = alcGetCurrentContext();
    return context ? alcGetContextsDevice(context) : nullptr;
}

void activate(const char* why)
{
    NSError* error = nil;
    AVAudioSession* session = AVAudioSession.sharedInstance;
    if (![session setActive:YES error:&error])
        std::fprintf(stderr, "[iOS sound] %s: the audio session would not start (%s)\n", why,
                     error.localizedDescription.UTF8String);
}

void resume(const char* why)
{
    activate(why);
    ALCdevice* device = currentDevice();
    if (device && alcIsExtensionPresent(device, "ALC_SOFT_pause_device"))
        alcDeviceResumeSOFT(device);
    std::fprintf(stderr, "[iOS sound] %s: sound resumed%s\n", why, device ? "" : " (no device yet)");
}

} // namespace

void startAudioSession()
{
    @autoreleasepool {
        AVAudioSession* session = AVAudioSession.sharedInstance;
        NSError* error = nil;
        // A game's sound: plays with the silent switch on, and other apps' audio stops while it
        // plays, as with the default category, which is chosen explicitly here.
        if (![session setCategory:AVAudioSessionCategoryPlayback mode:AVAudioSessionModeDefault options:0 error:&error])
            std::fprintf(stderr, "[iOS sound] audio session category refused (%s)\n", error.localizedDescription.UTF8String);
        activate("start");

        NSNotificationCenter* center = NSNotificationCenter.defaultCenter;
        [center addObserverForName:AVAudioSessionInterruptionNotification object:session queue:NSOperationQueue.mainQueue
            usingBlock:^(NSNotification* note) {
                const NSUInteger type = [note.userInfo[AVAudioSessionInterruptionTypeKey] unsignedIntegerValue];
                if (type == AVAudioSessionInterruptionTypeBegan) {
                    std::fprintf(stderr, "[iOS sound] interrupted by the system\n");
                    if (ALCdevice* device = currentDevice())
                        if (alcIsExtensionPresent(device, "ALC_SOFT_pause_device")) alcDevicePauseSOFT(device);
                } else {
                    resume("interruption over");
                }
            }];
        [center addObserverForName:AVAudioSessionRouteChangeNotification object:session queue:NSOperationQueue.mainQueue
            usingBlock:^(NSNotification* note) {
                const NSUInteger reason = [note.userInfo[AVAudioSessionRouteChangeReasonKey] unsignedIntegerValue];
                std::fprintf(stderr, "[iOS sound] output changed (reason %lu)\n", (unsigned long)reason);
                if (reason == AVAudioSessionRouteChangeReasonNewDeviceAvailable ||
                    reason == AVAudioSessionRouteChangeReasonOldDeviceUnavailable)
                    resume("output change");
            }];
        [center addObserverForName:AVAudioSessionMediaServicesWereResetNotification object:session
            queue:NSOperationQueue.mainQueue usingBlock:^(NSNotification*) {
                std::fprintf(stderr, "[iOS sound] the system's media services restarted\n");
                resume("media services reset");
            }];
        [center addObserverForName:UIApplicationDidBecomeActiveNotification object:nil queue:NSOperationQueue.mainQueue
            usingBlock:^(NSNotification*) { resume("back in front"); }];
        std::fprintf(stderr, "[iOS sound] audio session ready (%s)\n", session.category.UTF8String);
    }
}

} // namespace openbf2ios
