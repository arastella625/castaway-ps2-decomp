#include "game/ui/core/UIReflow.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"
#include "game/simulator/core2/TreeStack.h"

UIReflow::UIReflow()
{
    mBuffer = 0;
    mCursor = 0;
    mBlockCount = 0;
    mCapacity = 0;
    mLength = 0;
    mDebug = false;
}

UIReflow::~UIReflow()
{
    if (mBuffer) {
        MainHeap()->Free(mBuffer);
        mBuffer = 0;
    }
}

// The reflow commands are XML that Flash's "cmdProc" reads with the method "Reflow". The tags
// are arrays, not literals: the game calls strcpy for the first one, which this compiler
// expands inline from a literal. Names ours.
static const char sTagRe[] = "<re>";
static const char sTagId[] = "<id>";
static const char sTagIdEnd[] = "</id>";
static const char sTagH[] = "<h>";
static const char sTagHEnd[] = "</h>";
static const char sTagW[] = "<w>";
static const char sTagWEnd[] = "</w>";
static const char sTagX[] = "<x>";
static const char sTagXEnd[] = "</x>";
static const char sTagY[] = "<y>";
static const char sTagYEnd[] = "</y>";
static const char sTagV[] = "<v>";
static const char sTagVEnd[] = "</v>";
static const char sTagFo[] = "<fo>";
static const char sTagFoEnd[] = "</fo>";
static const char sTagSa[] = "<sa>";
static const char sTagSaEnd[] = "</sa>";
static const char sTagSf[] = "<sf>";
static const char sTagSfEnd[] = "</sf>";
static const char sTagReEnd[] = "</re>";
static const char sTagTwEnd[] = "</tw>";

// Each Reset sends one command at once, and only while no block is open.
void UIReflow::ResetSize(const char *name, int height, int width)
{
    if (mCursor == 0) {
        char command[0x200];
        char number[0x80];
        strcpy(command, sTagRe);
        strcat(command, sTagId);
        strcat(command, name);
        strcat(command, sTagIdEnd);
        strcat(command, sTagH);
        Sprintf(number, "%d", height);
        strcat(command, number);
        strcat(command, sTagHEnd);
        strcat(command, sTagW);
        Sprintf(number, "%d", width);
        strcat(command, number);
        strcat(command, sTagWEnd);
        strcat(command, sTagReEnd);
        _gpAptViewer->NewCallFunction("cmdProc", 0, 0, 2, "Reflow", command);
    }
}

void UIReflow::ResetPosition(const char *name, int x, int y)
{
    if (mCursor == 0) {
        char command[0x200];
        char number[0x80];
        strcpy(command, sTagRe);
        strcat(command, sTagId);
        strcat(command, name);
        strcat(command, sTagIdEnd);
        strcat(command, sTagX);
        Sprintf(number, "%d", x);
        strcat(command, number);
        strcat(command, sTagXEnd);
        strcat(command, sTagY);
        Sprintf(number, "%d", y);
        strcat(command, number);
        strcat(command, sTagYEnd);
        strcat(command, sTagReEnd);
        _gpAptViewer->NewCallFunction("cmdProc", 0, 0, 2, "Reflow", command);
    }
}

void UIReflow::ResetVisibility(const char *name, bool visible)
{
    if (mCursor == 0) {
        char command[0x200];
        char number[0x80];
        strcpy(command, sTagRe);
        strcat(command, sTagId);
        strcat(command, name);
        strcat(command, sTagIdEnd);
        strcat(command, sTagV);
        Sprintf(number, "%d", visible);
        strcat(command, number);
        strcat(command, sTagVEnd);
        strcat(command, sTagReEnd);
        _gpAptViewer->NewCallFunction("cmdProc", 0, 0, 2, "Reflow", command);
    }
}

void UIReflow::ResetFontSizeOverride(const char *name, u32 size)
{
    if (mCursor == 0) {
        char command[0x200];
        char number[0x80];
        strcpy(command, sTagRe);
        strcat(command, sTagId);
        strcat(command, name);
        strcat(command, sTagIdEnd);
        strcat(command, sTagFo);
        Sprintf(number, "%d", size);
        strcat(command, number);
        strcat(command, sTagFoEnd);
        strcat(command, sTagReEnd);
        _gpAptViewer->NewCallFunction("cmdProc", 0, 0, 2, "Reflow", command);
    }
}

void UIReflow::ResetSwfAnimation(const char *name, const char *animation)
{
    if (mCursor == 0) {
        char command[0x200];
        strcpy(command, sTagRe);
        strcat(command, sTagId);
        strcat(command, name);
        strcat(command, sTagIdEnd);
        strcat(command, sTagSa);
        strcat(command, animation);
        strcat(command, sTagSaEnd);
        strcat(command, sTagReEnd);
        _gpAptViewer->NewCallFunction("cmdProc", 0, 0, 2, "Reflow", command);
    }
}

