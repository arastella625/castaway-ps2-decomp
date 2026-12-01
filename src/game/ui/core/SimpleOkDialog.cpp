#include "game/ui/core/SimpleOkDialog.h"

SimpleOkDialog::~SimpleOkDialog()
{
}

void SimpleOkDialog::SelectionCallback(int selection)
{
    mOpen = 0;
}
