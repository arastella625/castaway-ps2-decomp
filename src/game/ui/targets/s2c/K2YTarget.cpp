#include "game/ui/targets/s2c/K2YTarget.h"
#include "common/EGlobal.h"
#include "game/AptViewer.h"
#include "common/StringFunctions.h"
#include "game/ui/core/UIAUDIO.h"
#include "game/ui/core/UIQDTarget.h"
#include "game/ui/core/UIRouter.h"
#include "game/ui/core/UIScreenManager.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"

// See CasListener.h: the s2c unity has this body inline.
inline CasListener::~CasListener()
{
}

// Wii also drops its cursor reference, turns off analog-only navigation and frees its
// WiiMoteToGridInteractor; PS2 does none of those.
K2YTarget::~K2YTarget()
{
    if (mScreenLoaded) {
        _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x17);
        UISimulatorSupport::play_sound(0xa9fa57fc);
        mScreenLoaded = false;
    }
    UIObjectBaseClean();
    CleanupEntry();
    CleanupRouterString();
}

void K2YTarget::CleanupEntry()
{
    if (mEntries) {
        for (int i = 0; i < mNumEntries; i++) {
            if (mEntries[i].field_0x4) {
                SimsAptFreeFunc(mEntries[i].field_0x4);
                mEntries[i].field_0x4 = 0;
                mEntries[i].field_0x4 = 0;
            }
            if (mEntries[i].field_0x0) {
                SimsAptFreeFunc(mEntries[i].field_0x0);
                mEntries[i].field_0x0 = 0;
                mEntries[i].field_0x0 = 0;
            }
        }
        delete[] mEntries;
        mEntries = 0;
    }
    mNumEntries = 0;
    m_currentEntryPtr = 0;
}

void K2YTarget::CleanupRouterString()
{
    if (mRouterString) {
        SimsAptFreeFunc(mRouterString);
        mRouterString = 0;
    }
    mRouterString = 0;
}

// The game copies these from arrays, not literals, so its strcpy calls stay calls.
static const char sLoaded[] = "loaded";
static const char sZero[] = "0";
static const char sOne[] = "1";
static const char sThree[] = "3";
static const char sFour[] = "4";

// Wii: lbl_805D5CF0, the wide string K2Y_space appends.
static const u16 sSpace[] = { '_', 0 };

// Each entry's typed text goes to where the caller reads it.
inline void K2YTarget::CommitEntry()
{
    for (int i = 0; i < mNumEntries; i++)
        ewcscpy(mEntries[i].field_0x8, mEntries[i].field_0x4);
}

inline void K2YTarget::InvokeRouterAcceptCommand()
{
    if (mRouterString) {
        mActive = false;
        _globals.mRouter->SetVariable(mRouterString, "next");
    }
}

inline void K2YTarget::InvokeRouterCancelCommand()
{
    if (mRouterString) {
        mActive = false;
        _globals.mRouter->SetVariable(mRouterString, "prev");
    }
}

// The keys: back deletes a character, add appends a key's UI string up to the entry's
// maximum, space appends '_', enter moves to the next entry or accepts, and exit moves to the
// previous entry or cancels. Wii also has keys for its pointer, which PS2 lacks.
void K2YTarget::SetVariable(const char *name, const char *value)
{
    if (!mActive)
        return;
    if (UIObjectBase::varcmp("K2Y_back", name)) {
        if (m_currentEntryPtr == 0)
            return;
        unsigned int length = ewcslen(m_currentEntryPtr);
        if (length != 0) {
            m_currentEntryPtr[length - 1] = 0;
            UIAUDIO::Instance()->PlaySound(0x048ae94f);
        } else {
            UIAUDIO::Instance()->PlaySound(0x3804219f);
        }
    } else if (UIObjectBase::varcmp("K2Y_add", name)) {
        const u16 *key = _globals.GetNewUIString(value, 0);
        if (key == 0)
            return;
        if (m_currentEntryPtr == 0)
            return;
        if (ewcslen(m_currentEntryPtr) < GetCurrentMaxLength()) {
            ewcscat(m_currentEntryPtr, key);
            UIAUDIO::Instance()->PlaySound(0x374bdcea);
        }
    } else if (UIObjectBase::varcmp("K2Y_space", name)) {
        if (m_currentEntryPtr == 0)
            return;
        ewcscat(m_currentEntryPtr, sSpace);
        UIAUDIO::Instance()->PlaySound(0x374bdcea);
    } else if (UIObjectBase::varcmp("K2Y_enter", name)) {
        int next = mCurrentEntry + 1;
        if (next < mNumEntries) {
            mCurrentEntry = next;
            m_currentEntryPtr = mEntries[next].field_0x4;
        } else {
            CommitEntry();
            InvokeRouterAcceptCommand();
        }
        UIAUDIO::Instance()->PlaySound(0x374bdcea);
    } else if (UIObjectBase::varcmp("K2Y_exit", name)) {
        if (mCurrentEntry > 0) {
            int previous = mCurrentEntry - 1;
            mCurrentEntry = previous;
            m_currentEntryPtr = mEntries[previous].field_0x4;
        } else {
            InvokeRouterCancelCommand();
        }
        UIAUDIO::Instance()->PlaySound(0x374bdcea);
    }
}

