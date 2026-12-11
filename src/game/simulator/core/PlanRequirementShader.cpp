#include "game/simulator/core/Plan.h"

const u32 kNoRequirementShader = 0xD59C7BB5; // our name

// In a file of its own: rebuild.py reads a jump table until the relocations stop, so another
// function's table right after it would count as part of it.
u32 Plan::GetRequirementShader(int index) const
{
    if (index >= mRequirementKind.size())
        return kNoRequirementShader;
    switch (mRequirementKind[index]) {
    case kRequireTool:
        switch (mRequirementType[index]) {
        case 1:
            return 0xB4F5EEA4;
        case 2:
            return 0x1A46C7B3;
        case 3:
            return 0x81885697;
        case 4:
            return 0x357FCA2C;
        case 5:
            return 0x52BE215C;
        case 6:
            return 0xAB53E149;
        }
        return kNoRequirementShader;
    case kRequireSkill:
        switch (GetRequirementType(index)) {
        case 9:
            return 0xBE9F08EE;
        case 11:
            return 0x9D7B45AA;
        case 10:
            return 0xE899BC58;
        case 16:
            return 0xED7E661F;
        case 17:
            return 0x47869E5D;
        case 14:
            return 0xCA8DFC9B;
        }
        return kNoRequirementShader;
    case kRequireObject:
        switch (mRequirementType[index]) {
        case 1:
            switch (mRequirementLevel[index]) {
            case 0:
                return 0xE4D2ED75;
            case 1:
                return 0x4B4BA008;
            case 2:
                return 0x0EAB54F2;
            }
            break;
        case 2:
            return 0x9423C60E;
        case 3:
            return 0x659B21C5;
        case 4:
            return 0xEE5F6B74;
        case 5:
            return 0x2C5A443A;
        case 6:
            return 0xDFCFF098;
        case 7:
            return 0xB913D0E2;
        case 8:
            return 0xBA516DEC;
        default:
            return kNoRequirementShader;
        }
        break;
    }
    return kNoRequirementShader;
}