void UIReflow::ResetSwfFileName(const char *name, const char *file)
{
    if (mCursor == 0) {
        char command[0x200];
        strcpy(command, sTagRe);
        strcat(command, sTagId);
        strcat(command, name);
        strcat(command, sTagIdEnd);
        strcat(command, sTagSf);
        strcat(command, file);
        strcat(command, sTagSfEnd);
        strcat(command, sTagReEnd);
        _gpAptViewer->NewCallFunction("cmdProc", 0, 0, 2, "Reflow", command);
    }
}

// Wii keeps it as a function; PS2 inlines it in every caller.
inline void UIReflow::AddToBlock(const char *text)
{
    if (mBuffer && mCursor) {
        int length = strlen(text);
        mLength += length;
        if (mLength >= mCapacity)
            ReallocateBlock();
        strcpy(mCursor, text);
        mCursor += length;
    }
}

// The block grows by 0x1000 bytes at a time.
void UIReflow::ReallocateBlock()
{
    if (mBuffer) {
        mBlockCount++;
        mCapacity = mBlockCount << 12;
        char *block = (char *)MainHeap()->MallocWrapper(mCapacity, 0);
        strcpy(block, mBuffer);
        MainHeap()->Free(mBuffer);
        mBuffer = block;
        mCursor = mBuffer + strlen(block);
    }
}

void UIReflow::SubmitTweenBlock()
{
    if (mBuffer) {
        AddToBlock(sTagTwEnd);
        _gpAptViewer->NewCallFunction("cmdProc", 0, 0, 2, "Tween", mBuffer);
        MainHeap()->Free(mBuffer);
        mBuffer = 0;
        mCursor = 0;
    }
}

void UIReflow::OpenReflowBlock()
{
    if (!mBuffer) {
        mBlockCount = 1;
        mCapacity = 0x1000;
        mBuffer = (char *)MainHeap()->MallocWrapper(mCapacity, 0);
        mCursor = mBuffer;
        mLength = 0;
        if (mBuffer)
            AddToBlock(sTagRe);
    }
}

void UIReflow::SubmitReflowBlock()
{
    if (mBuffer) {
        AddToBlock(sTagReEnd);
        _gpAptViewer->NewCallFunction("cmdProc", 0, 0, 2, "Reflow", mBuffer);
        if (mDebug)
            Debug_PrintBlock(mBuffer);
        MainHeap()->Free(mBuffer);
        mBuffer = 0;
        mCursor = 0;
    }
}

void UIReflow::Reflow_Id(const char *name)
{
    AddToBlock(sTagId);
    AddToBlock(name);
    AddToBlock(sTagIdEnd);
}

// Wii's Reflow_X to Reflow_W only call Tween_X to Tween_W; PS2 has each body twice.
void UIReflow::Tween_X(int value)
{
    char number[0x80];
    AddToBlock(sTagX);
    Sprintf(number, "%d", value);
    AddToBlock(number);
    AddToBlock(sTagXEnd);
}

void UIReflow::Tween_Y(int value)
{
    char number[0x80];
    AddToBlock(sTagY);
    Sprintf(number, "%d", value);
    AddToBlock(number);
    AddToBlock(sTagYEnd);
}

void UIReflow::Tween_H(u32 value)
{
    char number[0x80];
    AddToBlock(sTagH);
    Sprintf(number, "%d", value);
    AddToBlock(number);
    AddToBlock(sTagHEnd);
}

void UIReflow::Tween_W(u32 value)
{
    char number[0x80];
    AddToBlock(sTagW);
    Sprintf(number, "%d", value);
    AddToBlock(number);
    AddToBlock(sTagWEnd);
}

void UIReflow::Reflow_X(int value)
{
    char number[0x80];
    AddToBlock(sTagX);
    Sprintf(number, "%d", value);
    AddToBlock(number);
    AddToBlock(sTagXEnd);
}

void UIReflow::Reflow_Y(int value)
{
    char number[0x80];
    AddToBlock(sTagY);
    Sprintf(number, "%d", value);
    AddToBlock(number);
    AddToBlock(sTagYEnd);
}

void UIReflow::Reflow_H(u32 value)
{
    char number[0x80];
    AddToBlock(sTagH);
    Sprintf(number, "%d", value);
    AddToBlock(number);
    AddToBlock(sTagHEnd);
}

void UIReflow::Reflow_W(u32 value)
{
    char number[0x80];
    AddToBlock(sTagW);
    Sprintf(number, "%d", value);
    AddToBlock(number);
    AddToBlock(sTagWEnd);
}
