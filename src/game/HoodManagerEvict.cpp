#include "game/simulator/core/HoodManager.h"
#include "game/simulator/core/ObjSelector.h"

bool GuidIsOk(int guid); // 0x32BD70

// The words of an object's definition that this reads. Names ours.
struct EvictDefinition {
    u8 pad_0x0[0x12];
    s16 mType; // 0x12
    u8 pad_0x14[0x8];
    int mGUID; // 0x1c
};

// The code takes the address of the selector's part at 0x1c first and reads the definition from
// there. What the part is isn't known; the name is ours.
struct SelectorPart {
    u8 pad_0x0[0x1c];
    EvictDefinition *mDefinition; // 0x1c  the selector's 0x38
};

inline SelectorPart *GetPart(ObjSelector *selector)
{
    return (SelectorPart *)&selector->mObjDefinition;
}

// Whether an evicted family's object of this type goes with them.
bool HoodManager::ShouldObjectBeDeletedOnEvict(ObjSelector *selector)
{
    if (!selector || !GetPart(selector)->mDefinition)
        return false;
    switch (GetPart(selector)->mDefinition->mType) {
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 9:
    case 15:
    case 34:
        if (GuidIsOk(GetPart(selector)->mDefinition->mGUID))
            return true;
        break;
    }
    return false;
}

// 0x32C878: tools/asm_filter.py refuses the chair loop, whose branch the assembler gives its delay
// slot. Without that loop 344 of our 387 words line up with the game's 398. `error` lives on the
// stack here and in a register there, which rotates the registers after it.
#ifdef NON_MATCHING
#include "base/core/ewcs.h"
#include "common/EGlobal.h"
#include "common/StringFunctions.h"
#include "game/GameData.h"
#include "game/simulator/core/HoodManager.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/NghResFile.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core/UserDataSaveLoad.h"
#include "game/simulator/core/cXObject.h"
#include "game/simulator/core2/PlayerFamilyImpl.h"
#include "game/simulator/core2/ReconObject.h"
#include "game/simulator/utility/StringBuffer2.h"

// Takes the neighbourhood back to how it ships: the live lot's objects as new, no goals reached,
// every family empty and every Sim's look read again.
bool HoodManager::ResetToPristine()
{
    int version = GetSaveFileVersion();
    int error = 0;
    NghResFile *file = Globs::pNghResFile;
    ObjectModule *module = GetObjectModule();
    cXObject *object;
    while ((object = module->GetObjectByGUID(0x40e65ea3)) != 0)
        module->KillObject(object->GetID());
    GetNeighborhood()->GetHouseNumber();
    object = module->GetFirst();
    while (object) {
        cXObject *next = object->GetNext();
        s16 type = object->GetData(0x3b);
        if (type == 10 || type == 30) {
            module->KillObject(object->GetID());
        } else if (object->GetSelector()->GetGUID() == 0x3fd182d0) {
            module->KillObject(object->GetID());
        } else {
            s16 graphic = object->GetData(0);
            object->GetData(0x29);
            object->SetData(0x29, object->GetSelector()->GetMasterSelector()->GetDefinition()[0x26]);
            object->ClearAttributes();
            object->Reset(false);
            object->SetData(0, graphic);
            object->SetWasPlacedByPlayer(true);
        }
        object = next;
    }
    for (object = module->GetFirst(); object; object = object->GetNext())
        object->UpdateChairFacing();
    if (module->GetFirst()) {
        Globs::pHouse->ComputeAndStoreLotData();
        GetObjectModule()->BroadcastMessage("msg:show special", 0);
        GetNeighborhood()->SaveHouse(file);
    }
    GetNeighborhood()->GetGoalAndUnlockData()->ClearGoalsAndUnlocks();

    int families = file->Count('FAMI');
    for (int i = 0; i < families; i++) {
        Memory::HandleNode *node = file->GetByIndex('FAMI', i + 1, 0);
        if (!node)
            continue;
        s16 id = -1;
        file->GetID(node, &id);
        if (id == -1)
            continue;
        Family *family;
        bool isPlayer = false;
        if (id & 0x4000) {
            isPlayer = true;
            family = new PlayerFamilyImpl(-1);
            id &= ~0x4000;
        } else {
            family = new FamilyImpl(-1);
        }
        family->LoadFamily(file, id);
        if (isPlayer) {
            for (int member = 0; family->GetIndexedMember(member); member++)
                ;
            int house = 0;
            int funds = 0;
            int petPoints = 0;
            int houseValue = 0;
            if (family->GetNumber() >= 1 && family->GetNumber() <= NghResFile::GetNumModifiableFamilies()) {
                house = family->GetHouseNumber();
                funds = family->GetFunds();
                petPoints = family->GetPetPoints();
                houseValue = family->GetHouseValue();
            }
            family->ClearFamily();
            family->SetHouseNumber(house);
            family->SetFunds(funds);
            family->SetPetPoints(petPoints);
            family->SetHouseValue(houseValue);
        }
        if (id < 1 || id > NghResFile::GetNumModifiableFamilies()) {
            char name[16];
            u16 wide[16];
            Sprintf(name, "#house%02d", family->GetHouseNumber());
            StackString2<16> text;
            CopyCharStrToWString(name, wide, 16);
            text.copy(wide);
            family->SetName(&text);
        }
        error = family->SaveFamily(file, version) ? 0 : -1;
        delete family;
    }
    if (error)
        return false;
    if (!ResetNeighbors())
        return false;

    int users = file->Count('User');
    for (int i = 1; i <= users; i++) {
        UserDataSaveLoad user;
        Memory::HandleNode *node = file->GetByIndex('User', i, 0);
        if (node)
            ReconLoadObject(&user, node, 'User', 0);
    }
    return true;
}
#endif
