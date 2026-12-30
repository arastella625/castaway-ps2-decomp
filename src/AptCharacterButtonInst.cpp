// Wii: AptCharacterButtonInst (AptButton.cpp), a button's instance.
#include "AptCharacterInst.h"

void AptCharacterButtonInst::PreDestroy()
{
    mDisplayList.PreDestroy();
}
