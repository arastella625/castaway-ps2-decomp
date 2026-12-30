#include "game/simulator/core/Lot.h"

// The out-of-line copies of the two constructors that GameTime.cpp has inline.
GameTime::GameTime()
{
    mSeconds = 0;
}

GameTime::GameTime(const GameTime &other)
{
    mSeconds = other.mSeconds;
}
