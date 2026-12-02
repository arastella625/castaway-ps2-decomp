#include "game/AptViewer.h"
#include "AptValueFactory.h"

void AptViewer::CallFunction(char *name, char *result, char *target, int count, ...) const
{
}

AptValue *loadVariables(const char *url)
{
    return AptValueFactory::CreateString("company=E%20A&game=sims&function=loadVariables");
}

AptValue *loadVariablesNULL()
{
    return AptValueFactory::CreateString("loadVariablesNULL");
}

bool GetAptAuxAsyncFlashLoadQueueEmpty()
{
    return bAptAuxAsyncFlashLoadQueueEmpty;
}
