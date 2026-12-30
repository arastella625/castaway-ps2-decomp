#include "game/UIDB.h"
#include "game/cas/SimModelTSC6.h"
#include "engine/graphics/EGraphics.h"
#include "base/core/engine/dependencies/EAHeap.h"
#include "common/EGlobal.h"

extern "C" int strcmp(const char *a, const char *b);
// Wii: ewcslen__FPCUs (base/core).

int UIDB::UIDBGetInt(const char *name)
{
    if (!s_UIDBInitialized)
        return 0;
    UIDBData *record = UIDBFindRecord(name, UIDBData::UIDB_INT);
    if (record)
        return record->mInt;
    return 0;
}

u16 *UIDB::UIDBGetString(const char *name)
{
    if (!s_UIDBInitialized)
        return 0;
    UIDBData *record = UIDBFindRecord(name, UIDBData::UIDB_STRING);
    if (record)
        return record->mString;
    return 0;
}

int UIDB::UIDBSetInt(const char *name, int value)
{
    if (!s_UIDBInitialized)
        return 0;
    UIDBData *record = UIDBFindRecord(name, UIDBData::UIDB_INT);
    if (record) {
        record->mInt = value;
        return 1;
    }
    return 0;
}

static const u16 sEmpty[] = { 0 };

int UIDB::UIDBSetString(const char *name, const u16 *text)
{
    if (!s_UIDBInitialized)
        return 0;
    UIDBData *record = UIDBFindRecord(name, UIDBData::UIDB_STRING);
    if (record) {
        int length = ewcslen(text);
        if (length >= 0x40)
            length = 0x3f;
        ewcsncpy(record->mString, text, length);
        ewcscpy(record->mString + length, sEmpty);
        return 1;
    }
    return 0;
}

UIDBData *UIDB::UIDBFindRecord(const char *name, UIDBData::eUIDBDataType type)
{
    UIDBData *record;
    bool found = false;
    int i = 0;
    do {
        record = &s_UIDBTable[i];
        if (record->mType == type && strcmp(record->mName, name) == 0)
            found = true;
    } while (!found && ++i < 49);
    if (found)
        return record;
    return 0;
}

#define EMPTY_SUBSTITUTION \
    (const u16 *)"E\0m\0p\0t\0y\0 \0S\0u\0b\0s\0t\0i\0t\0u\0t\0i\0o\0n\0!\0"

