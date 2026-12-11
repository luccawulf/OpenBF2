// [CHOSEN, not recovered] iOS port: see IosLaunch.h.
#include "IosLaunch.h"
#include "IosPad.h"

#include <SDL3/SDL.h>

#include <sys/stat.h>
#include <sys/sysctl.h>
#include <unistd.h>

#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#ifndef OPENBF2_VERSION
#define OPENBF2_VERSION "dev"
#endif
#ifndef OPENBF2_BUILD
#define OPENBF2_BUILD "0"
#endif

namespace openbf2ios {
namespace {

const char* const kOptionsFile = "OpenBF2-options.txt";
const char* const kGameFolder = "Battlefield 2";
const char* const kLogFile = "openbf2-log.txt";

// Written to Documents the first time; the player can edit it in the Files app.
const char* const kDefaultOptions =
    "# OpenBF2's start-up options: the usual Battlefield 2 command line, any number on a\n"
    "# line. Lines starting with # are ignored.\n"
    "#\n"
    "# The game's files go into Documents/Battlefield 2 (Files app: On My iPad, OpenBF2):\n"
    "# your Battlefield 2 1.50 folder, at least mods/bf2 and python.\n"
    "+modPath mods/bf2\n"
    "+fullscreen 1\n"
    "# Skips the intro movies (the Movies folder can stay off the device).\n"
    "+restart 1\n"
    "# The controller (ios/README.md): look and pointer speed, 1 = normal; invertLook 1 turns\n"
    "# looking up and down around.\n"
    "pad.lookSpeed 1\n"
    "pad.pointerSpeed 1\n"
    "pad.invertLook 0\n"
    "# Diagnostics (remove the # to use one): every sound the game starts, in the log.\n"
    "# env BF2_SOUND_TRACE 1\n"
    "# More examples (remove the # to use one):\n"
    "# +playerName <your profile>\n";

std::string g_documents;
std::string g_pylib = "pylib-2.3.4.zip";
std::vector<std::string> g_arguments;
std::vector<char*> g_argv;

std::string documentsFolder()
{
    const char* home = std::getenv("HOME");
    return std::string(home && *home ? home : ".") + "/Documents";
}

bool isDirectory(const std::string& path)
{
    struct stat info;
    return stat(path.c_str(), &info) == 0 && S_ISDIR(info.st_mode);
}

bool isFile(const std::string& path)
{
    struct stat info;
    return stat(path.c_str(), &info) == 0 && S_ISREG(info.st_mode);
}

// One line's arguments: split at spaces, except inside double quotes.
void splitLine(const std::string& line, std::vector<std::string>& out)
{
    std::string current;
    bool quoted = false, any = false;
    for (const char c : line) {
        if (c == '"') {
            quoted = !quoted;
            any = true;
        } else if ((c == ' ' || c == '\t') && !quoted) {
            if (any) out.push_back(current);
            current.clear();
            any = false;
        } else if (c != '\r') {
            current += c;
            any = true;
        }
    }
    if (any) out.push_back(current);
}

std::string sysctlText(const char* name)
{
    char buffer[128] = {};
    size_t size = sizeof(buffer) - 1;
    return sysctlbyname(name, buffer, &size, nullptr, 0) == 0 ? std::string(buffer) : std::string("?");
}

// Everything the game prints goes to Documents/openbf2-log.txt; the last run's log is kept as
// openbf2-log-previous.txt, so a test that ends in another launch keeps the one that went wrong.
void openLog()
{
    const std::string log = g_documents + "/" + kLogFile;
    const std::string previous = g_documents + "/openbf2-log-previous.txt";
    if (isFile(log)) std::rename(log.c_str(), previous.c_str());
    // Both streams append, so neither writes over what the other wrote.
    if (FILE* fresh = std::fopen(log.c_str(), "w")) std::fclose(fresh);
    if (std::freopen(log.c_str(), "a", stdout)) std::setvbuf(stdout, nullptr, _IOLBF, 0);
    if (std::freopen(log.c_str(), "a", stderr)) std::setvbuf(stderr, nullptr, _IONBF, 0);
}

void printLaunchInfo(const std::string& optionsPath, bool wroteDefaults)
{
    uint64_t memory = 0;
    size_t size = sizeof(memory);
    sysctlbyname("hw.memsize", &memory, &size, nullptr, 0);
    const std::time_t now = std::time(nullptr);
    char stamp[64] = {};
    std::strftime(stamp, sizeof(stamp), "%Y-%m-%d %H:%M:%S", std::localtime(&now));
    std::printf("OpenBF2 iOS %s (build %s), %s\n", OPENBF2_VERSION, OPENBF2_BUILD, stamp);
    std::printf("device: %s, iOS %s, %.1f GB memory\n", sysctlText("hw.machine").c_str(),
                sysctlText("kern.osproductversion").c_str(), static_cast<double>(memory) / (1024.0 * 1024.0 * 1024.0));
    std::printf("options: %s%s\n", optionsPath.c_str(), wroteDefaults ? " (written with the defaults)" : "");
    std::printf("arguments:");
    for (std::size_t i = 1; i < g_arguments.size(); ++i) std::printf(" %s", g_arguments[i].c_str());
    std::printf("\n");
    std::fflush(stdout);
}

} // namespace

bool prepareLaunch(int& argc, char**& argv)
{
    g_documents = documentsFolder();
    mkdir(g_documents.c_str(), 0755);
    openLog();

    // OpenAL Soft's own errors and warnings, for the sound tests (Documents/openal-log.txt).
    const std::string openalLog = g_documents + "/openal-log.txt";
    setenv("ALSOFT_LOGLEVEL", "2", 0);
    setenv("ALSOFT_LOGFILE", openalLog.c_str(), 0);

    const std::string optionsPath = g_documents + "/" + kOptionsFile;
    bool wroteDefaults = false;
    if (!isFile(optionsPath)) {
        std::ofstream(optionsPath) << kDefaultOptions;
        wroteDefaults = true;
    }
    std::string text;
    {
        std::ifstream in(optionsPath);
        std::stringstream all;
        all << in.rdbuf();
        text = all.str();
    }
    if (text.empty()) text = kDefaultOptions;

    g_arguments = {argc > 0 && argv[0] ? argv[0] : "OpenBF2"};
    std::istringstream lines(text);
    std::string line;
    while (std::getline(lines, line)) {
        const std::size_t first = line.find_first_not_of(" \t\r");
        if (first == std::string::npos || line[first] == '#') continue;
        if (line.compare(first, 4, "env ") == 0) {
            // A diagnostic switch for the engine, set before it starts: env NAME VALUE.
            std::vector<std::string> words;
            splitLine(line, words);
            if (words.size() >= 3) {
                setenv(words[1].c_str(), words[2].c_str(), 1);
                std::printf("environment: %s=%s\n", words[1].c_str(), words[2].c_str());
            }
            continue;
        }
        if (line.compare(first, 4, "pad.") == 0) {
            // The controller's settings (ios/IosPad.h), not game arguments.
            std::vector<std::string> words;
            splitLine(line, words);
            if (words.size() >= 2) {
                const float value = std::strtof(words[1].c_str(), nullptr);
                PadSettings& pad = padSettings();
                if (words[0] == "pad.lookSpeed" && value > 0) pad.lookSpeed = value;
                else if (words[0] == "pad.pointerSpeed" && value > 0) pad.pointerSpeed = value;
                else if (words[0] == "pad.invertLook") pad.invertLook = value != 0;
            }
            continue;
        }
        splitLine(line, g_arguments);
    }
    printLaunchInfo(optionsPath, wroteDefaults);

    // The game folder is the working folder: all game data and the files the game writes beside
    // it (Client.lock, RendDX9Rebuilt.log, mods/*/settings) resolve against it. Profiles and the
    // shader cache go to Library/Application Support/OpenBF2 inside the app (HOME).
    const std::string game = g_documents + "/" + kGameFolder;
    if (!isDirectory(game + "/mods/bf2")) {
        const std::string message = "Battlefield 2's files are not there yet.\n\n"
            "Copy your Battlefield 2 folder (version 1.50) into this app's Documents folder "
            "(Files app: On My iPad, OpenBF2), so that this folder exists:\n\n" + game + "/mods/bf2\n\n"
            "It needs at least mods/bf2 and python. Then open the app again. "
            "The start-up options are in " + kOptionsFile + ".";
        std::fprintf(stderr, "openbf2: %s\n", message.c_str());
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, "OpenBF2", message.c_str(), nullptr);
        return false;
    }
    if (chdir(game.c_str()) != 0) {
        std::fprintf(stderr, "openbf2: cannot enter %s: %s\n", game.c_str(), std::strerror(errno));
        return false;
    }
    // Python's standard library: the game folder's pylib-2.3.4.zip, or else the app's own copy,
    // built from the CPython 2.3.4 sources (ios/build.sh).
    if (!isFile(g_pylib)) {
        const char* base = SDL_GetBasePath();
        const std::string bundled = std::string(base ? base : "") + "python/pylib-2.3.4.zip";
        if (isFile(bundled)) g_pylib = bundled;
    }
    std::printf("Python library: %s\n", g_pylib == "pylib-2.3.4.zip" ? "the game folder's pylib-2.3.4.zip"
                                                                     : g_pylib.c_str());
    std::fflush(stdout);
    for (const char* needed : {"python/bf2/__init__.py", "mods/bf2/Objects_client.zip",
                               "mods/bf2/Common_client.zip", "mods/bf2/Menu_client.zip", "mods/bf2/Fonts_client.zip"}) {
        if (!isFile(needed)) std::fprintf(stderr, "openbf2: missing in the game folder: %s\n", needed);
    }
    std::fflush(stderr);

    g_argv.clear();
    for (std::string& argument : g_arguments) g_argv.push_back(&argument[0]);
    g_argv.push_back(nullptr);
    argc = static_cast<int>(g_arguments.size());
    argv = g_argv.data();
    return true;
}

} // namespace openbf2ios

const char* openbf2iosPylibPath()
{
    return openbf2ios::g_pylib.c_str();
}
