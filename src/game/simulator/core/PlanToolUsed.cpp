#include "game/simulator/core/Plan.h"

// In a file of its own: rebuild.py reads a jump table until the relocations stop, so another
// function's table right after it would count as part of it.
// The tool that's in the Sim's hand while making it: 6 and 5 by what's made and from what,
// else the best of the required tools (knife or sword 1, hammer 2, chisel 3, tool 16 4).
int Plan::GetToolUsed() const
{
    int tool = 0;
    if (mType == 4)
        return 6;
    if (mType == kToken) {
        if (mTokenID == 0x35)
            return 6;
        if (mTokenID >= 0x71 && mTokenID <= 0x77)
            return 6;
    }
    if (ClayOrSandRequired())
        return 5;
    for (int i = 0; i < mRequirementKind.size(); i++) {
        if (mRequirementKind[i] == kRequireTool) {
            switch (mRequirementType[i]) {
            case 1:
            case 2:
                if (tool < 1)
                    tool = 1;
                break;
            case 4:
                if (tool < 2)
                    tool = 2;
                break;
            case 5:
                if (tool < 3)
                    tool = 3;
                break;
            case 0x10:
                if (tool < 4)
                    tool = 4;
                break;
            }
        }
    }
    if (tool)
        return tool;
    return mType == kClothing ? 4 : 0;
}
