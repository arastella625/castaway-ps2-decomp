#include "game/ui/targets/cas/CASTargetTSC6Inline.h"

#include "base/core/ewcs.h"
#include "common/EGlobal.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"

// The design screen: its title, the seven buttons' names, and "choice/choices" beside each.
void CASTargetTSC6::GetLocalizable_FashionDesignScreen(const char *name, u16 *text)
{
    char button[3];
    char arrow[3];
    char choices[0x20];
    if (strcmp("CMU_title", name) == 0) {
        ewcscpy(text, _globals.GetNewUIString("cas_title_fashion_design", 0));
    } else if (strncmp("CMU_button_", name, 11) == 0) {
        button[0] = name[11];
        button[1] = name[12];
        button[2] = 0;
        switch (mCurrentState.mButtons[AtoI(button)]) {
        case 0:
            ewcscpy(text, _globals.GetNewUIString("cas_custo_torso", 0));
            break;
        case 1:
            ewcscpy(text, _globals.GetNewUIString("cas_custo_sleeves", 0));
            break;
        case 2:
            ewcscpy(text, _globals.GetNewUIString("cas_custo_collar", 0));
            break;
        case 3:
            ewcscpy(text, _globals.GetNewUIString("cas_custo_style", 0));
            break;
        case 4:
            ewcscpy(text, _globals.GetNewUIString("cas_custo_color", 0));
            break;
        case 5:
            ewcscpy(text, _globals.GetNewUIString("cas_custo_material", 0));
            break;
        case 6:
            ewcscpy(text, _globals.GetNewUIString("cas_custo_acc", 0));
            break;
        case 7:
            ewcscpy(text, _globals.GetNewUIString("cas_custo_wear", 0));
            break;
        }
    } else if (strncmp("CMU_arrNum", name, 10) == 0) {
        arrow[0] = name[11];
        arrow[1] = name[12];
        arrow[2] = 0;
        int option = mCurrentState.mButtons[AtoI(arrow)];
        PrintCurrentAndMaxOptionString(choices, GetCurrentUIFocus(LastState(mPreviousStates)), option);
        UTF8ToUCS2(choices, strlen(choices) + 1, text);
        text[strlen(choices)] = 0;
    }
}
