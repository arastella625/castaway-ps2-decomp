#ifndef GAME_UI_TARGETS_TSC5_UIOBJECTBASEDATA_H
#define GAME_UI_TARGETS_TSC5_UIOBJECTBASEDATA_H

#include "common/types.h"
#include "game/ui/core/UI2D.h"
#include "game/ui/core/UIAUDIO.h"

// The first 0x80 bytes of game/statemachine/UIObjectBase.h, with the same three inlines, for
// the tsc targets that are still plain classes rather than UIObjectBase subclasses (NV5Target,
// MODTarget). Once those classes derive from UIObjectBase, this struct goes. The name is ours;
// keep the fields and bodies in step with UIObjectBase's.
struct UIObjectBaseData {
    int mEnabled;           // 0x00  Wii +4
    u32 pad_0x4[6];
    UI2D *m2D;              // 0x1c  Wii +0x20
    u32 pad_0x20;
    UIAUDIO *mAudio;        // 0x24  Wii +0x28
    u32 pad_0x28[0x15];
    const char *mBankName;  // 0x7c  Wii +0x94, passed to both singletons

    int Install2DObject(const char *name, u32 shader, int a)
    {
        if (mEnabled && m2D)
            return m2D->InstallEntry(name, shader, mBankName, a);
        return 0;
    }
    int InstallAudio(const char *name, u32 sound)
    {
        if (mEnabled && mAudio)
            return mAudio->InstallEntry(name, sound, mBankName);
        return 0;
    }
    int UnInstallAudio(const char *name)
    {
        if (mEnabled && mAudio)
            return mAudio->UnInstallEntry(name);
        return 0;
    }
};

#endif
