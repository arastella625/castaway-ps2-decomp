#ifndef GAME_UI_TARGETS_S2C_K2YTARGET_H
#define GAME_UI_TARGETS_S2C_K2YTARGET_H

#pragma interface

#include "common/types.h"
#include "game/AptViewer.h"
#include "game/cas/CasListener.h"
#include "game/statemachine/UIObjectBase.h"

// Wii: K2YTarget, the on-screen keyboard in s2c ("K2Y"). PS2 vtable 0x4CE4A0: the destructor
// (0x2A53D8) stores it at +0x84 and its CasListener vtable (0x4CE438, which overrides only the
// destructor) at 0x88 + 4; Update and Draw are UIObjectBase's. The fields are the Wii
// constructor's less 0x1C, with the byte flags as 4-byte bools. Names ours.
class K2YTarget : public UIObjectBase, public CasListener {
public:
    // Wii: K2Y_INPUT_MAXIMUM, which CalculateMaxLengthFromEnum turns into a length. Values unread.
    enum K2Y_INPUT_MAXIMUM { };

    // Wii: K2YTarget::KeyboardWorkOrder, 0xC bytes, what a caller fills in for each entry.
    struct KeyboardWorkOrder {
        char *mName;         // 0x0  the entry's title string name
        const u16 *mText;    // 0x4  the starting text, used when under 19 characters
        u16 *mResult;        // 0x8  where CommitEntry copies the typed text

        KeyboardWorkOrder();                                         // 0x2BCE18
        void Initialize(char *name, const u16 *text, u16 *result);   // 0x2BCE38
    };

    // Wii: K2YTarget::KeyboardInputItem, 0x10 bytes, made with new[]. Its destructor is empty,
    // but declared: delete[] still walks the array (CleanupEntry).
    class KeyboardInputItem {
    public:
        char *field_0x0; // 0x0  from SimsAptMalloc
        u16 *field_0x4;  // 0x4  from SimsAptMalloc: the text being typed (m_currentEntryPtr)
        u16 *field_0x8;  // 0x8  where CommitEntry copies it
        unsigned int mMaxLength; // 0xc  in characters (GetCurrentMaxLength)

        KeyboardInputItem() : field_0x0(0), field_0x4(0), field_0x8(0) {}
        ~KeyboardInputItem() {}
    };

    int mMode;                   // 0x90  Wii 0xAC: GetVariable's K2Y_mode, 0 to 2; StartUp clears it
    KeyboardInputItem *mEntries; // 0x94  Wii 0xB0
    int mNumEntries;             // 0x98  Wii 0xB4
    int mCurrentEntry;           // 0x9c  Wii 0xB8: index into mEntries
    bool mActive;                // 0xa0  Wii 0xBC: GetLocalizable answers only while set
    bool mScreenLoaded;          // 0xa4  Wii 0xBD: the keyboard screen (0x17) is up
    char *mRouterString;         // 0xa8  Wii 0xC0, from SimsAptMalloc

    // Wii: m_currentEntryPtr, the text being typed (GetVariable takes its ewcslen); cleared with
    // the entries.
    static u16 *m_currentEntryPtr; // 0x499800

    K2YTarget();                                                   // 0x2A4B60
    virtual ~K2YTarget();                                          // 0x2A53D8
    virtual void SetVariable(const char *name, const char *value); // 0x2A5688
    virtual int GetVariable(const char *name);                     // 0x2A5A18, a char *
    virtual int GetLocalizable(const char *name);                  // 0x2A5CB8, a u16 *

    void InstallCommandsAndTests();      // 0x2A4FC8  Wii's name
    int GetKeybits(int a, int b);        // 0x2A5E40
    unsigned int GetCurrentMaxLength(); // 0x2BD220
    static u16 *GetCurrentEntry();      // 0x2BD200
    unsigned int CalculateMaxLengthFromEnum(K2Y_INPUT_MAXIMUM maximum); // 0x2BD178
    void SetRouterCompletionString(char *text);                    // 0x2BD0F8
    void StartUp(KeyboardWorkOrder *orders, int count, K2Y_INPUT_MAXIMUM maximum); // 0x2A6030
    void CommitEntry();                // PS2 inlines it in SetVariable
    void InvokeRouterAcceptCommand();  // PS2 inlines it in SetVariable
    void InvokeRouterCancelCommand();  // PS2 inlines it in SetVariable
    void CleanupEntry();        // 0x2A5568
    void CleanupRouterString(); // 0x2BD0B0
    void CleanupRouterStringInline()
    {
        if (mRouterString) {
            SimsAptFreeFunc(mRouterString);
            mRouterString = 0;
        }
        mRouterString = 0;
    }
};

// Wii: EmptyString, the text an entry gets when its starting text is too long.
extern u16 *EmptyString; // 0x499804

#endif
