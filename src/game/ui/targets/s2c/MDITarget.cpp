#include "game/ui/targets/s2c/MDITarget.h"
#include "game/AptParagraph.h"
#include "game/ui/targets/s2c/G2DTarget.h"
#include "game/simulator/core/UIDialog.h"
#include "game/ui/core/UIScreenManager.h"
#include "common/EGlobal.h"
#include "base/core/ewcs.h"
#include "common/StringFunctions.h"
#include "engine/manager/EShaderManager.h"
#include "game/AptViewer.h"
#include "engine/graphics/ERShader.h"
#include "game/ui/core/UIQDTarget.h"
#include "game/ui/core/UIReflow.h"

void MDITarget::SetVariable(const char *name, const char *value)
{
    if (strcmp("MDI_show_callback", name) == 0) {
        mTweening = false;
    } else if (strcmp("MDI_hide_callback", name) == 0) {
        mTweening = false;
        UIReflow reflow;
        reflow.ResetVisibility("MDI", false);
        mShown = false;
    }
}

// A string array, not a literal: strcpy from a literal is expanded inline, and the game calls it.
static const char sLoaded[] = "loaded";

// The dialog's box: type 1, 468 wide (the Wii's is 398), the first height from the field and
// the other two 0.
int MDITarget::GetVariable(const char *name)
{
    char *result = (char *)SimsAptMalloc(0x20);
    result[0] = 0;
    if (strcmp("MDI_exists", name) == 0) {
        mLoaded = true;
        strcpy(result, sLoaded);
    } else if (strcmp("MDI_swf_Type", name) == 0) {
        Sprintf(result, "%i", 1);
    } else if (strcmp("MDI_swf_boxWidth", name) == 0) {
        Sprintf(result, "%i", 468);
    } else if (strcmp("MDI_swf_boxHeight1", name) == 0) {
        Sprintf(result, "%i", mBoxHeight);
    } else if (strcmp("MDI_swf_boxHeight2", name) == 0) {
        Sprintf(result, "0");
    } else if (strcmp("MDI_swf_boxHeight3", name) == 0) {
        Sprintf(result, "0");
    }
    strlen(result);
    return (int)result;
}

int MDITarget::GetLocalizable(const char *name)
{
    u16 *text = (u16 *)SimsAptMalloc(0x2000);
    text[0] = 0;
    if (strcmp("MDI_body", name) == 0) {
        if (mText != 0)
            ewcscpy(text, mText->mBody.c_str());
    } else if (strcmp("MDI_title", name) == 0) {
        if (mText != 0)
            ewcscpy(text, mText->mTitle.c_str());
    }
    ewcslen(text);
    UIQDTarget::UIQDSubstitutionStrings(text);
    ewcslen(text);
    u16 *result = (u16 *)SimsAptMalloc((ewcslen(text) + 1) * sizeof(u16));
    ewcscpy(result, text);
    SimsAptFreeFunc(text);
    return (int)result;
}

void MDITarget::ShowModelessDialog()
{
    mWantShown = true;
}

void MDITarget::HideModelessDialog()
{
    mWantShown = false;
}

int MDITarget::CountModelessDialogs()
{
    return mCount;
}

inline MDITarget::ModelessDialog::~ModelessDialog()
{
    if (mShader) {
        mShader->DelRef();
        mShader = 0;
    } else if (mShaderID) {
        _shaderman.DelRefAsync(mShaderID, (EResourceManager::DelRefMode)1);
        mShaderID = 0;
    }
    if (mShader2) {
        mShader2->DelRef();
        mShader2 = 0;
    } else if (mShader2ID) {
        _shaderman.DelRefAsync(mShader2ID, (EResourceManager::DelRefMode)1);
        mShader2ID = 0;
    }
}

inline void MDITarget::DeleteAllModelessDialogsInline()
{
    while (mText) {
        ModelessDialog *next = mText->mNext;
        delete mText;
        mText = next;
    }
    mCount = 0;
}

void MDITarget::DeleteAllModelessDialogs()
{
    DeleteAllModelessDialogsInline();
}

void MDITarget::CleanupModelessDialogs()
{
    DeleteAllModelessDialogsInline();
}

MDITarget::~MDITarget()
{
    DeleteAllModelessDialogs();
    _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x41);
    UIObjectBaseClean();
}

