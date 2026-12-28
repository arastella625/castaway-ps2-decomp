#include "game/simulator/core/Neighborhood.h"
#include "game/GameData.h"
#include "game/animation/SAnimator2.h"
#include "game/animation/AwarenessManager.h"
#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/NghResFile.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core2/ReconObject.h"
#include "game/simulator/core2/cXPerson.h"

extern const s16 kSimulatorResourceID; // 0x4924C4
extern const s16 kHouseResourceID;     // 0x4924C6

inline int House::SaveFile(iResFile *file)
{
    int version = g_SaveFileVersion;
    ComputeAndStoreLotData();
    ReconSaveObject(GetSimulator(), file, 'SIMI', kSimulatorResourceID, version);
    ReconSaveObject(this, file, 'HOUS', kHouseResourceID, version);
    GetFixedWorld()->Save(file, version);
    GetObjectModule()->Save(file);
    return 0;
}

int Neighborhood::SaveHouse(NghResFile *file)
{
    if (!_gd.IsAuthorMode()) {
        ObjectModule *module = GetObjectModule();
        u32 count = module->GetNumPeople();
        for (u32 i = 0; i < count; i++)
            ((SAnimator2 *)module->GetPeople(i)->mAnimator)->mAwareness->Reset();
    }
    House *house = GetHouse();
    int funds = GetSimulator()->GetFunds();
    Family *family = GetFamilyInline(_gd.GetSelectedFamily());
    if (family)
        family->SetFunds(funds);
    file->FlushHouseData(file->GetCurrentHouse());
    int result = house->SaveFile(file);
    // Sims from the player's own files who have neither a family nor a house are deleted. Each
    // deletion starts the walk again.
restart:
    for (Neighbor **it = mNeighbors.begin(); it != mNeighbors.end(); ++it) {
        if (*it && (*it)->GetSelector()->GetSimDescription() && !(*it)->GetNeighborPersonData(0x28) &&
            !(*it)->GetNeighborPersonData(0x29)) {
            if (DeleteCharacter(*it) == 0)
                goto restart;
        }
    }
    if (result == 0)
        Save(file, g_SaveFileVersion);
    return result;
}
