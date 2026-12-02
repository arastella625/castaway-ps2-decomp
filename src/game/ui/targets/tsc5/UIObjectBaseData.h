#ifndef GAME_UI_TARGETS_TSC5_UIOBJECTBASEDATA_H
#define GAME_UI_TARGETS_TSC5_UIOBJECTBASEDATA_H

#include "common/types.h"
#include "game/ui/core/UI2D.h"
#include "game/ui/core/UIAUDIO.h"

// UIObjectBase's fields that the tsc targets' inlines read, with those inlines (Wii: the
// UIObjectBase members of the same names, which PS2 inlines). The targets here are still
// plain classes, not UIObjectBase subclasses, so this struct stands in for the first 0x80
// bytes of game/statemachine/UIObjectBase.h, whose vptr follows at 0x84. The struct's name
// and the field names are ours; the Wii offsets are 4 more (after its vptr), and the flag
// is a byte there.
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
