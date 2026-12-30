#include "game/ui/targets/s2c/K2YTarget.h"
#include "common/ERQuickdata.h"
#include "common/EGlobal.h"
#include "game/simulator/core/Interaction.h"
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

K2YTarget::K2YTarget() : mScreenLoaded(false)
{
    UI_OBJECT_FUNCTORS(K2YTarget);
    mBankName = "K2YTarget";
    UIObjectBaseInit();
    mMode = 0;
    mEntries = 0;
    mNumEntries = 1;
    m_currentEntryPtr = 0;
    mRouterString = 0;
    mActive = false;
    InstallCommandsAndTests();
}

void K2YTarget::InstallCommandsAndTests()
{
    InstallGetVariableCommand("K2Y_exists");
    InstallGetVariableCommand("K2Y_name_length");
    InstallGetVariableCommand("K2Y_get_max_length");
    InstallGetVariableCommand("K2Y_player_num");
    InstallGetVariableCommand("K2Y_mode");
    InstallGetVariableCommand("K2Y_kb0_row0");
    InstallGetVariableCommand("K2Y_kb0_row1");
    InstallGetVariableCommand("K2Y_kb0_row2");
    InstallGetVariableCommand("K2Y_kb0_row3");
    InstallGetVariableCommand("K2Y_kb1_row0");
    InstallGetVariableCommand("K2Y_kb1_row1");
    InstallGetVariableCommand("K2Y_kb1_row2");
    InstallGetVariableCommand("K2Y_kb1_row3");
    InstallGetVariableCommand("K2Y_kb2_row0");
    InstallGetVariableCommand("K2Y_kb2_row1");
    InstallGetVariableCommand("K2Y_kb2_row2");
    InstallGetVariableCommand("K2Y_kb2_row3");
    InstallGetLocalizableCommand("K2Y_title");
    InstallGetLocalizableCommand("K2Y_first_name");
    InstallGetLocalizableCommand("K2Y_last_name");
    InstallSetVariableCommand("K2Y_back");
    InstallSetVariableCommand("K2Y_add");
    InstallSetVariableCommand("K2Y_space");
    InstallSetVariableCommand("K2Y_enter");
    InstallSetVariableCommand("K2Y_exit");
    InstallAudio("K2Y_UI_BROWSE_KBD_SAMPLE", 0xCB2FA7CD);
    InstallAudio("K2Y_UI_BACK_SAMPLE", 0x048AE94F);
    InstallAudio("K2Y_UI_SELECT_SAMPLE", 0x374BDCEA);
    InstallAudio("K2Y_UI_OUT_OF_BOUNDS_SAMPLE", 0x6E2778B7);
    InstallAudio("K2Y_UI_CANCEL_SAMPLE", 0x2AAFF358);
    InstallAudio("K2Y_UI_ROLLOVER_SAMPLE", 0x4EDE7DC2);
    InstallAudio("K2Y_UI_OPEN_SAMPLE", 0xCD34ABDC);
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

// Wii: lbl_805D5CEC and lbl_805D5CF0. K2Y_space appends the second.
static const u16 sBlank[] = { ' ', 0 };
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
static const char sKeyPrefix[] = "k2y_";
static const u16 sLess[] = { '<', 0 };
static const u16 sGreater[] = { '>', 0 };
static const u16 sDollar[] = { '$', 0 };

// One bit per key of the row and column's twelve, key 11 first: set when the key's UI
// string k2y_<row><column><key> is one character and not a space, '_', '<', '>' or '$'.
int K2YTarget::GetKeybits(int row, int column)
{
    char prefix[0x20];
    char number[0x20];
    char key[0x20];
    int bits = 0;
    strcpy(prefix, sKeyPrefix);
    Snprintf(number, 0x20, "%1d", row);
    number[0x1f] = 0;
    strcat(prefix, number);
    Snprintf(number, 0x20, "%1d", column);
    number[0x1f] = 0;
    strcat(prefix, number);
    BString2 text;
    for (int i = 11; i >= 0; i--) {
        strcpy(key, prefix);
        Snprintf(number, 0x20, "%2.2d", i);
        number[0x1f] = 0;
        strcat(key, number);
        text = _globals.GetNewUIString(key, 0);
        bits <<= 1;
        if (text.length() == 1 && text.compare(sSpace, 0) && text.compare(sBlank, 0) &&
            text.compare(sLess, 0) && text.compare(sGreater, 0) && text.compare(sDollar, 0))
            bits |= 1;
    }
    return bits;
}
// At most ten entries. The first gets the caller's maximum length, the others maximum 2. The
// Wii also takes the cursor here; PS2 has none.
void K2YTarget::StartUp(KeyboardWorkOrder *orders, int count, K2Y_INPUT_MAXIMUM maximum)
{
    if (count < 1)
        return;
    if (count > 10)
        count = 10;
    CleanupEntry();
    mNumEntries = count;
    mMode = 0;
    mCurrentEntry = 0;
    mEntries = new KeyboardInputItem[count];
    for (int i = 0; i < count; i++) {
        if (i == 0)
            mEntries[i].mMaxLength = CalculateMaxLengthFromEnum(maximum);
        else
            mEntries[i].mMaxLength = CalculateMaxLengthFromEnum((K2Y_INPUT_MAXIMUM)2);
        char *name = orders[i].mName;
        mEntries[i].field_0x0 = (char *)SimsAptMalloc(strlen(name) + 1);
        strcpy(mEntries[i].field_0x0, name);
        mEntries[i].field_0x4 = (u16 *)SimsAptMalloc(0x28);
        if (ewcslen(orders[i].mText) < 0x13)
            ewcscpy(mEntries[i].field_0x4, orders[i].mText);
        else
            ewcscpy(mEntries[i].field_0x4, EmptyString);
        mEntries[i].field_0x8 = orders[i].mResult;
    }
    m_currentEntryPtr = mEntries[0].field_0x4;
    if (!mScreenLoaded) {
        _globals.mScreenManager->LoadUIScreen((UIScreenID)0x17);
        UISimulatorSupport::play_sound(0x649e20f6);
        mScreenLoaded = true;
    }
    mActive = true;
}

u16 *K2YTarget::GetCurrentEntry()
{
    if (m_currentEntryPtr)
        return m_currentEntryPtr;
    return EmptyString;
}

// A first name's and a last name's limits. Languages 2, 5 to 7, 9 and 10 get shorter ones.
unsigned int K2YTarget::CalculateMaxLengthFromEnum(K2Y_INPUT_MAXIMUM maximum)
{
    if (maximum == 0) {
        switch (_quickdataman.GetCurrentLanguage()) {
        case 2:
        case 5:
        case 6:
        case 7:
        case 9:
        case 10:
            return 8;
        default:
            return 15;
        }
    }
    if (maximum == 1) {
        switch (_quickdataman.GetCurrentLanguage()) {
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 9:
        case 10:
            return 10;
        default:
            return 15;
        }
    }
    return 15;
}

K2YTarget::KeyboardWorkOrder::KeyboardWorkOrder()
{
    mName = 0;
    mText = 0;
    mResult = 0;
}

void K2YTarget::KeyboardWorkOrder::Initialize(char *name, const u16 *text, u16 *result)
{
    mName = name;
    mText = text;
    mResult = result;
}

void K2YTarget::SetRouterCompletionString(char *command)
{
    if (command) {
        CleanupRouterStringInline();
        mRouterString = (char *)SimsAptMalloc(strlen(command) + 1);
        strcpy(mRouterString, command);
    }
}
