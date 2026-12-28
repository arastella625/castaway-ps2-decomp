#include "game/simulator/core/Lot.h"

// Wii: core2 unity. GameTime counts seconds from the start of the year 2000 of a calendar
// with 12 months of 28 days (SetTime, GetTimeParts).
//
// Now inlines the default and copy constructors, so they are inline here. The game also has
// them out of line (0x1E3128, 0x1E3138, called from other files); this file doesn't emit
// those yet.
inline GameTime::GameTime()
{
    mSeconds = 0;
}

inline GameTime::GameTime(const GameTime &other)
{
    mSeconds = other.mSeconds;
}

GameTime::GameTime(const int &seconds)
{
    mSeconds = seconds;
}

void GameTime::SetTime(s16 year, s16 month, s16 day, s16 hour, s16 minute, s16 second)
{
    mSeconds = (year - 2000) * kSecondsPerYear + (month - 1) * kSecondsPerMonth
        + (day - 1) * kSecondsPerDay + hour * 3600 + minute * 60 + second;
}

void GameTime::AddTime(s16 years, s16 months, s16 days, s16 hours, s16 minutes, s16 seconds)
{
    mSeconds += years * kSecondsPerYear + months * kSecondsPerMonth + days * kSecondsPerDay
        + hours * 3600 + minutes * 60 + seconds;
}

void GameTime::GetTimeParts(s16 &year, s16 &month, s16 &day, s16 &hour, s16 &minute,
    s16 &second)
{
    int left = mSeconds;
    int part;

    part = left / kSecondsPerYear;
    year = part + 2000;
    left -= part * kSecondsPerYear;
    part = left / kSecondsPerMonth;
    month = part + 1;
    left -= part * kSecondsPerMonth;
    part = left / kSecondsPerDay;
    day = part + 1;
    left -= part * kSecondsPerDay;
    part = left / 3600;
    hour = part;
    left -= part * 3600;
    part = left / 60;
    minute = part;
    left -= part * 60;
    second = left;
}

int GameTime::GetDeltaSeconds(GameTime later)
{
    return later.mSeconds - mSeconds;
}

void GameTime::SetToCurrentTime()
{
    cSimulator *simulator = gSimulator;
    if (simulator) {
        mSeconds = (simulator->mGlobals[8] - 2000) * kSecondsPerYear
            + (simulator->mGlobals[7] - 1) * kSecondsPerMonth
            + (simulator->mGlobals[1] - 1) * kSecondsPerDay + simulator->mGlobals[0] * 3600
            + simulator->mGlobals[5] * 60 + simulator->mGlobals[6];
    } else {
        mSeconds = 0;
    }
}

GameTime GameTime::Now()
{
    GameTime now;
    now.SetToCurrentTime();
    return now;
}

// 1 January 2000 at 9:00, in seconds from the epoch.
GameTime GameTime::GetGameStartTime()
{
    GameTime start;
    start.mSeconds = 9 * 3600;
    return start;
}
