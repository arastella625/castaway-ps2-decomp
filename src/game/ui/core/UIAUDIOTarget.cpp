#include "game/ui/core/UIAUDIOTarget.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"
#include "game/ui/core/UIAUDIO.h"

UIAUDIOTarget::UIAUDIOTarget()
{
    UI_OBJECT_FUNCTORS(UIAUDIOTarget);
    mBankName = "UIAUDIOTarget";
    UIObjectBaseInit();
    InstallSetVariableCommand("audio:");
    InstallGetVariableCommand("ALP_async_pending");
}

UIAUDIOTarget::~UIAUDIOTarget()
{
    UIObjectBaseClean();
}

// Plays the sound named between the name's first colon and the next.
void UIAUDIOTarget::SetVariable(const char *name, const char *value)
{
    int length = strlen(name);
    if (length && name && value) {
        char sound[0x80];
        int colons = 0;
        int count = 0;
        sound[0] = 0;
        for (int i = 0; i < length; i++) {
            if (name[i] == ':') {
                colons++;
            } else if (colons == 1) {
                sound[count++] = name[i];
                sound[count] = 0;
            }
        }
        u32 id = mAudio->GetSound(sound);
        if (id)
            mAudio->PlaySound(id);
    }
}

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
