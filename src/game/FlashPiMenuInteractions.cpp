#include "game/level/EResource.h"
#include "base/core/ewcs.h"
#include "common/StringFunctions.h"
#include "game/GameData.h"
#include "game/interactor/FlashPiMenu.h"
#include "game/simulator/core/Interaction.h"
#include "game/simulator/core2/InteractionList.h"
#include "game/simulator/utility/BString2.h"

// 0x1DAB50. Returns the interaction it leaves, unlike the usual prefix operator. Only the pie
// menu calls it.
Interaction *InteractionList::iterator::operator++()
{
    Interaction *left = mAction;
    if (left)
        mAction = Next(left);
    return left;
}

#ifdef NON_MATCHING
// Parked: 36 of 683 words differ, every one the number of a stack slot. The instructions, registers
// and frame are the game's. The game keeps `start + 1`, which the inner loop uses again, in slot
// 0x138, before the addresses of the four strings and the iterator; this gives it the last slot,
// 0x14c, and the five others move down by one. Tried: `start + 1` as a variable of the outer loop
// (93 words) or of the inner one, unsigned positions (510), the inner test turned round (188), the
// colour picked through a reference or a pointer, and the string's two sizes named (84).
class ERShader;
bool operator==(const BString2 &a, const BString2 &b); // 0x25F9A0

// Wii: GetShaderForObject. Returns the icon, and the shader through the pointer.
u32 GetShaderForObject(cXObject *object, ERShader **shader);

// Wii: Interaction::GetDisabled.
static inline bool GetDisabled(const Interaction *action)
{
    return (action->mFlags >> 11) & 1;
}

struct FlashColor {
    u8 mRed;
    u8 mGreen;
    u8 mBlue;
};

// Wii: a function; PS2 inlines it three times. Puts the Flash text's colour tag in front of a menu
// label, with underscores for the label's spaces. Colour 0 is the menu's own.
static inline void ColorStringForFlash(BString2 &string, int color)
{
    if (color) {
        char tag[32];
        FlashColor colors[4] = {
            { 0x1a, 0xaf, 0x2b }, { 0xf5, 0xf5, 0x00 }, { 0x91, 0x1a, 0x12 }, { 0x80, 0x80, 0x80 }
        };
        color--;
        const FlashColor *shade = &colors[color];
        Sprintf(tag, "<COLOR_FF%02X%02X%02X>", shade->mRed, shade->mGreen, shade->mBlue);
        int length = string.length();
        for (int i = 0; i < length; i++) {
            if (string.get_at(i) == ' ')
                string.replace(i, 1, '_', 1);
        }
        BString2 tagged;
        tagged.assignDebug(tag);
        tagged.append(string, 0, 0xFFFFFFFF);
        string = tagged;
    }
}

// Wii: a function, inlined on PS2. Which of two colours a submenu takes from its entries: 4 before
// all, then 0, then the higher number.
static inline bool ColorIsHigherPriority(int a, int b)
{
    if (a == b)
        return false;
    if (a == 4)
        return true;
    if (b == 4)
        return false;
    if (a == 0)
        return true;
    if (b == 0)
        return false;
    return a > b;
}

// Builds the action menu from the interactions' names, where a '/' starts a submenu: up to two
// levels. Each pass of the outer loop takes the first interaction left in the list, and moves
// every other one with the same first part into the same submenu. The list is empty afterwards.
int FlashPiMenu::CreateInteractionMenu(cXObject *object, InteractionList &list)
{
    Interaction *head = list.begin();
    BString2 unused;
    BString2 prefix;
    BString2 label;
    ERShader *shader;
    u32 icon = GetShaderForObject(object, &shader);
    InteractionList::iterator it = list.begin();
    while (it != list.end()) {
        Interaction *first = it;
        const BString2 &firstName = first->GetName();
        int slash = firstName.find('/', 1);
        prefix = firstName.substr(0, slash);
        int color = first->GetTextColor();
        do {
            Interaction *action = it;
            int other = action->GetTextColor();
            if (ColorIsHigherPriority(color, other)) {
                const BString2 &name = action->GetName();
                int end = name.find('/', 1);
                if (slash == end && !ewcsncmp(prefix.c_str(), name.c_str(), end))
                    color = other;
            }
            ++it;
        } while (it != list.end());

        BString2 menu(prefix);
        ColorStringForFlash(menu, color);
        if (slash != -1)
            _gd.mHudTarget->AddMenu(object, menu, icon, shader);

        it = list.begin();
        do {
            Interaction *action = it;
            const BString2 &name = action->GetName();
            int start = name.find('/', 1);
            int end = name.find('/', start + 1);
            BString2 part;
            BString2 subpart;
            if (end != -1) {
                part = name.substr(0, start);
                subpart = name.substr(start, end - start);
            }
            if (menu == part && start != -1 && end != -1) {
                BString2 path;
                path = part;
                path += subpart;
                ERShader *subShader = 0;
                u32 subIcon = GetShaderForObject(action->GetIconObject(), &subShader);
                BString2 subLabel;
                subLabel = subpart.substr(1, end - start - 1);
                _gd.mHudTarget->AddMenu(action->GetIconObject(), subLabel, subIcon, subShader);
                if (subShader)
                    ((EResource *)subShader)->DelRef();

                it = list.begin();
                do {
                    Interaction *entry = it;
                    const BString2 &entryName = entry->GetName();
                    int entryStart = entryName.find('/', 1);
                    int entryEnd = entryName.find('/', start + 1);
                    if (entryStart != -1 && entryEnd != -1) {
                        BString2 entryPart;
                        BString2 entrySubpart;
                        entryPart = entryName.substr(0, entryStart);
                        entrySubpart = entryName.substr(entryStart, entryEnd - entryStart);
                        if (entryPart == part && entrySubpart == subpart) {
                            ERShader *entryShader = 0;
                            u32 entryIcon = GetShaderForObject(entry->GetIconObject(), &entryShader);
                            label = entryName.substr(entryEnd + 1, 0xFFFFFFFF);
                            ColorStringForFlash(label, entry->GetTextColor());
                            _gd.mHudTarget->AddMenuItem(object, entry, label, entryIcon, entryShader, 0,
                                                        GetDisabled(entry));
                            if (entryShader)
                                ((EResource *)entryShader)->DelRef();
                            InteractionList::iterator done(it);
                            ++it;
                            list.remove(done);
                        } else {
                            ++it;
                        }
                    } else {
                        ++it;
                    }
                } while (it != list.end());
                _gd.mHudTarget->CompleteMenu();
                it = list.begin();
            } else if (slash == start && (slash == -1 || !ewcsncmp(prefix.c_str(), name.c_str(), start))) {
                ERShader *itemShader = 0;
                u32 itemIcon = GetShaderForObject(action->GetIconObject(), &itemShader);
                if (slash != -1)
                    label = name.substr(slash + 1, 0xFFFFFFFF);
                else
                    label = name;
                ColorStringForFlash(label, action->GetTextColor());
                _gd.mHudTarget->AddMenuItem(object, action, label, itemIcon, itemShader, 0, GetDisabled(action));
                if (itemShader)
                    ((EResource *)itemShader)->DelRef();
                InteractionList::iterator done(it);
                ++it;
                list.remove(done);
            } else {
                ++it;
            }
        } while (it != list.end());
        if (slash != -1)
            _gd.mHudTarget->CompleteMenu();
        it = list.begin();
    }
    if (shader)
        ((EResource *)shader)->DelRef();
    return 1;
}
#endif
