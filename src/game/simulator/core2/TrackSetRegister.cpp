#include "game/simulator/core2/HitMan.h"

// In a file of its own for its jump table. 1 to 8 are the track's own registers, 11 starts a
// new sample, and 12 to 16 are the slide HandleTimerCallback moves a register with.
int cTrack::SetRegister(int reg, int value)
{
    int result = 1;
    SetCompareFlags(value, 0);
    switch (reg) {
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
        mRegisters[reg - 1] = value;
        break;
    case 9:
        field_0x74 = value;
        result = UpdateVolPan();
        break;
    case 10:
        mPan = value;
        result = UpdateVolPan();
        break;
    case 11:
        field_0x7c = value;
        result = SetPatch((const SndEvtHitPatch *)value, field_0x4c);
        if (result)
            UpdateVolPan();
        break;
    case 12:
        if (mPlaying && value)
            field_0x80 = 1;
        else
            field_0x80 = 0;
        break;
    case 13:
        field_0x84 = value;
        break;
    case 14:
        field_0x88 = value;
        break;
    case 15:
        field_0x8c = value;
        break;
    case 16:
        field_0x90 = value;
        break;
    case 17:
        g_pHitMan->DuckMapSetSndobPri(this, value);
        break;
    }
    if (!result)
        HandleTrackFlowError();
    return result;
}
