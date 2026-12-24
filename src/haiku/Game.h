// The C game core (src/core) for the C++ front end. Include it after the
// system headers: the core's headers define macros such as NORMAL and POLICE.
#ifndef GAME_H
#define GAME_H

extern "C" {
#include "external.h"
#include "PalmForm.h"
#include "UiHooks.h"
}

// The core's min/max macros would break the C++ library
#undef min
#undef max

#endif
