#include "game/ui/targets/cas/CASTargetTSC6.h"

#include "game/cas/CasSimState.h"

// The string the Flash screen builds its buttons from: one character for each button's kind,
// ending with '0' for back. The count returned is the string's length on some screens and one
// or two more on others, as on Wii.
int CASTargetTSC6::BuildButtonString(eScreenName screen, char *text, eCASMenuButtons *buttons)
{
    int count = 0;
    switch (screen) {
    case 0:
        text[0] = '6';
        text[1] = '7';
        text[2] = '0';
        text[3] = 0;
        count = 3;
        break;
    case 1:
        text[0] = '2';
        text[1] = '2';
        text[2] = '2';
        text[3] = '2';
        text[4] = '0';
        text[5] = 0;
        count = 6;
        break;
    case 2:
        text[0] = '1';
        text[1] = '1';
        text[2] = '2';
        text[3] = '2';
        text[4] = '2';
        text[5] = '0';
        text[6] = 0;
        count = 7;
        break;
    case 3:
        text[0] = '3';
        text[1] = '3';
        text[2] = '3';
        text[3] = '0';
        text[4] = 0;
        count = 5;
        break;
    case 4:
        text[0] = '3';
        text[1] = '3';
        text[2] = '3';
        text[3] = '3';
        text[4] = '3';
        text[5] = '0';
        text[6] = 0;
        count = 7;
        break;
    case 6:
        text[0] = '2';
        text[1] = '2';
        text[2] = '2';
        text[3] = '2';
        text[4] = '0';
        text[5] = 0;
        count = 6;
        break;
    case 7:
        switch (mMediator->GetCasMode()) {
        case 1:
        case 9:
            text[0] = '2';
            text[1] = '2';
            text[2] = '2';
            text[3] = '2';
            if (mSimStates[0]->GetSimDescription()->GetFlag(0)) {
                text[4] = '2';
                text[5] = '0';
                text[6] = 0;
                count = 8;
            } else {
                text[4] = '0';
                text[5] = 0;
                count = 6;
            }
            break;
        default:
            text[0] = '2';
            text[1] = '2';
            text[2] = '2';
            if (mSimStates[0]->GetSimDescription()->GetFlag(0)) {
                text[3] = '2';
                text[4] = '0';
                text[5] = 0;
                count = 6;
            } else {
                text[3] = '0';
                text[4] = 0;
                count = 5;
            }
            break;
        }
        break;
    case 8:
        text[0] = '2';
        text[1] = '0';
        text[2] = 0;
        count = 3;
        break;
    case 9:
        text[0] = '2';
        text[1] = '2';
        text[2] = '0';
        text[3] = 0;
        count = 4;
        break;
    case 10:
        text[0] = '2';
        text[1] = '2';
        text[2] = '2';
        text[3] = '0';
        text[4] = 0;
        count = 5;
        break;
    case 11:
        mFlags.setFlag(18, true);
        if (buttons) {
            count = FashionDesignBuildButtonStr(text, buttons);
        } else {
            text[0] = 0;
            count = 0;
        }
        break;
    case 12:
    case 13:
    case 14:
    case 15:
        text[0] = '2';
        text[1] = 0;
        count = 2;
        break;
    }
    return count;
}

// The design screen shows a '1' for each of the seven changes the part under the cursor has
// more than one choice for, an '8' when change 5 is a dye, and '0' for back. Each button's
// change goes in buttons.
int CASTargetTSC6::FashionDesignBuildButtonStr(char *text, eCASMenuButtons *buttons)
{
    BitFlags<u32> unused;
    unused.clear();
    int count = 0;
    bool dyes = false;
    CasSimState *state = mMediator->GetSimState();
    CasSimDescription *sim = state->GetSimDescription();
    int focus = GetCurrentUIFocus(mCurrentState);
    int change;
    for (int i = 0; i < 7; i++) {
        if (ConvertPartUIFocusOptionToChangeEvent(focus, i, change)) {
            bool choice = false;
            if (sim)
                choice = state->GetSimDescription()->ChangeEventTypeHasMoreThanOneOption(
                    (CasEventChangeCharacter::CharacterPart)change);
            if (choice && count < 7) {
                if (i == 5) {
                    Character::eBodyPart part = ConvertPartUIFocusToBodyPart(focus);
                    if (sim->UseDyesForTextureVariation(part))
                        dyes = true;
                    else
                        dyes = false;
                }
                buttons[count] = (eCASMenuButtons)i;
                text[count] = '1';
                count++;
            }
        }
    }
    if (dyes)
        text[count++] = '8';
    buttons[count] = (eCASMenuButtons)7;
    text[count++] = '0';
    text[count] = 0;
    return count;
}