// Fades the box in or out as asked, and moves on to the next dialog once the first one's time is
// up. The time stands still under a modal dialog.
void MDITarget::Update()
{
    if (mLoaded && !mTweening) {
        if (mWantShown) {
            if (!mShown) {
                UIReflow reflow;
                reflow.OpenTweenBlock("MDI", 250, 0, "MDI_show_callback");
                reflow.Tween_Alpha(0xFF);
                reflow.SubmitTweenBlock();
                mTweening = true;
                mShown = true;
            }
        } else if (mShown) {
            UIReflow reflow;
            reflow.OpenTweenBlock("MDI", 250, 0, "MDI_hide_callback");
            reflow.Tween_Alpha(0);
            reflow.SubmitTweenBlock();
            mTweening = true;
        }
    }
    if (mText) {
        if (_globals.mG2D && _globals.mG2D->IsG2DSpawnedInline())
            return;
        if (mWantShown) {
            mText->mTime -= (int)(_dt * 1000.0f);
            if (mText->mTime < 0) {
                ModelessDialog *done = mText;
                mText = done->mNext;
                delete done;
                if (mText)
                    SetupModelessDialog();
                else
                    HideModelessDialog();
            }
        } else {
            SetupModelessDialog();
            ShowModelessDialog();
        }
    } else {
        HideModelessDialog();
    }
}

inline bool MDITarget::IsDuplicate(const UIDialog *dialog)
{
    bool duplicate = false;
    for (ModelessDialog *queued = mText; queued && !duplicate; queued = queued->mNext) {
        if (queued->mBody.compare(dialog->field_0x2c, 0, (u32)-1) == 0 &&
            queued->mTitle.compare(dialog->field_0x30, 0, (u32)-1) == 0)
            duplicate = true;
    }
    return duplicate;
}

// Queues the dialog's text and pictures, unless the same text is waiting already.
void MDITarget::SpawnModelessDialog(UIDialog *dialog)
{
    if (IsDuplicate(dialog))
        return;
    ModelessDialog *queued = new ModelessDialog;
    mCount++;
    queued->mBody = dialog->field_0x2c;
    queued->mTitle = dialog->field_0x30;
    queued->mNext = 0;
    queued->mShader = (ERShader *)dialog->field_0x40;
    queued->mShaderID = dialog->field_0x44;
    queued->mShader2 = (ERShader *)dialog->field_0x48;
    queued->mShader2ID = dialog->field_0x4c;
    if (queued->mShader) {
        queued->mShader->AddRef();
        queued->mShaderID = 0;
    } else if (queued->mShaderID) {
        queued->mShader = (ERShader *)_shaderman.EResourceManager::AddRefAsync(queued->mShaderID);
    }
    if (queued->mShader2) {
        queued->mShader2->AddRef();
        queued->mShader2ID = 0;
    } else if (queued->mShader2ID) {
        queued->mShader2 = (ERShader *)_shaderman.EResourceManager::AddRefAsync(queued->mShader2ID);
    }
    if (dialog->field_0x18 == -1)
        queued->mTime = 1;
    else
        queued->mTime = 2;
    if (dialog->field_0x28)
        queued->field_0x1c = 0.2f;
    else
        queued->field_0x1c = 0.9f;
    AddToList(queued, dialog->field_0x28);
}

void MDITarget::AddToList(ModelessDialog *dialog, bool first)
{
    if (first) {
        ModelessDialog *next = mText;
        mText = dialog;
        dialog->mNext = next;
        mCount = 1;
        while (next) {
            next = next->mNext;
            mCount++;
        }
    } else {
        mCount = 1;
        if (mText == 0) {
            mText = dialog;
            return;
        }
        ModelessDialog *last = mText;
        mCount = 2;
        while (last->mNext) {
            last = last->mNext;
            mCount++;
        }
        last->mNext = dialog;
        dialog->mNext = 0;
    }
}

MDITarget::MDITarget()
    : mText(0), mCount(0), mLoaded(false), mShown(false), mTweening(false), mWantShown(false)
{
    UI_OBJECT_FUNCTORS(MDITarget);
    mBankName = "MDITarget";
    UIObjectBaseInit();
    InstallUpdate((UIUpdateTable::UpdateTablePriority)0x4B);
    InstallGetVariableCommand("MDI_exists");
    InstallGetVariableCommand("MDI_swf_Type");
    InstallGetVariableCommand("MDI_swf_boxWidth");
    InstallGetVariableCommand("MDI_swf_boxHeight1");
    InstallGetVariableCommand("MDI_swf_boxHeight2");
    InstallGetVariableCommand("MDI_swf_boxHeight3");
    InstallSetVariableCommand("MDI_show_callback");
    InstallSetVariableCommand("MDI_hide_callback");
    InstallGetLocalizableCommand("MDI_title");
    InstallGetLocalizableCommand("MDI_body");
    Install2DObject("MDI_icon_shdr", 0x9F93FF74, 0);
    Install2DObject("MDI_icon_bg_shdr", 0x9F93FF74, 0);
    mBoxHeight = 0x80;
    _globals.mScreenManager->LoadUIScreen((UIScreenID)0x41);
}

