// The game calls the map iterator's copy constructor here.
#define EASTL_TREE_ITERATOR_OUT_OF_LINE
#include "common/EGlobal.h"
#include "common/eastl.h"
#include "game/GameData.h"
#include "game/GameDataStoreInline.h"
#include "game/cas/CasSimDescription.h"
#include "game/cas/Zodiac.h"
#include "game/simulator/core/Family.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/NghResFile.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/utility/BString2.h"

// The same for a family that is already in the neighbourhood. For each member who is in none of
// the slots, a neighbour is deleted.
int GameData::StoreCreateAFamilyDataExistingGame()
{
    Family *family = GetNeighborhood()->GetFamily(mFamilyNumber);
    if (!family)
        return 0;
    family->SetName(FamilyName(mCustomChars));
    eastl::vector<Neighbor *, eastl::allocator> removed(eastl::allocator(0));
    int count = family->CountMembers();
    for (int i = 0; i < count; i++) {
        bool found = false;
        for (u32 j = 0; j < NghResFile::GetNumSimsPerFamily(); j++) {
            int guid = family->GetIndexedMember(i)->GetGUID();
            if (mCustomChars[j].IsSimInSlot() && CharacterGUID(&mCustomChars[j]) == guid)
                found = true;
        }
        // BUG: this looks for the GUID 0, not the member's (Wii too).
        if (!found)
            removed.push_back(GetNeighborhood()->FindNeighborByGUID(0));
    }
    if (removed.size()) {
        for (Neighbor **it = removed.begin(); it != removed.end(); ++it) {
            GetNeighborhood()->RemoveFromFamily(*it, false);
            GetNeighborhood()->DeleteCharacter(*it);
        }
        removed.clear();
    }
    for (int slot = 0; slot < 6; slot++) {
        ENeighborhoodCustomChar *character = &mCustomChars[slot];
        if (!character->IsSimInSlot())
            continue;
        Neighbor *neighbor;
        if (character->mNewSimInSlot) {
            if (CharacterGUID(character)) {
                neighbor = GetNeighborhood()->FindNeighborByGUID(CharacterGUID(character));
                if (!neighbor)
                    continue;
                GetNeighborhood()->RemoveFromFamily(neighbor, false);
                GetNeighborhood()->DeleteCharacter(neighbor);
            }
            for (int i = 8; i <= 0x11; i++)
                SetNeighborData(character, i, 0);
            for (int i = 0x20; i <= 0x23; i++)
                SetNeighborData(character, i, 0);
            switch (character->GetCustomSimDescription()->Archetype()) {
            case 0:
                SetNeighborData(character, 0x10, 300);
                break;
            case 1:
                SetNeighborData(character, 0x11, 300);
                break;
            case 2:
                SetNeighborData(character, 0xb, 300);
                break;
            case 3:
                SetNeighborData(character, 0xa, 300);
                break;
            case 4:
                SetNeighborData(character, 9, 300);
                break;
            case 5:
                SetNeighborData(character, 0xe, 300);
                break;
            case 6:
                SetNeighborData(character, 0xb, 200);
                SetNeighborData(character, 0x11, 200);
                break;
            }
            SetGUID(character, AddFamilyMember(CharacterFamily(character), false));
        }
        neighbor = GetNeighborhood()->FindNeighborByGUID(CharacterGUID(character));
        if (!neighbor)
            continue;
        SetNeighborID(character, neighbor->GetID());
        ObjSelector *selector = neighbor->mSelector;
        if (!selector)
            continue;
        selector->SetThumbnail(ThumbnailTexture(character));
        CasSimDescription *description = character->GetCustomSimDescription();
        SaveSimDescriptionToNeighbor(neighbor, *description);
        int flag = description->flags[0];
        neighbor->SetNeighborPersonData(0x27, !flag);
        character->CopyToNeighborData(neighbor, 0, 2);
        character->CopyToNeighborData(neighbor, 4, 6);
        character->CopyToNeighborData(neighbor, 8, 0x11);
        character->CopyToNeighborData(neighbor, 0x20, 0x23);
        character->CopyToNeighborData(neighbor, 0x30, 0x30);
        neighbor->SetNeighborPersonData(7, ComputeZodiacSign(neighbor->mPersonData));
        BString2 name(description->firstName);
        selector->SetUserName(name);
        BString2 lastName(description->lastName);
        selector->SetUserLastName(lastName);
        neighbor->mPersDataVersion = Neighbor::GetLatestPersDataVersion();
    }
    return 1;
}
