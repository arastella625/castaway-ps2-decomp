#define GOALUNLOCK_DTOR_INLINE inline
#include "game/simulator/core/Neighborhood.h"

#include "common/EGlobal.h"
#include "game/GameData.h"
#include "game/cas/CasSimDescription.h"
#include "game/simulator/core/NeighborhoodConstants.h"
#include "game/simulator/core/NghResFile.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core2/FamilyImplInline.h"
#include "game/simulator/core2/PlayerFamilyImpl.h"
#include "game/simulator/core2/ReconObject.h"
#include "game/simulator/core2/RelMatrix.h"
#include "game/simulator/core2/iResFile.h"
#include "game/simulator/objectdata/XObjLang.h"

// Wii's name: a static inside Load there. Set once the constants are read.
extern int sNeighborhoodConstantsLoaded; // 0x492644

typedef eastl::vector<FamilyImpl *, eastl::allocator> FamilyVector;

// 0x2514C8, Wii's name: families in the order they were made.
bool SortFamilyByCreation(Family *const &a, Family *const &b)
{
    int orderA = a->GetCreationOrder();
    int orderB = b->GetCreationOrder();
    if (orderA != orderB)
        return orderA > orderB;
    return a->GetNumber() > b->GetNumber();
}

// 0x203970. Wii: Load. Reads the neighbourhood, its people and its families from the save, and
// adds a neighbour for each character file that has none. A family is loaded as a player's when
// bit 0x4000 of its resource ID says so, and made again as the other kind when its number (up to
// s_nNumModifiableFamilies are the player's) disagrees.
int Neighborhood::Load(NghResFile *file)
{
    if (!sNeighborhoodConstantsLoaded) {
        NeighborhoodConstants_sTheClient.UpdateConstants();
        sNeighborhoodConstantsLoaded = 1;
    }
    ObjectFolder *folder = GetObjectFolder();
    Unload();
    int version;
    int result = ReconLoadObject(this, file, 'NGBH', 1, &version);
    field_0x154 = GetNeighborhoodVar(0x23);
    folder->LoadUserData(file);
    if (result == 0) {
        ResetRelMatrixStats();
        result = ReconLoadPtrVector<Neighbor>(mNeighbors, file, 'NBRS', 1, 0);
        LogRelMatrixStats();
        for (Neighbor **it = mNeighbors.begin(); it != mNeighbors.end(); ++it) {
            if (*it && !(*it)->mSelector)
                RemoveNeighbor(*it);
        }
        if (!_globals.mEnableSimNpcEditing) {
            for (Neighbor **it = mNeighbors.begin(); it != mNeighbors.end(); ++it) {
                if (*it && (*it)->mSelector) {
                    switch ((*it)->GetSimTypeInline()) {
                    case 0:
                    case 1:
                    case 5:
                        break;
                    case 2:
                    case 3:
                    case 4:
                        (*it)->SetNeighborPersonData(0x2c, (*it)->mSelector->mSimDescription->GetSimType());
                        break;
                    default:
                        break;
                    }
                    if ((*it)->mSelector->mSimDescription) {
                        CasSimDescription *description = (*it)->mSelector->mSimDescription;
                        if ((description->GetFlag(0) && (*it)->GetNeighborPersonData(0x27) == 1) ||
                            (!description->GetFlag(0) && (*it)->GetNeighborPersonData(0x27) == 0))
                            (*it)->SetNeighborPersonDataInline(0x27, !(int)description->GetFlag(0));
                    }
                }
            }
        }
        folder->Load(file);
    }
    if (result == -98)
        result = 0;
    int count = file->Count('FAMI');
    for (int i = 0; i < count; i++) {
        Memory::HandleNode *node = file->GetByIndex('FAMI', i + 1, 0);
        if (node) {
            s16 id = -1;
            file->GetID(node, &id);
            if (id != -1) {
                bool player = false;
                FamilyImpl *family;
                if (id & 0x4000) {
                    player = true;
                    family = new PlayerFamilyImpl(-1);
                    id &= ~0x4000;
                } else {
                    family = new FamilyImpl(-1);
                }
                family->LoadFamily(file, id);
                FamilyImpl *old = 0;
                if (!player && family->GetNumber() >= 1 &&
                    family->GetNumber() <= NghResFile::GetNumModifiableFamilies()) {
                    FamilyImpl *made = new PlayerFamilyImpl(family);
                    old = family;
                    family = made;
                } else if (player && family->GetNumber() > NghResFile::GetNumModifiableFamilies()) {
                    FamilyImpl *made = new FamilyImpl(family);
                    old = family;
                    family = made;
                }
                if (old)
                    delete old;
                ((FamilyVector &)mFamilies).push_back(family);
            restart:
                int members = family->CountMembers();
                for (int j = 0; j < members; j++) {
                    FamilyMember *member = family->GetIndexedMember(j);
                    if (member && !FindNeighborByGUID(member->GetGUID())) {
                        family->RemoveMember(member->GetGUID());
                        goto restart;
                    }
                }
            }
        }
    }
    if (!GetFamily(0)) {
        FamilyImpl *family = new FamilyImpl(0);
        StackString2<256> name((const u16 *)L"Default");
        family->SetName(&name);
        ((FamilyVector &)mFamilies).push_back(family);
    }
    if (mFamilies.size() > 1)
        eastl::sort(((FamilyVector &)mFamilies).begin(), ((FamilyVector &)mFamilies).end(), SortFamilyByCreation);
    ObjSelector *selector = 0;
    while ((selector = folder->GetNextSelector(selector)) != 0) {
        if (selector->GetDefinition()[9] == 2 && !FindNeighborByType(selector) && selector->mSimDescription)
            AddNewNeighbor(selector);
    }
    UpdateFamilyNumbers();
    if (_globals.field_0x470) {
        if (_gd.GetPlayer()->GetPrimaryNeighbor())
            SetNeighborhoodVar(4, _gd.GetPlayer()->GetPrimaryNeighbor()->GetID());
        else
            SetNeighborhoodVar(4, 0);
    }
    SetNeighborhoodVar(0x13, 0);
    return result;
}

// 0x205250. Wii: BaseMakeNewFamily. A negative number takes the first free one.
Family *Neighborhood::MakeNewFamily(bool freePlay, int number)
{
    if (number < 0) {
        int unused = 1;
        while (GetFamilyInline(unused))
            unused++;
        number = unused;
        if (number > 0x7fff)
            return 0;
    }
    int order = 1;
    for (Family **it = mFamilies.begin(); it != mFamilies.end(); ++it) {
        if ((*it)->GetCreationOrder() >= order)
            order = (*it)->GetCreationOrder() + 1;
    }
    FamilyImpl *family = 0;
    if (freePlay)
        family = new PlayerFamilyImpl(number);
    else
        family = new FamilyImpl(number);
    if (family) {
        family->ClearFamily();
        family->SetCreationOrder(order);
        family->SetFunds(gMoneyForNewFamily);
        ((FamilyVector &)mFamilies).push_back(family);
        if (mFamilies.size() > 1)
            eastl::sort(((FamilyVector &)mFamilies).begin(), ((FamilyVector &)mFamilies).end(), SortFamilyByCreation);
    }
    return family;
}
