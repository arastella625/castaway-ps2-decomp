#include "game/ui/targets/cas/CASTargetTSC6.h"

#include "common/EGlobal.h"
#include "common/StringFunctions.h"
#include "common/EString.h"
#include "game/AptViewer.h"
#include "game/cas/CasSimState.h"
#include "game/cas/CasUtils.h"
#include "game/simulator/core/ClothingItem.h"
#include "game/simulator/core/InventoryItems.h"
#include "game/ui/targets/cas/CASTargetTSC6Inline.h"
#include "game/ui/targets/cas/CASArchetypeTarget.h"
#include "game/ui/targets/cas/CASGridTarget.h"
#include "game/ui/targets/cas/CASPersonalTarget.h"
#include "game/ui/targets/cas/CasEventStoreCharacter.h"

// String arrays, not literals: strcpy from a short literal is expanded inline, and the game calls it.
static const char sLoaded[] = "loaded";
static const char sTrue[] = "1";
static const char sFalse[] = "0";

inline CasEventStoreCharacter::~CasEventStoreCharacter()
{
}

// What the Flash screens send. The two callbacks are Wii's pointer handling; PS2 ignores them.
void CASTargetTSC6::SetVariable(const char *name, const char *value)
{
    if (strcmp("CGR_Hit", name) == 0) {
        SetVariable_CGR_Hit(value);
    } else if (strcmp("CGR_Delete", name) == 0) {
        SetVariable_CGR_Delete(value);
    } else if (strcmp("CMU_Choice", name) == 0) {
        OnButtonSelect(value);
    } else if (strcmp("CMU_Highlight", name) == 0) {
        OnButtonChange(value);
    } else if (strcmp("CMU_RefreshCallback", name) == 0) {
    } else if (strcmp("CMU_HideCallback", name) == 0) {
    } else if (strcmp("CMU_ArrowOption", name) == 0) {
        HandleArrowButton(value);
    } else if (strncmp("CMU_morphVal", name, 12) == 0) {
        SetVariable_CMU_morphVal(name, value);
    } else if (strcmp("CMU_sexSet", name) == 0) {
        SetVariable_CMU_sexSet(value);
    } else if (strcmp("CMU_Randomize", name) == 0) {
        SetVariable_CMU_Randomize(value);
    } else if (strcmp("K2Y_done", name) == 0) {
        RemoveKeyboard();
        RestorePreviousFlashScreen(true);
        if (strcmp("prev", value) != 0)
            SaveName();
    } else if (strcmp("CHT_Accept", name) == 0) {
        SetVariable_CHT_Accept(value);
    } else if (strcmp("CAS_nav", name) == 0) {
        SetVariable_CAS_nav(value);
    }
}

// The personality screen may only be left with all 25 points spent: then they go into the
// edited Sim, otherwise a dialog says so. Inlined on Wii as well; the name is ours.
inline bool CASTargetTSC6::StorePersonality()
{
    u32 total = 0;
    for (s8 i = 0; i < 5; i++)
        total += mPersonalTarget->GetSavedPersVal(i);
    if (total == 25 && mMediator->GetEditSimDescription()) {
        CasSimDescription *sim = mMediator->GetEditSimDescription();
        for (s8 i = 0; i < 5; i++)
            sim->PersonalityValue((PersonalityEnum)i) = mPersonalTarget->GetSavedPersVal(i);
        return true;
    }
    if (total < 25)
        SpawnOKDialog(_globals.GetNewUIString("cas_personality_pts_prompt", 0), (const u16 *)"");
    return false;
}

