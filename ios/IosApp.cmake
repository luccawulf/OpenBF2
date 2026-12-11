# [CHOSEN, not recovered] The iOS/iPadOS app, OpenBF2 (ios/README.md): the bf2_client executable
# as OpenBF2.app. Included from CMakeLists.txt's client section when BF2_BUILD_IOS.
set(OPENBF2_VERSION "0.3.1" CACHE STRING "OpenBF2's version (CFBundleShortVersionString)")
set(OPENBF2_BUILD "7" CACHE STRING "OpenBF2's build number (CFBundleVersion)")
set(OPENBF2_IOS "${CMAKE_CURRENT_SOURCE_DIR}/ios")

target_sources(bf2_client PRIVATE
    "${OPENBF2_IOS}/IosMain.cpp"
    "${OPENBF2_IOS}/IosLaunch.cpp"
    "${OPENBF2_IOS}/IosMetalView.mm"
    "${OPENBF2_IOS}/IosOpenAL.cpp"
    "${OPENBF2_IOS}/IosAudioSession.mm"
    "${OPENBF2_IOS}/IosPad.cpp"
    "${OPENBF2_IOS}/StatusMonitorIos.cpp")
set_source_files_properties("${OPENBF2_IOS}/IosMetalView.mm" PROPERTIES COMPILE_OPTIONS "-fobjc-arc")
set_source_files_properties("${OPENBF2_IOS}/StatusMonitorIos.cpp" PROPERTIES
    INCLUDE_DIRECTORIES "${BF2_ROOT}")
target_include_directories(bf2_client PRIVATE "${OPENBF2_IOS}")
target_compile_definitions(bf2_client PRIVATE
    OPENBF2_VERSION="${OPENBF2_VERSION}" OPENBF2_BUILD="${OPENBF2_BUILD}")

# SDL3 (window, input, controllers) and OpenAL Soft (sound), both built for iOS by ios/build.sh.
set(OPENBF2_OPENAL_PREFIX "" CACHE PATH "OpenAL Soft for iOS (its install prefix)")
if(NOT EXISTS "${OPENBF2_OPENAL_PREFIX}/lib/libopenal.a")
    message(FATAL_ERROR "OpenAL Soft for iOS not found in OPENBF2_OPENAL_PREFIX "
        "(${OPENBF2_OPENAL_PREFIX}); ios/build.sh builds it")
endif()
set_source_files_properties("${OPENBF2_IOS}/IosOpenAL.cpp" PROPERTIES
    INCLUDE_DIRECTORIES "${OPENBF2_OPENAL_PREFIX}/include")
set_source_files_properties("${OPENBF2_IOS}/IosAudioSession.mm" PROPERTIES
    INCLUDE_DIRECTORIES "${OPENBF2_OPENAL_PREFIX}/include" COMPILE_OPTIONS "-fobjc-arc")
target_link_libraries(bf2_client PRIVATE SDL3::SDL3 "${OPENBF2_OPENAL_PREFIX}/lib/libopenal.a"
    iconv
    "-framework UIKit" "-framework QuartzCore" "-framework Metal" "-framework GameController"
    "-framework AudioToolbox" "-framework AVFoundation" "-framework CoreAudio"
    "-framework CoreFoundation" "-framework Foundation" "-framework ImageIO" "-framework CoreGraphics")

set_target_properties(bf2_client PROPERTIES
    OUTPUT_NAME OpenBF2
    MACOSX_BUNDLE TRUE
    MACOSX_BUNDLE_INFO_PLIST "${OPENBF2_IOS}/Info.plist.in"
    MACOSX_BUNDLE_GUI_IDENTIFIER org.openbf42.bf2
    MACOSX_BUNDLE_BUNDLE_NAME OpenBF2
    MACOSX_BUNDLE_SHORT_VERSION_STRING "${OPENBF2_VERSION}"
    MACOSX_BUNDLE_BUNDLE_VERSION "${OPENBF2_BUILD}"
    BUILD_RPATH "@executable_path/Frameworks"
    INSTALL_RPATH "@executable_path/Frameworks")

# The icons go into the app.
add_custom_command(TARGET bf2_client POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E copy
        "${OPENBF2_IOS}/icons/AppIcon60x60@2x.png"
        "${OPENBF2_IOS}/icons/AppIcon60x60@3x.png"
        "${OPENBF2_IOS}/icons/AppIcon76x76@2x~ipad.png"
        "${OPENBF2_IOS}/icons/AppIcon83.5x83.5@2x~ipad.png"
        "$<TARGET_BUNDLE_DIR:bf2_client>/"
    VERBATIM)