// Wii's name. Lays the panel out for the first dialog in the queue: the icon and its background,
// the title if there is one, and the text, whose laid out area sets how long the dialog stays.
void MDITarget::SetupModelessDialog()
{
    EVec2 backSize(48.0f, 48.0f);
    EVec2 iconSize(32.0f, 32.0f);
    if (mText->mShader)
        Install2DObject("MDI_icon_shdr", mText->mShader, 0);
    else if (mText->mShaderID)
        Install2DObject("MDI_icon_shdr", mText->mShaderID, 0);
    else
        Install2DObject("MDI_icon_shdr", 0xD2205195, 0);
    if (mText->mShader2) {
        Install2DObject("MDI_icon_bg_shdr", mText->mShader2, 0);
    } else if (mText->mShader2ID) {
        Install2DObject("MDI_icon_bg_shdr", mText->mShader2ID, 0);
    } else {
        iconSize = EVec2(48.0f, 48.0f);
        Install2DObject("MDI_icon_bg_shdr", 0x9F93FF74, 0);
    }
    UIReflow reflow;
    reflow.OpenReflowBlock();
    reflow.Reflow_Id("MDI");
    reflow.Reflow_X(0x61);
    reflow.Reflow_Id("MDI_title");
    reflow.Reflow_FontSizeOverride(12);
    reflow.Reflow_Id("MDI_body");
    reflow.Reflow_FontSizeOverride(12);
    EVec2 iconPos(24.0f - backSize.x * 0.5f + 8.0f, 67.0f);
    EVec2 bodyBounds(428.0f, 94.0f);
    EVec2 bodyPos(24.0f, 24.0f);
    EVec2 titleBounds(0.0f, 0.0f);
    EVec2 titlePos(bodyPos);
    if (mText->mTitle.length()) {
        titleBounds.x = bodyBounds.x;
        titleBounds.y = 22.0f;
        bodyPos.y += 22.0f;
        bodyBounds.y -= 22.0f;
    }
    titlePos.x += 16.0f;
    titleBounds.x -= 16.0f;
    bodyPos.x += 16.0f;
    bodyBounds.x -= 16.0f;
    AptParagraph paragraph;
    EVec4 colour(1.0f, 1.0f, 1.0f, 1.0f);
    EVec2 origin(0.0f, 0.0f);
    paragraph.Build(origin, bodyBounds, 12.0f, colour, AptParagraph::kAlignment0,
                    (u16 *)mText->mBody.c_str());
    f32 height = paragraph.GetParagraphHeight();
    f32 area = paragraph.GetPrintWidth() * height;
    if (area < 3600.0f)
        area = 3600.0f;
    area *= mText->field_0x1c;
    if (mText->mTime > 2)
        mText->mTime = 2;
    mText->mTime *= (int)area;
    if (_globals.mSequenceLots)
        mText->mTime = 500;
    if (mText->mTime > 14400)
        mText->mTime = 14400;
    height += titleBounds.y;
    if (height < backSize.y)
        height = backSize.y;
    EVec2 boxSize(468.0f, height + 24.0f + 16.0f - 64.0f);
    iconPos.y = backSize.y * 0.5f + 22.0f - 8.0f;
    u32 boxHeight = (u32)boxSize.y;
    boxHeight += boxHeight % 2;
    reflow.Reflow_Id("MDI_icon_shdr");
    reflow.Reflow_X((u32)iconPos.x);
    reflow.Reflow_Y((u32)iconPos.y);
    reflow.Reflow_W((u32)iconSize.x);
    reflow.Reflow_H((u32)iconSize.y);
    reflow.Reflow_Id("MDI_icon_bg_shdr");
    reflow.Reflow_X((u32)iconPos.x);
    reflow.Reflow_Y((u32)iconPos.y);
    reflow.Reflow_W((u32)backSize.x);
    reflow.Reflow_H((u32)backSize.y);
    reflow.Reflow_Id("MDI_title");
    reflow.Reflow_X((u32)titlePos.x);
    reflow.Reflow_Y((u32)titlePos.y);
    reflow.Reflow_W((u32)titleBounds.x);
    reflow.Reflow_Id("MDI_body");
    reflow.Reflow_X((u32)bodyPos.x);
    reflow.Reflow_Y((u32)bodyPos.y);
    reflow.Reflow_W((u32)bodyBounds.x);
    mBoxHeight = (u32)((f32)(boxHeight + 0x40) + 2.0f);
    reflow.Reflow_Id("MDI");
    reflow.Reflow_Visibility(true);
    reflow.Reflow_Id("MDI_swf");
    reflow.Reflow_SwfAnimation("a0");
    reflow.SubmitReflowBlock();
}