// K2Y_kb<row>_<column> asks for twelve key states as a string of 0s and 1s, lowest bit first.
// The name is cut in place (the byte after the row) so that each number scans on its own.
int K2YTarget::GetVariable(const char *name)
{
    char *text = (char *)SimsAptMalloc(0x40);
    text[0] = 0;
    if (UIObjectBase::varcmp("K2Y_exists", name)) {
        strcpy(text, sLoaded);
    } else {
        if (!mActive)
            return (int)text;
        if (UIObjectBase::varcmp("K2Y_player_num", name)) {
            Snprintf(text, 0x40, "%d", 0);
        } else if (UIObjectBase::varcmp("K2Y_name_length", name)) {
            unsigned int length = ewcslen(m_currentEntryPtr);
            Snprintf(text, 0x40, "%d", length);
        } else if (UIObjectBase::varcmp("K2Y_get_max_length", name)) {
            Snprintf(text, 0x40, "%d", GetCurrentMaxLength());
        } else if (UIObjectBase::varcmp("K2Y_at_maximum_length", name)) {
            int atMaximum = 0;
            if (ewcslen(m_currentEntryPtr) + 1 > GetCurrentMaxLength())
                atMaximum = 1;
            Snprintf(text, 0x40, "%d", atMaximum);
        } else if (strncmp("K2Y_kb", name, 6) == 0) {
            int row = 0;
            int column = 0;
            char *rowText = (char *)name + 6;
            rowText[1] = 0;
            Sscanf(rowText, "%d", &row);
            Sscanf(name + 11, "%d", &column);
            int bits = GetKeybits(row, column);
            for (int i = 0; i < 12; i++) {
                int bit = bits & 1;
                bits >>= 1;
                strcat(text, !bit ? sZero : sOne);
            }
            text[12] = 0;
        } else if (UIObjectBase::varcmp("K2Y_mode", name)) {
            switch (mMode) {
            case 0:
                strcpy(text, sZero);
                break;
            case 2:
                strcpy(text, sThree);
                break;
            case 1:
                strcpy(text, sFour);
                break;
            }
        }
    }
    strlen(text);
    text[0x3f] = 0;
    return (int)text;
}

int K2YTarget::GetLocalizable(const char *name)
{
    u16 *text = (u16 *)SimsAptMalloc(0x2000);
    text[0] = 0;
    if (!mActive)
        return (int)text;
    if (UIObjectBase::varcmp("K2Y_title", name)) {
        char *title = mEntries[mCurrentEntry].field_0x0;
        if (title)
            ewcscpy(text, _globals.GetNewUIString(title, 0));
    } else if (UIObjectBase::varcmp("K2Y_current_entry", name)) {
        ewcscpy(text, _globals.GetNewUIString("k2y_current_entry", 0));
    } else if (UIObjectBase::varcmp("K2Y_first_name", name)) {
        ewcscpy(text, _globals.GetNewUIString("k2y_first_name", 0));
    } else if (UIObjectBase::varcmp("K2Y_last_name", name)) {
        ewcscpy(text, _globals.GetNewUIString("k2y_last_name", 0));
    }
    ewcslen(text);
    UIQDTarget::UIQDSubstitutionStrings(text);
    ewcslen(text);
    u16 *result = (u16 *)SimsAptMalloc((ewcslen(text) + 1) * sizeof(u16));
    ewcscpy(result, text);
    SimsAptFreeFunc(text);
    return (int)result;
}
unsigned int K2YTarget::GetCurrentMaxLength()
{
    return mEntries[mCurrentEntry].mMaxLength;
}