// Fills the table; a text gets 64 characters of its own.
void UIDB::UIDBInit()
{
    if (s_UIDBInitialized)
        return;
    u16 *text;
    s_UIDBTable[0].mName = "hours";
    s_UIDBTable[0].mType = UIDBData::UIDB_INT;
    s_UIDBTable[0].mInt = 12;
    s_UIDBTable[1].mName = "mins";
    s_UIDBTable[1].mType = UIDBData::UIDB_INT;
    s_UIDBTable[1].mInt = 0x22;
    s_UIDBTable[2].mName = "secs";
    s_UIDBTable[2].mType = UIDBData::UIDB_INT;
    s_UIDBTable[2].mInt = 0x38;
    s_UIDBTable[3].mName = "meridian";
    s_UIDBTable[3].mType = UIDBData::UIDB_STRING;
    text = (u16 *)MainHeap()->MallocWrapper(64 * sizeof(u16), 0);
    ewcscpy(text, (const u16 *)"P\0M\0");
    s_UIDBTable[3].mString = text;
    s_UIDBTable[4].mName = "hours24";
    s_UIDBTable[4].mType = UIDBData::UIDB_INT;
    s_UIDBTable[4].mInt = 12;
    s_UIDBTable[5].mName = "dayofweek";
    s_UIDBTable[5].mType = UIDBData::UIDB_STRING;
    text = (u16 *)MainHeap()->MallocWrapper(64 * sizeof(u16), 0);
    ewcscpy(text, (const u16 *)" \0");
    s_UIDBTable[5].mString = text;
    s_UIDBTable[6].mName = "simoleons";
    s_UIDBTable[6].mType = UIDBData::UIDB_STRING;
    text = (u16 *)MainHeap()->MallocWrapper(64 * sizeof(u16), 0);
    ewcscpy(text, (const u16 *)"\0");
    s_UIDBTable[6].mString = text;
    s_UIDBTable[7].mName = "simoleonsP2";
    s_UIDBTable[7].mType = UIDBData::UIDB_STRING;
    text = (u16 *)MainHeap()->MallocWrapper(64 * sizeof(u16), 0);
    ewcscpy(text, (const u16 *)"\0");
    s_UIDBTable[7].mString = text;
    s_UIDBTable[8].mName = "SelectedSaveGame";
    s_UIDBTable[8].mType = UIDBData::UIDB_INT;
    s_UIDBTable[8].mInt = 0;
    s_UIDBTable[9].mName = "XBoxSaveGameAdditionalBlocksRequired";
    s_UIDBTable[9].mType = UIDBData::UIDB_INT;
    s_UIDBTable[9].mInt = 0x390;
    s_UIDBTable[10].mName = "Player1FirstName";
    s_UIDBTable[10].mType = UIDBData::UIDB_STRING;
    text = (u16 *)MainHeap()->MallocWrapper(64 * sizeof(u16), 0);
    ewcscpy(text, _globals.GetNewUIString("default_player1_first_name", 0));
    s_UIDBTable[10].mString = text;
    s_UIDBTable[11].mName = "Player1LastName";
    s_UIDBTable[11].mType = UIDBData::UIDB_STRING;
    text = (u16 *)MainHeap()->MallocWrapper(64 * sizeof(u16), 0);
    ewcscpy(text, _globals.GetNewUIString("default_player1_last_name", 0));
    s_UIDBTable[11].mString = text;
    s_UIDBTable[12].mName = "FamilyName";
    s_UIDBTable[12].mType = UIDBData::UIDB_STRING;
    text = (u16 *)MainHeap()->MallocWrapper(64 * sizeof(u16), 0);
    ewcscpy(text, _globals.GetNewUIString("default_player1_last_name", 0));
    s_UIDBTable[12].mString = text;
    s_UIDBTable[13].mName = "CAS_mode";
    s_UIDBTable[13].mType = UIDBData::UIDB_INT;
    s_UIDBTable[13].mInt = 0;
    s_UIDBTable[14].mName = "CAS_gender";
    s_UIDBTable[14].mType = UIDBData::UIDB_INT;
    s_UIDBTable[14].mInt = SimModelTSC6::ConvertSpeciesToGenderIndex((Character::eSpecies)1);
    s_UIDBTable[15].mName = "CAS_lotnumber";
    s_UIDBTable[15].mType = UIDBData::UIDB_INT;
    s_UIDBTable[15].mInt = 0;
    s_UIDBTable[16].mName = "CAS_neighborID";
    s_UIDBTable[16].mType = UIDBData::UIDB_INT;
    s_UIDBTable[16].mInt = -1;
    s_UIDBTable[17].mName = "CAS_cfcModListStr";
    s_UIDBTable[17].mType = UIDBData::UIDB_STRING;
    text = (u16 *)MainHeap()->MallocWrapper(64 * sizeof(u16), 0);
    ewcscpy(text, (const u16 *)"0\0" "0\0" "0\0" "0\0" "0\0" "0\0" "0\0");
    s_UIDBTable[17].mString = text;
    s_UIDBTable[18].mName = "CAS_CurrentGameTime";
    s_UIDBTable[18].mType = UIDBData::UIDB_INT;
    s_UIDBTable[18].mInt = 0;
    s_UIDBTable[19].mName = "Motive_Name";
    s_UIDBTable[19].mType = UIDBData::UIDB_STRING;
    text = (u16 *)MainHeap()->MallocWrapper(64 * sizeof(u16), 0);
    ewcscpy(text, (const u16 *)"M\0o\0t\0i\0v\0e\0_\0N\0a\0m\0e\0");
    s_UIDBTable[19].mString = text;
    s_UIDBTable[20].mName = "Custom_Subst_1";
    s_UIDBTable[20].mType = UIDBData::UIDB_STRING;
    text = (u16 *)MainHeap()->MallocWrapper(64 * sizeof(u16), 0);
    ewcscpy(text, EMPTY_SUBSTITUTION);
    s_UIDBTable[20].mString = text;
    s_UIDBTable[21].mName = "Custom_Subst_2";
    s_UIDBTable[21].mType = UIDBData::UIDB_STRING;
    text = (u16 *)MainHeap()->MallocWrapper(64 * sizeof(u16), 0);
    ewcscpy(text, EMPTY_SUBSTITUTION);
    s_UIDBTable[21].mString = text;
    s_UIDBTable[22].mName = "Item_Count00";
    s_UIDBTable[22].mType = UIDBData::UIDB_STRING;
    text = (u16 *)MainHeap()->MallocWrapper(64 * sizeof(u16), 0);
    ewcscpy(text, (const u16 *)"0\0");
    s_UIDBTable[22].mString = text;
    s_UIDBTable[23].mName = "Item_Count01";
    s_UIDBTable[23].mType = UIDBData::UIDB_STRING;
    text = (u16 *)MainHeap()->MallocWrapper(64 * sizeof(u16), 0);
    ewcscpy(text, (const u16 *)"1\0");
    s_UIDBTable[23].mString = text;
    s_UIDBTable[24].mName = "Item_Count02";
    s_UIDBTable[24].mType = UIDBData::UIDB_STRING;
    text = (u16 *)MainHeap()->MallocWrapper(64 * sizeof(u16), 0);
    ewcscpy(text, (const u16 *)"2\0");
    s_UIDBTable[24].mString = text;
    s_UIDBTable[25].mName = "Item_Count03";
    s_UIDBTable[25].mType = UIDBData::UIDB_STRING;
    text = (u16 *)MainHeap()->MallocWrapper(64 * sizeof(u16), 0);
    ewcscpy(text, (const u16 *)"3\0");
    s_UIDBTable[25].mString = text;
    s_UIDBTable[26].mName = "Item_Count04";
    s_UIDBTable[26].mType = UIDBData::UIDB_STRING;
    text = (u16 *)MainHeap()->MallocWrapper(64 * sizeof(u16), 0);
    ewcscpy(text, (const u16 *)"4\0");
    s_UIDBTable[26].mString = text;
    s_UIDBTable[27].mName = "Item_Count05";
    s_UIDBTable[27].mType = UIDBData::UIDB_STRING;
    text = (u16 *)MainHeap()->MallocWrapper(64 * sizeof(u16), 0);
    ewcscpy(text, (const u16 *)"5\0");
    s_UIDBTable[27].mString = text;
    s_UIDBTable[28].mName = "Item_Count06";
    s_UIDBTable[28].mType = UIDBData::UIDB_STRING;
    text = (u16 *)MainHeap()->MallocWrapper(64 * sizeof(u16), 0);
    ewcscpy(text, (const u16 *)"6\0");
    s_UIDBTable[28].mString = text;
    s_UIDBTable[29].mName = "Item_Count07";
    s_UIDBTable[29].mType = UIDBData::UIDB_STRING;
    text = (u16 *)MainHeap()->MallocWrapper(64 * sizeof(u16), 0);
    ewcscpy(text, (const u16 *)"7\0");
    s_UIDBTable[29].mString = text;
    s_UIDBTable[30].mName = "Item_Count08";
    s_UIDBTable[30].mType = UIDBData::UIDB_STRING;
    text = (u16 *)MainHeap()->MallocWrapper(64 * sizeof(u16), 0);
    ewcscpy(text, (const u16 *)"8\0");
    s_UIDBTable[30].mString = text;
    s_UIDBTable[31].mName = "Item_Count09";
    s_UIDBTable[31].mType = UIDBData::UIDB_STRING;
    text = (u16 *)MainHeap()->MallocWrapper(64 * sizeof(u16), 0);
    ewcscpy(text, (const u16 *)"9\0");
    s_UIDBTable[31].mString = text;
    s_UIDBTable[32].mName = "Item_Count10";
    s_UIDBTable[32].mType = UIDBData::UIDB_STRING;
    text = (u16 *)MainHeap()->MallocWrapper(64 * sizeof(u16), 0);
    ewcscpy(text, (const u16 *)"1\0" "0\0");
    s_UIDBTable[32].mString = text;
    s_UIDBTable[33].mName = "Item_Count11";
    s_UIDBTable[33].mType = UIDBData::UIDB_STRING;
    text = (u16 *)MainHeap()->MallocWrapper(64 * sizeof(u16), 0);
    ewcscpy(text, (const u16 *)"1\0" "1\0");
    s_UIDBTable[33].mString = text;
    s_UIDBTable[34].mName = "PDA_Mode";
    s_UIDBTable[34].mType = UIDBData::UIDB_INT;
    s_UIDBTable[34].mInt = 0;
    s_UIDBTable[35].mName = "PlayerNumber";
    s_UIDBTable[35].mType = UIDBData::UIDB_INT;
    s_UIDBTable[35].mInt = 0;
    s_UIDBTable[36].mName = "INV_Mode";
    s_UIDBTable[36].mType = UIDBData::UIDB_INT;
    s_UIDBTable[36].mInt = 0;
    s_UIDBTable[37].mName = "INV_LotNumber";
    s_UIDBTable[37].mType = UIDBData::UIDB_INT;
    s_UIDBTable[37].mInt = 0;
    s_UIDBTable[38].mName = "MEM_source";
    s_UIDBTable[38].mType = UIDBData::UIDB_INT;
    s_UIDBTable[38].mInt = -1;
    s_UIDBTable[39].mName = "MEM_result";
    s_UIDBTable[39].mType = UIDBData::UIDB_INT;
    s_UIDBTable[39].mInt = 0;
    s_UIDBTable[40].mName = "DisableAnalogNavigation";
    s_UIDBTable[40].mType = UIDBData::UIDB_INT;
    s_UIDBTable[40].mInt = 0;
    s_UIDBTable[41].mName = "ButtonHelpIndex";
    s_UIDBTable[41].mType = UIDBData::UIDB_INT;
    s_UIDBTable[41].mInt = 0;
    s_UIDBTable[42].mName = "ScreenWidth";
    s_UIDBTable[42].mType = UIDBData::UIDB_INT;
    s_UIDBTable[42].mInt = _pGfx->GetActualScreenXSize();
    s_UIDBTable[43].mName = "ScreenHeight";
    s_UIDBTable[43].mType = UIDBData::UIDB_INT;
    s_UIDBTable[43].mInt = _pGfx->GetActualScreenYSize();
    s_UIDBTable[44].mName = "INV_BLD_item_count";
    s_UIDBTable[44].mType = UIDBData::UIDB_STRING;
    text = (u16 *)MainHeap()->MallocWrapper(64 * sizeof(u16), 0);
    ewcscpy(text, (const u16 *)"0\0");
    s_UIDBTable[44].mString = text;
    s_UIDBTable[45].mName = "ING_Mode";
    s_UIDBTable[45].mType = UIDBData::UIDB_INT;
    s_UIDBTable[45].mInt = 0;
    s_UIDBTable[46].mName = "ING_FoodID";
    s_UIDBTable[46].mType = UIDBData::UIDB_INT;
    s_UIDBTable[46].mInt = 0;
    s_UIDBTable[47].mName = "unlock_aspiration_points";
    s_UIDBTable[47].mType = UIDBData::UIDB_STRING;
    text = (u16 *)MainHeap()->MallocWrapper(64 * sizeof(u16), 0);
    text[0] = 0;
    s_UIDBTable[47].mString = text;
    s_UIDBTable[48].mName = "MoodMeter";
    s_UIDBTable[48].mType = UIDBData::UIDB_INT;
    s_UIDBTable[48].mInt = 0;
    s_UIDBInitialized = true;
}

// Frees every string's characters.
void UIDB::UIDBShutdown()
{
    for (int i = 0; i < 49; i++) {
        UIDBData *record = &s_UIDBTable[i];
        if (record->mType == UIDBData::UIDB_STRING) {
            if (record->mString) {
                MainHeap()->Free(record->mString);
                record->mString = 0;
            }
            record->mType = (UIDBData::eUIDBDataType)0;
        }
    }
    s_UIDBInitialized = false;
}
