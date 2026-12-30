#ifndef GAME_UI_CORE_WIDGETSCREENFORMAT_H
#define GAME_UI_CORE_WIDGETSCREENFORMAT_H

#include "common/types.h"

// Wii: one entry of ValidTagsAndTests, a layout tag and the tests IsDataValid runs on its
// value. The table ends with the tag "endmarker". Names ours.
struct ValidTagAndTest {
    const char *mTag; // 0x00  "<x>", "<y>", "<h>", ...
    int mTests;       // 0x04  which test, a case of IsDataValid
};
extern ValidTagAndTest ValidTagsAndTests[]; // 0x4C0B80

// Wii: WidgetScreenFormat, which turns a widget screen layout (an array of strings that starts
// with "<scr>") into one string for Flash's "LoadWidget". It walks the layout twice: once to
// count the length, once to copy. Field names are ours.
class WidgetScreenFormat {
public:
    // Wii: WidgetScreenFormat::IterationType. The names are ours.
    enum IterationType { ITERATE_CHECK = 1, ITERATE_COUNT = 2, ITERATE_COPY = 3 };

    int mState;               // 0x00  1 when the layout parsed; GetNextTag sets 2
    const char **mCursor;     // 0x04  the layout string being read
    const char *mCurrentTag;  // 0x08
    int mLength;              // 0x0c  the length counted by the first pass
    char *mBuffer;            // 0x10  the string for Flash, from MainHeap
    char *mWrite;             // 0x14  where the copy pass writes
    const char *mOpenTag;     // 0x18  the tag last read by IterateTags

    WidgetScreenFormat();  // 0x280DB0
    ~WidgetScreenFormat(); // 0x280DC8
    void LaunchWidgetScreenLayout(const char **layout);              // 0x280E28
    bool IterateScreenLayout(const char **layout, IterationType type); // 0x280F08
    void IterateTags(IterationType type);                             // 0x279328
    const char *GetNextTag(IterationType type);                       // 0x280F88
    bool IsValidTag(const char *tag) const;                           // 0x281070
    bool IsDataValid(const char *tag) const;                          // 0x279540
};

#endif
