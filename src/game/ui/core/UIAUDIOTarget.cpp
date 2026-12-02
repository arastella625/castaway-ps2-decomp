#include "game/ui/core/UIAUDIOTarget.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"

// "ALP_async_pending" is "1" while Flash movies are still queued to load.
int UIAUDIOTarget::GetVariable(const char *name)
{
    char *result = (char *)SimsAptMalloc(0x20);
    result[0] = 0;
    if (strcmp("ALP_async_pending", name) == 0)
        strcpy(result, GetAptAuxAsyncFlashLoadQueueEmpty() ? "0" : "1");
    strlen(result);
    return (int)result;
}
