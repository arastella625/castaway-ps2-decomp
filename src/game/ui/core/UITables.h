#ifndef GAME_UI_CORE_UITABLES_H
#define GAME_UI_CORE_UITABLES_H

#include "common/types.h"
#include "game/ui/core/CommandTable.h"

class ERC;

// The UI's per-frame tables and 3D singleton that UIObjectBase keeps pointers to. Only what
// UIObjectBaseClean calls is declared; the addresses are its calls in the game's inlined
// copies (PPCTarget's destructor, 0x2D1970), in the order the Wii's UIObjectBaseClean makes
// them with the same fields.

// Wii: UIUpdateTable, the functors UIObjectBase::Update runs each frame.
class UIUpdateTable {
public:
    void UnInstallEntry(CBFunctor0 &functor); // 0x2807D8
};

// Wii: UIDrawTable, the functors run to draw.
class UIDrawTable {
public:
    void UnInstallEntry(CBFunctor1<ERC *> &functor); // 0x27C518
};

// Wii: UIUserDrawCBTable, the user draw callbacks by bank name.
class UIUserDrawCBTable {
public:
    void UnInstallAllName(const char *bank); // 0x280B68
};

// Wii: UI3D, the 3D counterpart of UI2D.
class UI3D {
public:
    int UnInstallEntry(const char *name);       // 0x272FD8
    void UnInstallAllEntries(const char *bank); // 0x27A7C8
};

#endif
