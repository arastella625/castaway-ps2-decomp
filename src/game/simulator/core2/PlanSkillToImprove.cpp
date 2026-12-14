#include "game/simulator/core/Plan.h"

// Wii core2. The plan's skill (mSkill) as a person data index; 0 for none.
s16 Plan::GetSkillToImprove() const
{
    switch (mSkill) {
    case 10:
        return 9;
    case 11:
        return 0xA;
    case 12:
        return 0xB;
    case 15:
        return 0xE;
    case 17:
        return 0x10;
    case 18:
        return 0x11;
    }
    return 0;
}