// "prev" leaves the personality screen without keeping it; anything else accepts it. The
// archetype grid goes back to the first screen.
void CASTargetTSC6::SetVariable_CAS_nav(const char *value)
{
    if (mFlags[10]) {
        if (mPersonalTarget) {
            if (mPersonalTarget->field_0x98) {
                if (strcmp("prev", value) == 0) {
                    delete mPersonalTarget;
                    mPersonalTarget = 0;
                    RefreshCurrentScreen();
                } else if (StorePersonality()) {
                    field_0xb8->PostEvent(CasEventStoreCharacter());
                    delete mPersonalTarget;
                    mPersonalTarget = 0;
                    RefreshCurrentScreen();
                }
            } else {
                field_0xb8->PostEvent(CasEventStoreCharacter());
                delete mPersonalTarget;
                mPersonalTarget = 0;
                RefreshCurrentScreen();
            }
        } else if (field_0x394) {
            delete field_0x394;
            field_0x394 = 0;
            OverlayNewFlashScreenHidePrevious((eScreenName)0, 0);
            RefreshCurrentScreen();
        }
    }
}

// A left or right arrow beside a button, value 1 or 0: the first three screens change the
// parts their first two buttons stand for, the design screen the change the button carries.
void CASTargetTSC6::HandleArrowButton(const char *value)
{
    if (mFlags[10]) {
        int next = AtoI(value);
        if (next == 1)
            mArrowStep = 1;
        else
            mArrowStep = -1;
        switch (mCurrentState.mScreenID) {
        case 0:
        case 1:
        case 2:
            switch (mCurrentState.mScreen) {
            case 0:
                if (next)
                    GetMediator()->PostEvent(CasEventChangeCharacter((CasEventChangeCharacter::CharacterPart)0x2b,
                                                                 CasEventChangeCharacter::CHANGE_TYPE_0, 0, 0, 0));
                else
                    GetMediator()->PostEvent(CasEventChangeCharacter((CasEventChangeCharacter::CharacterPart)0x2b,
                                                                 CasEventChangeCharacter::CHANGE_TYPE_1, 0, 0, 0));
                break;
            case 1:
                if (next)
                    GetMediator()->PostEvent(CasEventChangeCharacter((CasEventChangeCharacter::CharacterPart)0x27,
                                                                 CasEventChangeCharacter::CHANGE_TYPE_0, 0, 0, 0));
                else
                    GetMediator()->PostEvent(CasEventChangeCharacter((CasEventChangeCharacter::CharacterPart)0x27,
                                                                 CasEventChangeCharacter::CHANGE_TYPE_1, 0, 0, 0));
                break;
            case 2:
                break;
            }
            field_0xb8->PostEvent(CasEventStoreCharacter());
            break;
        case 11: {
            int change = 0;
            int option = mCurrentState.mButtons[mCurrentState.mScreen];
            if (ConvertPartUIFocusOptionToChangeEvent(GetCurrentUIFocus(LastState(mPreviousStates)), option, change)) {
                if (next)
                    GetMediator()->PostEvent(CasEventChangeCharacter((CasEventChangeCharacter::CharacterPart)change,
                                                                 CasEventChangeCharacter::CHANGE_TYPE_0, 0, 0, 0));
                else
                    GetMediator()->PostEvent(CasEventChangeCharacter((CasEventChangeCharacter::CharacterPart)change,
                                                                 CasEventChangeCharacter::CHANGE_TYPE_1, 0, 0, 0));
            }
            break;
        }
        case 3:
        case 15:
            break;
        }
    }
}

