// CTilePt's out-of-line copies, 0x2489D0 to 0x248E58 (CTilePt.h says why they're written so).
#define CTILEPT_OUT_OF_LINE
#include "game/simulator/core/CTilePt.h"

// GetX and GetY, under the names their callers use (CTilePt.h).
int CTilePt::GetXOutOfLine() const { return mX; }
int CTilePt::GetYOutOfLine() const { return mY; }
