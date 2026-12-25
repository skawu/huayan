#pragma once

#include <cstdio>
#include <cstdlib>
#if defined(__MINGW32__)
#include <process.h>
#endif

// Only for offscreen test processes, after all assertions have completed.
// MinGW 15.1's C99 _Exit wrapper can reference unavailable UCRT imports.
// The Windows CRT _exit has the same no-static-destruction/exit-code contract.
[[noreturn]] inline void hyExitTestProcess(int status)
{
    std::fflush(stdout);
    std::fflush(stderr);
#if defined(__MINGW32__)
    ::_exit(status);
#else
    std::_Exit(status);
#endif
}
