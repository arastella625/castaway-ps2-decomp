#include "game/ui/core/UIReflow.h"
#include "common/StringFunctions.h"

extern "C" void *memset(void *to, int value, unsigned int size);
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
static const char sTagTw[] = "<tw>";
static const char sTagD[] = "<d>";
static const char sTagDEnd[] = "</d>";
static const char sTagM[] = "<m>";
static const char sTagMEnd[] = "</m>";
static const char sTagCb[] = "<cb>";
static const char sTagCbEnd[] = "</cb>";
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
static const char sTagA[] = "<a>";
static const char sTagAEnd[] = "</a>";
static const char sTagCo[] = "<co>";
static const char sTagCoEnd[] = "</co>";
static const char sHexPrefix[] = "0x";
static const char sTagR[] = "<r>";
static const char sTagREnd[] = "</r>";
static const char sTagGa[] = "<ga>";
static const char sTagGaEnd[] = "</ga>";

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

void UIReflow::OpenTweenBlock(const char *name, u32 duration, u32 delay, const char *callback)
{
    char number[0x80];
    if (!mBuffer) {
        mBlockCount = 1;
        mCapacity = 0x1000;
        mBuffer = (char *)MainHeap()->MallocWrapper(mCapacity, 0);
        mCursor = mBuffer;
        mLength = 0;
        if (mBuffer) {
            AddToBlock(sTagTw);
            AddToBlock(sTagId);
            AddToBlock(name);
            AddToBlock(sTagIdEnd);
            AddToBlock(sTagD);
            Sprintf(number, "%d", duration);
            AddToBlock(number);
            AddToBlock(sTagDEnd);
            AddToBlock(sTagM);
            Sprintf(number, "%d", delay);
            AddToBlock(number);
            AddToBlock(sTagMEnd);
            AddToBlock(sTagCb);
            AddToBlock(callback);
            AddToBlock(sTagCbEnd);
        }
    }
}

// Flash takes the alpha as a percentage.
void UIReflow::Tween_Alpha(u32 alpha)
{
    char number[0x80];
    AddToBlock(sTagA);
    Sprintf(number, "%d", alpha * 100 / 255);
    AddToBlock(number);
    AddToBlock(sTagAEnd);
}

// The colour is 0xRRGGBBAA: the top three bytes go as hex, the low byte as the alpha.
void UIReflow::Tween_ColorOverride(u32 color)
{
    char number[0x80];
    u32 rgb = color >> 8;
    u32 alpha = color & 0xff;
    AddToBlock(sTagCo);
    AddToBlock(sHexPrefix);
    Sprintf(number, "%6.6x", rgb);
    AddToBlock(number);
    AddToBlock(sTagCoEnd);
    Tween_Alpha(alpha);
}

void UIReflow::Tween_ColorOnlyOverride(u32 color)
{
    char number[0x80];
    AddToBlock(sTagCo);
    AddToBlock(sHexPrefix);
    Sprintf(number, "%6.6x", color);
    AddToBlock(number);
    AddToBlock(sTagCoEnd);
}

void UIReflow::Reflow_Visibility(bool visible)
{
    char number[0x80];
    AddToBlock(sTagV);
    Sprintf(number, "%d", visible != 0);
    AddToBlock(number);
    AddToBlock(sTagVEnd);
}

void UIReflow::Reflow_Rotation(float rotation)
{
    char number[0x80];
    AddToBlock(sTagR);
    SPRINTF_FLOAT(number, "%0.1f", rotation);
    AddToBlock(number);
    AddToBlock(sTagREnd);
}

void UIReflow::Reflow_Action(const char *action)
{
    AddToBlock(sTagGa);
    AddToBlock(action);
    AddToBlock(sTagGaEnd);
}

void UIReflow::Reflow_FontSizeOverride(u32 size)
{
    char number[0x80];
    AddToBlock(sTagFo);
    Sprintf(number, "%d", size);
    AddToBlock(number);
    AddToBlock(sTagFoEnd);
}

void UIReflow::Reflow_SwfAnimation(const char *animation)
{
    AddToBlock(sTagSa);
    AddToBlock(animation);
    AddToBlock(sTagSaEnd);
}

void UIReflow::Reflow_Alpha(u32 alpha)
{
    Tween_Alpha(alpha);
}

// Wii: both are a branch to the Tween_ version, like Reflow_Alpha.
void UIReflow::Reflow_ColorOverride(u32 color)
{
    Tween_ColorOverride(color);
}

void UIReflow::Reflow_ColorOnlyOverride(u32 color)
{
    Tween_ColorOnlyOverride(color);
}

// Wii: copies the block out in lines of up to 95 characters with the tag brackets turned to
// braces, for a debug print the release build leaves out.
void UIReflow::Debug_PrintBlock(char *text)
{
    if (text) {
        char *block = text;
        int remaining = strlen(block);
        while (remaining > 0) {
            char line[96];
            u16 count = 0x5F;
            if ((u16)strlen(block) < 0x5F)
                count = strlen(block);
            memset(line, 0, count + 1);
            strncpy(line, block, count);
            for (u16 i = 0; i < (u16)strlen(line); i++) {
                if (line[i] == '<')
                    line[i] = '{';
                else if (line[i] == '>')
                    line[i] = '}';
            }
            block += count;
            remaining -= count;
        }
    }
}
