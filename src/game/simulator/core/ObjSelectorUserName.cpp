#include "game/simulator/core/ObjSelector.h"

#include "base/core/ewcs.h"
#include "common/EString.h"
#include "game/simulator/utility/BString2.h"

// The two names, which the game has both out of line and inside the functions below: one empty text
// each for a selector that has none.
static inline const BString2 &UserName(const ObjSelector *selector)
{
    if (selector->mUserName)
        return *selector->mUserName;
    static BString2 empty;
    return empty;
}

const BString2 &ObjSelector::GetUserName() const
{
    return UserName(this);
}

static inline const BString2 &UserLastName(const ObjSelector *selector)
{
    if (selector->mUserLastName)
        return *selector->mUserLastName;
    static BString2 empty;
    return empty;
}

const BString2 &ObjSelector::GetUserLastName() const
{
    return UserLastName(this);
}

void ObjSelector::GetUserFullName(BString2 &name)
{
    static const u16 space[] = { ' ', 0 };
    name = UserName(this);
    if (mUserLastName) {
        name.append(space);
        name.append(mUserLastName->c_str());
    }
}

// The name a Sim's skin file has: by the selector's number for an NPC, else first and last name.
void ObjSelector::GetSkinName(EString &name, bool npc) const
{
    if (npc) {
        name.Format("%08x_npc", ((const int *)GetDefinition())[0x1c / 4]);
    } else {
        char first[0x20];
        CopyWStringToCharStr(UserName(this).c_str(), first, 0x20);
        char last[0x20];
        CopyWStringToCharStr(UserLastName(this).c_str(), last, 0x20);
        name.Format("%s_%s", first, last);
    }
    name.MakeLegalSymbolName();
}
