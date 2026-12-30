// The map's iterators are built and copied by calls here, as the game does.
#define EASTL_TREE_ITERATOR_OUT_OF_LINE
#include "game/simulator/core/NeighborhoodCustomChar.h"

#include "base/core/ewcs.h"
#include "game/GameData.h"
#include "engine/graphics/ERShader.h"
#include "game/cas/CasSimDescription.h"
#include "game/cas/Zodiac.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/ObjSelector.h"

// ENeighborhoodCustomChar's CopyToNeighborData and CopyFromNeighborData, which PS2 inlines here.
static inline void CopyTo(ENeighborhoodCustomChar &character, Neighbor *neighbor, int first, int last)
{
    if (!neighbor || first < 0 || last >= 0x31)
        return;
    for (int i = first; i <= last; i++)
        neighbor->SetNeighborPersonData(i, character.mPersonData[i]);
}

static inline void CopyFrom(ENeighborhoodCustomChar &character, Neighbor *neighbor, int first, int last)
{
    if (!neighbor || first < 0 || last >= 0x31)
        return;
    for (int i = first; i <= last; i++)
        character.mPersonData[i] = neighbor->GetNeighborPersonData(i);
}

// Makes this neighbour the character: the person data that goes with it, its sign worked out from
// the personality, its looks and its picture.
void Neighbor::LoadFromCharacter(ENeighborhoodCustomChar &character)
{
    CopyTo(character, this, 0, 2);
    CopyTo(character, this, 4, 6);
    CopyTo(character, this, 8, 0x11);
    CopyTo(character, this, 0x20, 0x23);
    CopyTo(character, this, 0x25, 0x25);
    CopyTo(character, this, 0x30, 0x30);
    SetNeighborPersonData(7, ComputeZodiacSign(GetPersonDataArray()));
    mPersDataVersion = 9;
    CasSimDescription *description = character.mSimDescription;
    if (mSelector->mSimDescription)
        mSelector->mSimDescription->CopyFrom(*description);
    SetNeighborPersonData(0x27, description->flags[0] == 0);
    mSelector->SetThumbnail(character.mThumbnailTexture);
}

// Its loop keeps the store before it in a block of its own; as a plain block, the store ends up in the
// test's delay slot. Our name.
#define RELEASE_SHADER(shader)     \
    do {                           \
        if (shader) {              \
            (shader)->DelRef();    \
            (shader) = 0;          \
        }                          \
    } while (0)

// The other way round. The picture is the first texture of the selector's thumbnail.
void Neighbor::SaveToCharacter(ENeighborhoodCustomChar &character)
{
    CopyFrom(character, this, 0, 2);
    CopyFrom(character, this, 4, 6);
    CopyFrom(character, this, 8, 0x11);
    CopyFrom(character, this, 0x20, 0x23);
    CopyFrom(character, this, 0x25, 0x25);
    CopyFrom(character, this, 0x30, 0x30);
    const BString2 &name = mSelector->GetUserName();
    CasSimDescription *description = character.mSimDescription;
    ewcscpy(description->firstName, name.c_str());
    const BString2 &lastName = mSelector->GetUserLastName();
    ewcscpy(character.mSimDescription->lastName, lastName.c_str());
    if (mSelector->mSimDescription)
        character.mSimDescription->CopyFrom(*mSelector->mSimDescription);
    ERShader *shader = 0;
    mSelector->GetThumbnail(&shader);
    if (shader)
        character.mThumbnailTexture = shader->GetShader()->GetTexture(0);
    RELEASE_SHADER(shader);
}
