#pragma once
#include "Board.h"

// Implemented by exactly one of TouchXpt2046.cpp / TouchCst820.cpp.
namespace board::detail {
void touchBegin();
bool touchRead(Point& p);  // true while touched; p untouched otherwise
}  // namespace board::detail
