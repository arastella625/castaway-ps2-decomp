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

// Arrays, not literals, so that strcpy is called (see TIRTarget.cpp).
static const char sCloseTag[] = "</";
static const char sOpenTag[] = "<";

// Reads "<tag>", "value", "</tag>" at the cursor, with any tags nested in it.
void WidgetScreenFormat::IterateTags(IterationType type)
{
    const char *tag = GetNextTag(type);
    const char *open = tag;
    if (!IsValidTag(tag)) {
        mState = 2;
        return;
    }
    if (type == ITERATE_COUNT) {
        mLength += strlen(tag);
    } else if (type == ITERATE_COPY) {
        strcpy(mWrite, tag);
        mWrite += strlen(tag);
    }
    mCursor++;
    if (strncmp(*mCursor, sCloseTag, 2) == 0) {
        mState = 2;
        return;
    }
    char close[32];
    strcpy(close, sCloseTag);
    strcat(close, open + 1);
    while (1) {
        if (mState == 2)
            return;
        mOpenTag = tag;
        tag = GetNextTag(type);
        if (strcmp(close, tag) == 0) {
            if (type == ITERATE_COPY) {
                strcpy(mWrite, close);
                mWrite += strlen(tag);
            } else if (type == ITERATE_COUNT) {
                mLength += strlen(close);
            } else if (type == ITERATE_CHECK) {
                IsDataValid(open);
            }
            if (strcmp(close, "</scr>") == 0) {
                mState = 1;
                return;
            }
            mCursor++;
            if (strncmp(*mCursor, sOpenTag, 1) != 0)
                mState = 2;
            return;
        }
        IterateTags(type);
    }
}

// Whether the last value suits its tag. The number tests accept anything: each asks for "at
// least the lowest or at most the highest".
// BUG: they were surely meant to ask for both.
bool WidgetScreenFormat::IsDataValid(const char *tag) const
{
    bool end = false;
    bool valid = false; // first whether the tag was found
    int i = -1;
    do {
        i++;
        if (strcmp(ValidTagsAndTests[i].mTag, "endmarker") == 0)
            end = true;
        else if (strcmp(ValidTagsAndTests[i].mTag, tag) == 0)
            valid = true;
    } while (!valid && !end);
    valid = true;
    switch (ValidTagsAndTests[i].mTests) {
    case 1:
    case 2: {
        int value = AtoI(mCurrentTag);
        if (value < -1000 && value > 1000)
            valid = false;
        break;
    }
    case 3: {
        f32 value = AtoI(mCurrentTag);
        if (value < 0.0f && value > 100000.0f)
            valid = false;
        break;
    }
    case 4: {
        int value = AtoI(mCurrentTag);
        if (value < 4 && value > 0x1C0)
            valid = false;
        break;
    }
    case 5: {
        int value = AtoI(mCurrentTag);
        if (value < 4 && value > 0x280)
            valid = false;
        break;
    }
    case 6: {
        int value = AtoI(mCurrentTag);
        if (value != 0 && value != 1)
            valid = false;
        break;
    }
    case 8:
        if (strncmp(mCurrentTag, "uidb:", 5) != 0 && strncmp(mCurrentTag, "qd:", 3) != 0
            && strncmp(mCurrentTag, "getloc:", 7) != 0)
            valid = false;
        break;
    case 9:
        if (strcmp(mCurrentTag, "ACCEPT") != 0
            && strcmp(mCurrentTag, "CANCEL") != 0
            && strcmp(mCurrentTag, "PAUSE") != 0
            && strcmp(mCurrentTag, "OPEN_XAM_BASE") != 0
            && strcmp(mCurrentTag, "OPEN_XAM_REL") != 0
            && strcmp(mCurrentTag, "HELP") != 0
            && strcmp(mCurrentTag, "SWITCH_SIM_LEFT") != 0
            && strcmp(mCurrentTag, "SWITCH_SIM_RIGHT") != 0
            && strcmp(mCurrentTag, "PAGE_LEFT") != 0
            && strcmp(mCurrentTag, "PAGE_RIGHT") != 0
            && strcmp(mCurrentTag, "DPAD_UP") != 0
            && strcmp(mCurrentTag, "DPAD_DOWN") != 0
            && strcmp(mCurrentTag, "DPAD_LEFT") != 0
            && strcmp(mCurrentTag, "DPAD_RIGHT") != 0)
            valid = false;
        break;
    case 10:
        if (strncmp(mCurrentTag, "2D", 2) != 0 && strncmp(mCurrentTag, "3D", 2) != 0)
            strncmp(mCurrentTag, "CB", 2);
        break;
    case 11:
        if (strncmp(mCurrentTag, "0x", 2) != 0 || strlen(mCurrentTag) != 10)
            valid = false;
        break;
    case 12:
        if (strncmp(mCurrentTag, "0x", 2) != 0 || strlen(mCurrentTag) != 4)
            valid = false;
        break;
    case 13: {
        int value = AtoI(mCurrentTag);
        if (value < 6 && value > 30)
            valid = false;
        break;
    }
    case 16: {
        int value = AtoI(mCurrentTag);
        if (value < 0 && value > 10)
            valid = false;
        break;
    }
    case 17:
        if (strcmp(mCurrentTag, "left") != 0
            && strcmp(mCurrentTag, "center") != 0
            && strcmp(mCurrentTag, "right") != 0)
            valid = false;
        break;
    case 18:
        if (strcmp(mCurrentTag, "title") != 0
            && strcmp(mCurrentTag, "normal") != 0
            && strcmp(mCurrentTag, "highlight") != 0
            && strcmp(mCurrentTag, "custom") != 0)
            valid = false;
        break;
    case 0:
    case 19:
    case 20:
    case 21:
    case 22:
    case 23:
    case 24:
    case 25:
        break;
    default:
        valid = false;
        break;
    }
    return valid;
}
