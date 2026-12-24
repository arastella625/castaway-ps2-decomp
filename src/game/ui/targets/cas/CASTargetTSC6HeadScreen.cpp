#include "game/ui/targets/cas/CASTargetTSC6.h"

#include "base/core/ewcs.h"
#include "common/EGlobal.h"
#include "common/StringFunctions.h"
#include "game/cas/CasSimDescription.h"
#include "game/cas/CasSimState.h"
#include "game/ui/targets/cas/CASGridTarget.h"

// The head and accessories screen. Modes 1 and 9 offer hair as well, so every other button
// moves down one. The last choice depends on the Sim's gender, flag 0: moustache or done.
void CASTargetTSC6::GetLocalizable_FashionHeadScreen(const char *name, u16 *text)
{
    switch (GetMediator()->GetCasMode()) {
    case 1:
    case 9:
        if (strcmp("CMU_title", name) == 0) {
            if (mGridTarget) {
                mGridTarget->SubGetLocalizable(name, text, 0x1000);
            } else {
                ewcscpy(text, _globals.GetNewUIString("cas_title_head_acc", 0));
                Install2DObject("CMU_titleIcon", 0x3F86A560, 0);
            }
        } else if (strcmp("CMU_button_00", name) == 0) {
            ewcscpy(text, _globals.GetNewUIString("cas_head_hair", 0));
            Install2DObject("CMU_buttonIcon00", 0xAA628CAD, 0);
        } else if (strcmp("CMU_button_01", name) == 0) {
            ewcscpy(text, _globals.GetNewUIString("cas_body_hat", 0));
            Install2DObject("CMU_buttonIcon01", 0x2209D027, 0);
        } else if (strcmp("CMU_button_02", name) == 0) {
            ewcscpy(text, _globals.GetNewUIString("cas_body_glasses", 0));
            Install2DObject("CMU_buttonIcon02", 0xC9E7A4CC, 0);
        } else if (strcmp("CMU_button_03", name) == 0) {
            ewcscpy(text, _globals.GetNewUIString("cas_body_male_facial_tattoos", 0));
            Install2DObject("CMU_buttonIcon03", 0xC881326E, 0);
        } else if (strcmp("CMU_button_04", name) == 0) {
            if (mSimStates[0]->GetSimDescription()->GetFlag(0)) {
                ewcscpy(text, _globals.GetNewUIString("cas_body_moustache", 0));
                Install2DObject("CMU_buttonIcon04", 0x5E4C57AB, 0);
            } else {
                ewcscpy(text, _globals.GetNewUIString("cas_done", 0));
            }
        } else if (strcmp("CMU_button_05", name) == 0) {
            ewcscpy(text, _globals.GetNewUIString("cas_done", 0));
        }
        break;
    default:
        if (strcmp("CMU_title", name) == 0) {
            if (mGridTarget) {
                mGridTarget->SubGetLocalizable(name, text, 0x1000);
            } else {
                ewcscpy(text, _globals.GetNewUIString("cas_title_head_acc", 0));
                Install2DObject("CMU_titleIcon", 0x3F86A560, 0);
            }
        } else if (strcmp("CMU_button_00", name) == 0) {
            ewcscpy(text, _globals.GetNewUIString("cas_body_hat", 0));
            Install2DObject("CMU_buttonIcon00", 0x2209D027, 0);
        } else if (strcmp("CMU_button_01", name) == 0) {
            ewcscpy(text, _globals.GetNewUIString("cas_body_glasses", 0));
            Install2DObject("CMU_buttonIcon01", 0xC9E7A4CC, 0);
        } else if (strcmp("CMU_button_02", name) == 0) {
            if (mSimStates[0]->GetSimDescription()->GetFlag(0)) {
                ewcscpy(text, _globals.GetNewUIString("cas_body_male_facial_tattoos", 0));
                Install2DObject("CMU_buttonIcon02", 0xC881326E, 0);
            } else {
                ewcscpy(text, _globals.GetNewUIString("cas_body_makeup", 0));
                Install2DObject("CMU_buttonIcon02", 0xF174A11A, 0);
            }
        } else if (strcmp("CMU_button_03", name) == 0) {
            if (mSimStates[0]->GetSimDescription()->GetFlag(0)) {
                ewcscpy(text, _globals.GetNewUIString("cas_body_moustache", 0));
                Install2DObject("CMU_buttonIcon03", 0x5E4C57AB, 0);
            } else {
                ewcscpy(text, _globals.GetNewUIString("cas_done", 0));
            }
        } else if (strcmp("CMU_button_04", name) == 0) {
            ewcscpy(text, _globals.GetNewUIString("cas_done", 0));
        }
        break;
    }
}