// What the Flash screens ask for.
int CASTargetTSC6::GetVariable(const char *name)
{
    char *result = (char *)SimsAptMalloc(0x20);
    result[0] = 0;
    if (strcmp("CMU_exists", name) == 0 || strcmp("CAS_exists", name) == 0 || strcmp("CGR_exists", name) == 0) {
        if (mFlags[8])
            strcpy(result, sLoaded);
    } else if (strcmp("CAS_AllowInput", name) == 0) {
        strcpy(result, mFlags[10] ? sTrue : sFalse);
    } else if (strcmp("CMU_init_choices", name) == 0) {
        strcpy(result, mCurrentState.mScreenName);
    } else if (strcmp("CGR_deleteEnabled", name) == 0) {
        strcpy(result, sFalse);
        if (!CasUtils::UseArchetype()) {
            if (mGridTarget && mGridTarget->GetIsHighlightedOptionDeletable()) {
                s16 id = mGridTarget->GetHighlightedClothingItemInstanceID();
                InventoryItems *inventory = CasUtils::GetCASInventory();
                if (inventory && id) {
                    InventoryItem *item = inventory->GetItemByInstanceID(id);
                    // Wii: IsWorn, the owner's neighbour ID.
                    if (item && item->IsClothing() && !((ClothingItem *)item)->field_0xc)
                        strcpy(result, sTrue);
                }
            }
        }
    } else if (strcmp("CMU_hideOnInit", name) == 0) {
        strcpy(result, sFalse);
    } else if (strcmp("CMU_genderMale", name) == 0) {
        if (mFlags[16])
            strcpy(result, sTrue);
        else
            strcpy(result, sFalse);
    } else if (strncmp("CMU_iniMorph", name, 12) == 0) {
        SNPRINTF_FLOAT(result, 0x20, "%f", GetVariable_CMU_iniMorph(name) * 100.0f);
    } else if (strncmp("CAS_GetDyeCount", name, 15) == 0) {
        InventoryItems *inventory = CasUtils::GetCASInventory();
        if (inventory) {
            s16 counts[10];
            inventory->GetDyesInInventory(counts);
            Sprintf(result, "%hi,%hi,%hi,%hi,%hi,%hi,%hi,%hi", counts[1], counts[2], counts[3], counts[4], counts[5],
                    counts[6], counts[7], counts[8]);
        } else {
            Snprintf(result, 0x20, "%s", "?,?,?,?,?,?,?,?");
        }
    }
    strlen(result);
    return (int)result;
}

// Puts the clothes that shop bonus 5 to 8 unlocks into the inventory, redraws the grid when it
// shows their body part, and says so.
void CASTargetTSC6::AddBonusClothingItem(int item)
{
    if (CasUtils::UseArchetype())
        return;
    InventoryItems *inventory = CasUtils::GetCASInventory();
    if (!inventory)
        return;
    int parts[5];
    EString names[5];
    int count;
    int i;
    for (int i = 0; i < 5; i++) {
        parts[i] = 0x1e;
        names[i] = "";
    }
    switch (item) {
    case 5:
        parts[0] = 0x1e;
        names[0] = "bonusblouse1";
        count = 1;
        break;
    case 6:
        parts[0] = 0x1e;
        names[0] = "bonusblouse2";
        count = 1;
        break;
    case 7:
        parts[0] = 0x1e;
        names[0] = "bonusjumpsuit";
        parts[1] = 0x1f;
        names[1] = "bonusjumpsuit";
        count = 2;
        break;
    case 8:
        parts[0] = 0x21;
        names[0] = "tikihead";
        count = 1;
        break;
    default:
        return;
    }
    bool added = false;
    for (int i = 0; i < count; i++) {
        s16 id = ClothingItem::FindClothingItemID(CasUtils::GetBodyPartName((Character::eBodyPart)parts[i]), names[i].c_str());
        if (id > 0) {
            inventory->AddClothingItem(id);
            added = true;
        }
    }
    if (added) {
        if (mGridTarget) {
            for (int i = 0; i < count; i++) {
                if (mGridTarget->GetCurrentUIFocusBodyPart() == parts[i]) {
                    mGridTarget->Initialize();
                    AptViewer_CallFunction("cgrRefresh", 0, 0, 0, 0);
                    break;
                }
            }
        }
        switch (item) {
        case 5:
            SpawnOKDialog(_globals.GetNewUIString("unlock_retailer1", 0), (const u16 *)L"");
            break;
        case 6:
            SpawnOKDialog(_globals.GetNewUIString("unlock_retailer2", 0), (const u16 *)L"");
            break;
        case 7:
            SpawnOKDialog(_globals.GetNewUIString("unlock_retailer4", 0), (const u16 *)L"");
            break;
        case 8:
            SpawnOKDialog(_globals.GetNewUIString("unlock_retailer3", 0), (const u16 *)L"");
            break;
        }
    }
}
