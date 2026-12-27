// Compiled once for each CPU level on its own, see CMakeLists.txt. It doesn't use the precompiled header, because
// linking that would pass on the level the build was configured for.
#include "PlatformDefinition.h"

#include "CpuLevelChecks.h"
