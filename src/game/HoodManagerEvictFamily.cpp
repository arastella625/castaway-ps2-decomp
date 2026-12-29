#include "common/EGlobal.h"
#include "game/GameData.h"
#include "game/HouseRecon.h"
#include "game/simulator/core/Family.h"
#include "game/simulator/core/HoodManager.h"
#include "game/simulator/core/HouseInfo.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/NghResFile.h"

bool GuidIsOk(int guid); // 0x32BD70

// The words of an object's definition that this reads. Names ours.
struct EvictDefinition {
    u8 pad_0x0[0x12];
    s16 mType; // 0x12
    u8 pad_0x14[0x8];
    int mGUID; // 0x1c
};

struct EvictSelector {
    u8 pad_0x0[0x38];
    EvictDefinition *mDefinition; // 0x38
};

// Wii: ObjSelector::GetDefinition, inlined on PS2.
static inline EvictDefinition *GetDefinition(ObjSelector *selector)
{
    return ((EvictSelector *)selector)->mDefinition;
}

// Wii: a function; inlined on PS2. Name the Wii's.
static inline bool DeleteSelectorOnEvict(int guid)
{
    switch (guid) {
    case 0x24C95F99:
        return true;
    }
    return false;
}

// Takes a family out of its house: what it owns leaves the lot's save, and with `sell` the
// family gets the house's value.
void HoodManager::EvictFamily(int house, bool sell)
{
    Globs::pNghResFile->LoadHouseContents(house, 0, false);
    Globs::pNghResFile->SetCurrentHouse(house);
    int value = 0;
    HouseRecon *recon = new HouseRecon;
    recon->LoadHouseData((iResFile *)Globs::pNghResFile);
    Globs::pNghResFile->SetCurrentHouse(house);
    if (sell) {
        HouseInfo info;
        Neighborhood *hood = Globs::pNeighborhood;
        hood->mCurrentHouse = house;
        hood->GetHouseInfo(Globs::pNghResFile, house, &info);
        value = info.mValue;
    }
    for (int i = 0; i < recon->mNumSelectors; i++) {
        if (recon->mSelectors[i].mSelector && GetDefinition(recon->mSelectors[i].mSelector)) {
            switch (GetDefinition(recon->mSelectors[i].mSelector)->mType) {
            case 4:
                if (DeleteSelectorOnEvict(GetDefinition(recon->mSelectors[i].mSelector)->mGUID))
                    recon->mSelectors[i].mSkip = 1;
                break;
            case 2:
            case 34:
                if (GuidIsOk(GetDefinition(recon->mSelectors[i].mSelector)->mGUID))
                    recon->mSelectors[i].mSkip = 1;
                break;
            }
        }
    }
    recon->SaveHouseData((iResFile *)Globs::pNghResFile, GetSaveFileVersion());
    Globs::pNghResFile->SaveHouseContents(house, 0);
    Globs::pNghResFile->FlushHouseContents(house);
    Family *family = Globs::pNeighborhood->GetFamilyInHouse(house);
    if (family) {
        family->SetFunds(family->GetFunds() + value);
        family->SetHouseNumber(0);
        family->SetHouseValue(0);
        Globs::pNeighborhood->Save(Globs::pNghResFile, GetSaveFileVersion());
    }
    delete recon;
}
