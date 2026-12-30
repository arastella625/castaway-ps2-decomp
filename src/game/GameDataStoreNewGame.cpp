// The game calls the map iterator's copy constructor here.
#define EASTL_TREE_ITERATOR_OUT_OF_LINE
#include "common/EGlobal.h"
#include "common/eastl.h"
#include "game/ESimsApp.h"
#include "game/GameData.h"
#include "game/GameDataStoreInline.h"
#include "game/cas/CasSimDescription.h"
#include "game/cas/Zodiac.h"
#include "game/simulator/core/Family.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/utility/BString2.h"

// Makes neighbours of the Sims in the Create-a-Family slots of a new game, the one in `slot`
// first. Each of the six starts on a lot of its own; those that share one share a family.
int GameData::StoreCreateAFamilyDataNewGame(int slot)
{
    int lots[6] = { 1, 7, 11, 14, 17, 17 };
    eastl::vector<ENeighborhoodCustomChar *, eastl::allocator> characters(eastl::allocator(0));
    if (slot < 6 && mCustomChars[slot].IsSimInSlot())
        characters.push_back(&mCustomChars[slot]);
    for (int i = 0; i < 6; i++) {
        if (mCustomChars[i].IsSimInSlot() && i != slot)
            characters.push_back(&mCustomChars[i]);
    }
    int number = 1;
    Neighborhood *hood = GetNeighborhood();
    ENeighborhoodCustomChar *previous = 0;
    int index = 0;
    bool reused = false;
    for (ENeighborhoodCustomChar **it = characters.begin(); it != characters.end(); ++it) {
        ENeighborhoodCustomChar *character = *it;
        SetFamily(character, hood->GetFamily(number));
        if (!CharacterFamily(character)) {
            SetFamily(character, GetNeighborhood()->MakeNewFreePlayFamilyOutOfLine(number));
        } else if (!previous || CharacterFamily(previous)->GetNumber() != CharacterFamily(character)->GetNumber()) {
            reused = true;
            CharacterFamily(character)->RemoveFamilyFromLot();
            CharacterFamily(character)->ClearFamily();
            CharacterFamily(character)->RemoveAllMembers();
        }
        if (!CharacterFamily(character))
            return 0;
        SetStartingLot(character, lots[index]);
        CharacterFamily(character)->SetName(FamilyName(mCustomChars));
        Neighbor *neighbor;
        if (character->mNewSimInSlot || reused) {
            if (CharacterGUID(character)) {
                neighbor = hood->FindNeighborByGUID(CharacterGUID(character));
                if (neighbor) {
                    hood->RemoveFromFamily(neighbor, false);
                    hood->DeleteCharacter(neighbor);
                }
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
        description->field_0x80 = index;
        Family *family = CharacterFamily(character);
        InventoryItems *items = family->GetInventory();
        description->CreateWornClothingItemsInInventory(items, neighbor->GetID(), index != 0);
        SaveSimDescriptionToNeighbor(neighbor, *description);
        int flag = description->flags[0];
        neighbor->SetNeighborPersonData(0x27, !flag);
        character->CopyToNeighborData(neighbor, 0, 2);
        character->CopyToNeighborData(neighbor, 4, 6);
        character->CopyToNeighborData(neighbor, 8, 0x11);
        character->CopyToNeighborData(neighbor, 0x20, 0x23);
        character->CopyToNeighborData(neighbor, 0x30, 0x30);
        neighbor->SetNeighborPersonData(0x2f, StartingLot(character));
        neighbor->SetNeighborPersonData(7, ComputeZodiacSign(neighbor->mPersonData));
        BString2 name(description->firstName);
        selector->SetUserName(name);
        BString2 lastName(description->lastName);
        selector->SetUserLastName(lastName);
        neighbor->mPersDataVersion = Neighbor::GetLatestPersDataVersion();
        int lot = StartingLot(character);
        if (lot == _app.GetStartLot()) {
            hood->SetNeighborhoodVar(4, neighbor->GetID());
            neighbor->SetNeighborPersonData(0x2b, lot);
        } else if (_globals.mTransitionType == 5) {
            lot = _app.GetStartLot();
        }
        hood->MoveIn(family, lot, true);
        index++;
        previous = character;
        if (index < 6 && lots[index] != lots[index - 1])
            number++;
    }
    if (characters[0]) {
        Neighbor *neighbor = GetNeighborhood()->FindNeighborByGUID(CharacterGUID(characters[0]));
        if (neighbor)
            neighbor->SetNeighborPersonData(0x2f, 0);
    }
    GetSimulator()->SetGlobal(9, 1);
    return 1;
}
