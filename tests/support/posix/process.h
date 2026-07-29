#pragma once

#include <unistd.h>

inline int _getpid()
{
    return static_cast<int>(::getpid());
}
