# OpenBF2: Battlefield 2 on iPhone and iPad

This branch (`ios-port`) builds the OpenBF2 reconstruction of Battlefield 2 1.50 as an
iOS/iPadOS app, **OpenBF2**. It is a fork of [kr4uzi/OpenBF2](https://github.com/kr4uzi/OpenBF2)
(branch `main`), which is a fork of [B2BF/OpenBF2](https://github.com/B2BF/OpenBF2). The engine,
its Metal renderer and the SDL3 host are theirs; this folder and a few `BF2_IOS_CLIENT` /
`TARGET_OS_IPHONE` arms, each marked `[CHOSEN, not recovered]`, are the port. GPL-3.0, like the
project.

The app holds **none of the game's files**. You need your own Battlefield 2 1.50 and copy it
onto your device yourself.

## How it is put together

- **Window and input:** the Linux client's SDL3 host (`Code/BF2/Platform/Linux/SDLHost.cpp`), with
  iOS arms: the window is always full screen, the renderer draws into the port's own Metal view
  (`IosMetalView.mm`), and Command-period is Esc (iPad keyboards have no Esc key).
- **Renderer:** the Mac client's Direct3D 9 → Metal backend (`Code/BF2/Platform/Gfx/Metal`). GPUs
  without BC texture formats (the iPad Pro 10.5's A10X) get the game's DXT textures decoded to
  RGBA8 at upload (`BcDecode.cpp`). `BF2_IOS_DECODE_BC=1` forces that on other devices.
- **Shaders:** compiled on the device while a level loads, as on the Mac: vkd3d-shader and
  MojoShader built for iOS by `build-nativefx.sh`, then Metal.
- **Sound:** OpenAL Soft, built for iOS and linked in (`IosOpenAL.cpp`); it counts as BF2's
  "System OpenAL" provider. Its own errors go to `Documents/openal-log.txt`. The audio session
(Playback) is set up at launch, and OpenAL Soft is resumed after iOS interrupts it
(`IosAudioSession.mm`).
- **Bots:** BF2's AI library is built for iOS and packed as `Frameworks/aidll.framework`, which
  the engine's library loader opens on iOS.
- **Game scripts:** the vendored Python 2.3.4, linked in. Its standard library comes from your
  game folder's `pylib-2.3.4.zip`, or, without one, from the app's own copy: `ios/build.sh` zips
  it from the CPython 2.3.4 sources in the repo (the same files as the game's zip) and ships
  Python's licence beside it. BF2's own scripts (`python/`, `mods/bf2/python`) stay with your files.
- **Files:** the game folder is `Documents/Battlefield 2` and the working folder. iOS disks are
  case-sensitive, so the Linux client's case-insensitive file lookup is on. Profiles and the
  shader cache live in the app's `Library/Application Support/OpenBF2`.

## Controls

- **Keyboard and mouse:** as on the PC. Without an Esc key, **Command-period** is Esc.
- **Controller** (`IosPad.cpp`): the first controller works as BF2's keyboard and mouse, so it
  follows your key bindings and works in every vehicle.
  - In battle: left stick moves (W/A/S/D), right stick looks, **RT** fires, **LT** zooms / alt
    fire, **A** jump, **B** crouch, **X** reload, **Y** enter/exit, **LB** commo rose (Q), **RB**
    toggle weapon (F), left stick click sprint, right stick click prone, D-pad up/down previous/
    next weapon, D-pad left/right seat 1/2 (F1/F2), **View** scoreboard, **Menu** Esc.
  - Menus, spawn and map screens: left stick moves a pointer, **A** clicks (twice quickly:
    double-click, e.g. to add a map in Create Game), **B** right-clicks, right stick scrolls,
    D-pad arrow keys, **Menu** Esc.
  - `pad.lookSpeed`, `pad.pointerSpeed` and `pad.invertLook` in `OpenBF2-options.txt` tune it.

## Typing

Typing, with autocorrect and iPadOS's suggestion bar, comes on only while the game takes text: a
menu text box has the focus (reported by gameswf's edit text), or the console, the chat or a
squad name is open (`Game/Main/BF2.cpp`). Otherwise, with a keyboard attached, typing stays on
without suggestions so the keys arrive; without a keyboard it is off, so no on-screen keyboard
comes up.

## Resolution and refresh rate

The video options list 800×600, 1024×768, the screen's size in points (an iPad Pro 10.5:
1112×834, the default for a new profile) and its full pixels (2224×1668), each at 60 Hz and at
the screen's highest rate (120 Hz on ProMotion screens). The chosen rate is the frame cap: frames
are presented at most that often (`MetalBridge.mm`, `setPresentRate`).

## Start-up options and the log

An iOS app gets no command line. The game's arguments come from `Documents/OpenBF2-options.txt`
(written with the defaults on the first start; edit it in the Files app). Everything the game
prints goes to `Documents/openbf2-log.txt`; the previous run's log is kept as
`openbf2-log-previous.txt`.

## Copying the game

Into the app's Documents folder (Files app: On My iPad → OpenBF2), as `Battlefield 2`, with at
least `python/` and `mods/bf2/` (the `*_client.zip` and `*_server.zip` archives,
`Settings`, `Localization`, `AI`, `python` and the levels you want). The movies can stay out to
save room; the booster archives can't, because `ClientArchives.con` mounts them.

## Building

GitHub Actions builds the IPA on a Mac runner (`.github/workflows/ios.yml`, which runs
`ios/build.sh`). Install it with Feather or another sideloading app.

## Status: 0.3.0

The main menu, the mouse and keyboard and loading a level work (0.1.1). 0.2.0 adds sound
(OpenAL Soft's default output) and the controller; 0.2.1 the AI library (bots) and sound fixes; with 0.2.2 single player plays with bots, sound,
music and the controller. 0.3.0: 120 Hz modes, double-clicks on the controller, suggestions only while
typing, new profiles at the screen's size in points.
Not yet in it: movies,
online play, touch controls, the mod switch (iOS apps cannot restart themselves).
