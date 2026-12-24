#include "game/ui/targets/cas/CASTargetTSC6Inline.h"

#include "common/StringFunctions.h"
#include "game/cas/CasSimState.h"

// Options 4 and 5 are the texture, 6 the model code, less the first one, and 3 the style, less
// the styles the Sim can't wear.
void CASTargetTSC6::PrintCurrentAndMaxOptionString(char *text, int focus, int option)
{
    if (!mSimStates[0]->GetSimDescription()) {
        Snprintf(text, 0x20, "1/1");
        return;
    }
    CasSimDescription *sim = mSimStates[0]->GetSimDescription();
    int current = 0;
    int max = 0;
    Character::eBodyPart part = ConvertPartUIFocusToBodyPartInline(focus);
    switch (focus) {
    case 32:
    case 35:
    case 37:
    case 38: {
        SimBodyPart *bodyPart = sim->GetBodyPart(part);
        switch (option) {
        case 1:
        case 3:
            break;
        case 4:
        case 5:
            current = bodyPart->TextureIndex();
            max = bodyPart->GetNumPossibleTextureVariations();
            break;
        }
        break;
    }
    case 12:
    case 29: {
        SimBodyPart *bodyPart = sim->GetBodyPart(part);
        switch (option) {
        case 1:
        case 3:
            break;
        case 4:
        case 5:
            current = bodyPart->TextureIndex();
            max = bodyPart->GetNumPossibleTextureVariations();
            break;
        case 6:
            current = bodyPart->ModelCodeIndex();
            if (current >= 1)
                current--;
            max = bodyPart->GetNumPossibleModelCodes() - 1;
            break;
        }
        break;
    }
    case 30:
    case 31:
    case 40:
    case 41:
    case 42: {
        SimBodyPart *bodyPart = sim->GetBodyPart(part);
        switch (option) {
        case 3: {
            int possible = bodyPart->GetNumPossibleStyles(bodyPart->ModelCodeIndex());
            max = bodyPart->GetNumValidStyles(bodyPart->ModelCodeIndex());
            int extra = max - possible;
            if (extra < 0)
                extra = 0;
            current = bodyPart->StyleIndex() - extra;
            break;
        }
        case 4:
        case 5:
            current = bodyPart->TextureIndex();
            max = bodyPart->GetNumPossibleTextureVariations();
            break;
        case 6:
            break;
        }
        break;
    }
    }
    int choice = current + 1 < 1 ? max : (current + 1 > max ? 1 : current + 1);
    mCurrentChoice[mCurrentState.mScreen] = choice;
    Snprintf(text, 0x20, "%d/%d", choice, max);
    mArrowStep = 0;
}
