#ifndef GAME_STATEMACHINE_UIOBJECTBASE_H
#define GAME_STATEMACHINE_UIOBJECTBASE_H

#pragma interface

#include "common/StringFunctions.h"
#include "common/types.h"

class ERC;

// Wii: UIObjectBase, the base of the UI wrappers the states own (Wrapper, the HUD targets).
// No base class, so the vptr is last: 0x84 on PS2. Every state that frees one calls slot 1
// through +0x84 with 3, a virtual delete. PS2 vtable 0x4BF770.
class UIObjectBase {
public:
    u8 pad_0x0[0x84];
    // vptr                   0x84

    // Inline: Wrapper's destructor (0x2717F0) ends with this vtable store. The out-of-line
    // copy is 0x2721A8.
    virtual ~UIObjectBase() {}
    virtual void SetVariable(const char *a, const char *b);
    virtual int GetVariable(const char *a);
    virtual int GetLocalizable(const char *a);
    virtual void Update();
    virtual void Draw(ERC *a);

    // Wii: varcmp, whether a movie's variable name is this one. Inlined on PS2 as strcmp.
    static bool varcmp(const char *a, const char *b) { return strcmp(a, b) == 0; }
};

#endif
