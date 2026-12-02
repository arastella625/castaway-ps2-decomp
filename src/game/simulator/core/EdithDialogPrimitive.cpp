#include "game/simulator/core/EdithDialogPrimitive.h"
#include "game/simulator/core/cXObject.h"

// Wii: SelectionCallback. -1 picks the last button; the waiting tree then returns true
// (Wii: cXObject::SetOverrideDialogReturnCode; PS2 inlines it, and only the plain store gives
// its register choice).
void EdithDialogPrimitive::SelectionCallback(int selection)
{
    mSelection = selection;
    if (selection == -1)
        mSelection = mNumButtons - 1;
    cXObject::overrideDialogReturnCode = 1;
}

// Empty: it stores its vtable and passes the delete flag on to UIDialog's destructor.
EdithDialogPrimitive::~EdithDialogPrimitive()
{
}
