#include "game/misc/WrapperPaneBase.h"
#include "game/misc/TextItem.h"
#include "game/AptViewer.h"
#include "engine/graphics/ERShader.h"
#include "engine/graphics/ERC.h"
#include "common/EVec4.h"
#include "common/EGlobal.h"
#include "game/misc/PaneItem.h"
#include "game/misc/TextItem.h"
#include "game/misc/TextBaseItem.h"
#include "engine/manager/EShaderManager.h"
#include "game/level/EResource.h"

WrapperPaneBase::~WrapperPaneBase()
{
    Shutdown();
}

void WrapperPaneBase::Reset()
{
}

inline void WrapperPaneBase::StartupInline()
{
    mItems.clear();
    for (int i = 6; i >= 0; i--) {
        mButtons[i] = 0;
    }
}

void WrapperPaneBase::Startup()
{
    StartupInline();
}

// Wii: items flagged to draw before the movie draw in the first pass, the rest after it.
void WrapperPaneBase::DrawItems(ERC *rc, bool beforeApt)
{
    if (IsDrawEnabled() && mAlpha != 0.0f) {
        for (PaneItem **it = mItems.begin(); it != mItems.end(); it++) {
            PaneItem *item = *it;
            if (beforeApt == item->IsDrawBeforeApt()) {
                item->Draw(rc, mAlpha);
            }
        }
    }
}

// Wii: each item is shut down and deleted, then the list's memory goes with an empty vector
// swapped in, inside a do-while (0): that is a macro in the original, and it aligns the label
// before it.
void WrapperPaneBase::DeleteItemList()
{
    for (PaneItem **it = mItems.begin(); it != mItems.end(); it++) {
        PaneItem *item = *it;
        item->Shutdown();
        delete item;
    }
    typedef eastl::vector<PaneItem *, eastl::allocator> ItemList;
    do {
        (ItemList(eastl::allocator("WrapperPaneBase"))).swap(mItems);
    } while (0);
}

// Two lines of text: the dialog's title and its message, in style 5.
// Not matching: 2 of 149 words, one pair swapped. The game works out &mItems for the two
// AddItem copies before the loop counter's 6, ours after it. Tried: clear() through a reference
// and written as erase, the loop as while and do, AddItem without a result, a local for this.
#ifdef NON_MATCHING
void DialogPaneBase::Startup()
{
    StartupInline();
    mTitle = new TextItem;
    mTitle->SetStyle(5);
    AddItem(mTitle);
    mMessage = new TextItem;
    mMessage->SetStyle(5);
    AddItem(mMessage);
}
#endif

void DialogPaneBase::Shutdown()
{
    WrapperPaneBase::Shutdown();
}

// Wii keeps the manager's AddRef(id, 0, 0) behind a macro; _shaderman is the shader one.
void WrapperPaneBase::SetBackgroundShader(u32 id)
{
    mBackgroundShader = _shaderman.AddRef(id, 0, 0);
}

void WrapperPaneBase::ReleaseBackgroundShader()
{
    RESOURCE_DELREF(mBackgroundShader);
}

// The index-th item of a type, or 0. Name ours.
static inline PaneItem *FindItem(eastl::vector<PaneItem *, eastl::allocator> &items, int type, int index)
{
    int count = 0;
    for (PaneItem **it = items.begin(); it != items.end(); it++) {
        PaneItem *item = *it;
        if (item->mType == type) {
            if (count == index)
                return item;
            count++;
        }
    }
    return 0;
}

void WrapperPaneBase::SetItemText(int type, int index, const u16 *text)
{
    TextBaseItem *item = (TextBaseItem *)FindItem(mItems, type, index);
    if (text) {
        item->mText.field_0x0 = (int)text;
        item->mText.SetDirty();
        item->SetDirtySize();
    }
}

void WrapperPaneBase::SetItemFontSize(int type, int index, f32 size)
{
    TextBaseItem *item = (TextBaseItem *)FindItem(mItems, type, index);
    item->SetFontSize(size);
}

void WrapperPaneBase::SetItemStyle(int type, int index, int style)
{
    TextBaseItem *item = (TextBaseItem *)FindItem(mItems, type, index);
    item->SetStyle(style);
}

void WrapperPaneBase::SetItemPos(int type, int index, EVec2 &pos)
{
    PaneItem *item = FindItem(mItems, type, index);
    item->SetPos(pos);
}

extern char *g_buttonNames[7]; // 0x4922A8  the pad buttons a movie shows; name ours

void WrapperPaneBase::Shutdown()
{
    RESOURCE_DELREF(mBackgroundShader);
    DeleteItemList();
    if (mFlags & 0xFF00) {
        if (field_0x38)
            _globals.mAptViewer->CallFunction("setButtonContext", 0, 0, 1, field_0x38);
        else
            _globals.mAptViewer->CallFunction("setButtonContext", 0, 0, 1, "");
        for (int i = 0; i < 7; i++) {
            mButtons[i] = 0;
            if (mFlags & (0x100 << i))
                _globals.mAptViewer->CallFunction("destroyButton", 0, 0, 1, g_buttonNames[i]);
        }
        _globals.mAptViewer->CallFunction("resetButtonContext", 0, 0, 0);
    }
}

// Buttons whose place the movie has given are reset first.
void WrapperPaneBase::DrawBackground(ERC *rc)
{
    for (int i = 0; i < 7; i++) {
        PaneItem *item = mButtons[i];
        if (item && (mFlags & (0x100 << i)) && item->IsWaitingToReset() && item->IsGotAptPosX()
            && item->IsGotAptPosY()) {
            if (field_0x38)
                _globals.mAptViewer->CallFunction("setButtonContext", 0, 0, 1, field_0x38);
            else
                _globals.mAptViewer->CallFunction("setButtonContext", 0, 0, 1, "");
            _globals.mAptViewer->CallFunction("resetButton", 0, 0, 1, g_buttonNames[i]);
            _globals.mAptViewer->CallFunction("resetButtonContext", 0, 0, 0);
            item->SetWaitingToReset(false);
        }
    }
    if (!(mFlags & 1))
        return;
    if (mBackgroundShader) {
        ((ERShader *)mBackgroundShader)->Select(rc, 0);
        f32 alpha = mAlpha * field_0x2c;
        if (alpha > 0.0f) {
            if (alpha != 1.0f)
                rc->EnableRasterModes(0x40, 0);
            rc->Rect(field_0x1c, field_0x24, EVec2(0.0f, 1.0f), EVec2(1.0f, 0.0f),
                     EVec4(1.0f, 1.0f, 1.0f, alpha), 0.0f);
            if (alpha != 1.0f)
                rc->DisableRasterModes(0x40, 0);
        }
    }
}

void WrapperPaneBase::ShowEnabledButtons()
{
    if (mFlags & 0xFF00) {
        if (field_0x38)
            _globals.mAptViewer->CallFunction("setButtonContext", 0, 0, 1, field_0x38);
        else
            _globals.mAptViewer->CallFunction("setButtonContext", 0, 0, 1, "");
        for (int i = 0; i < 7; i++) {
            if (mButtons[i] && mButtons[i]->IsEnabled() && (mFlags & (0x100 << i)))
                _globals.mAptViewer->CallFunction("showButton", 0, 0, 1, g_buttonNames[i]);
        }
        _globals.mAptViewer->CallFunction("resetButtonContext", 0, 0, 0);
    }
}
