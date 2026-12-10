// [CHOSEN, not recovered] iOS port (ios/README.md): iOS has no terminal and no ncurses, so the
// POSIX status monitor (Game/Main/StatusMonitorImpl/posix.cpp) is left out of the iOS client.
// The status monitor belongs to the dedicated server: BF2Engine creates it only when isDedicated(),
// which the iOS client never is. Reaching this is a port defect, reported and stopped.
#include "Game/Main/StatusMonitorImpl.h"

#include <cstdio>
#include <cstdlib>

namespace dice {
namespace hfe {

StatusMonitorImpl* StatusMonitorImpl::createInstance()
{
    std::fprintf(stderr, "[FRONTIER] dice::hfe::StatusMonitorImpl::createInstance reached: the iOS client has no terminal status monitor\n");
    std::fflush(stderr);
    std::abort();
}

} // namespace hfe
} // namespace dice
