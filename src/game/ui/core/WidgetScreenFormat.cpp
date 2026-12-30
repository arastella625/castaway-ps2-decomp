#include "game/ui/core/WidgetScreenFormat.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"
#include "game/simulator/core2/TreeStack.h"

void WidgetScreenFormat::LaunchWidgetScreenLayout(const char **layout)
{
    if (mBuffer) {
        MainHeap()->Free(mBuffer);
        mBuffer = 0;
    }
    IterateScreenLayout(layout, ITERATE_COUNT);
    mBuffer = (char *)MainHeap()->MallocWrapper(mLength + 1, 0);
    mWrite = mBuffer;
    IterateScreenLayout(layout, ITERATE_COPY);
    _gpAptViewer->NewCallFunction("cmdProc", 0, 0, 3, "LoadWidget", mBuffer, "0");
    MainHeap()->Free(mBuffer);
    mBuffer = 0;
}

bool WidgetScreenFormat::IterateScreenLayout(const char **layout, IterationType type)
{
    if (strcmp(*layout, "<scr>") != 0)
        return false;
    mCursor = layout;
    mState = 0;
    if (type == ITERATE_COUNT)
        mLength = 0;
    IterateTags(type);
    return mState == 1;
}

// The values after a tag run until the next string that starts with '<'; more than one value
// is an error (state 2).
const char *WidgetScreenFormat::GetNextTag(IterationType type)
{
    int count = 0;
    while (strncmp(*mCursor, "<", 1) != 0 && count < 2) {
        mCurrentTag = *mCursor;
        if (type == ITERATE_COUNT) {
            mLength += strlen(mCurrentTag);
        } else if (type == ITERATE_COPY) {
            strcpy(mWrite, mCurrentTag);
            mWrite += strlen(mCurrentTag);
        }
        mCursor++;
        count++;
    }
    if (count > 1)
        mState = 2;
    return *mCursor;
}

bool WidgetScreenFormat::IsValidTag(const char *tag) const
{
    bool found = false;
    bool end = false;
    ValidTagAndTest *entry = ValidTagsAndTests;
    do {
        if (strcmp(entry->mTag, "endmarker") == 0)
            end = true;
        else if (strcmp(entry->mTag, tag) == 0)
            found = true;
        entry++;
    } while (!found && !end);
    return found;
}

WidgetScreenFormat::WidgetScreenFormat()
{
    mCursor = 0;
    mState = 0;
    mBuffer = 0;
}

WidgetScreenFormat::~WidgetScreenFormat()
{
    if (mBuffer) {
        MainHeap()->Free(mBuffer);
        mBuffer = 0;
    }
}
