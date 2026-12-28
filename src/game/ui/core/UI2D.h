#ifndef GAME_UI_CORE_UI2D_H
#define GAME_UI_CORE_UI2D_H

#pragma interface

#include "common/types.h"
#include "game/ui/core/UITables.h"

class EResource;
class ERShader;

class UI2DRecord {
public:
    UI2DRecord *mPrev;   // 0x00
    UI2DRecord *mNext;   // 0x04
    const char *mName;   // 0x08
    u32 mShaderId;       // 0x0c
    int mState;          // 0x10  which of a several-state shader's states
    const char *mBank;   // 0x14
    ERShader *mShader;   // 0x18  0 until it has loaded
    int mLoading;        // 0x1c  asked for and not loaded yet
    int mStatePending;   // 0x20  mState isn't showing yet
    u32 mStateId;        // 0x24  a shader of its own for mState, let go with the record
    int field_0x28;      // 0x28
    // vptr                 0x2c

    UI2DRecord()
        : mPrev(0), mNext(0), mName(0), mShaderId(0), mState(0), mBank(0), mShader(0),
          mLoading(0), mStatePending(0), mStateId(0), field_0x28(0)
    {
    }
    virtual ~UI2DRecord();
};

// Wii: UI2D, the singleton that lends the UI's 2D objects (icons) their shaders by name. PS2
// vtable 0x4C5608.
class UI2D : public UIRecordList<UI2DRecord> {
public:
    static UI2D *s_pInstance; // 0x492918, Wii's name
    // Wii keeps it as a function; PS2 inlines it.
    static UI2D *Instance()
    {
        if (s_pInstance == 0)
            s_pInstance = new UI2D;
        return s_pInstance;
    }

    typedef UI2DRecord Record;
    EResource *mDefaultShader; // 0x0c  0x9F93FF74; name ours
    // vptr                       0x10

    UI2D();          // 0x27A020
    virtual ~UI2D(); // 0x27A108
    // Return type from the Wii's UIObjectBase::Install2DObject, which returns its result.
    int InstallEntry(const char *name, u32 shader, const char *bank, int a); // 0x27A1D0
    // Wii: the overload taking a shader resource (Install2DObject(const char *, ERShader *, int)).
    int InstallEntry(const char *name, class ERShader *shader, const char *bank, int a); // 0x27A268
    Record *FindEntry(const char *name);        // 0x27A310
    int UnInstallEntry(const char *name);       // 0x27A3C0
    int UnInstallAllEntries(const char *bank);  // 0x27A488
    bool ContainsEntry(const char *name);       // 0x27A4F8
    void AddEntry(const char *name, u32 shaderId, ERShader *shader, const char *bank, int a); // 0x2726D0
    void RemoveEntry(Record *record);           // 0x272818

    // Wii's name. The shader to draw, or the default one until it is ready.
    ERShader *GetShader(const char *name);      // 0x272958

    // FindEntry's body: the other functions inline it.
    Record *Find(const char *name)
    {
        Record *record;
        for (record = mHead; record != 0; record = record->mNext) {
            if (record->mName == name || strcmp(record->mName, name) == 0) {
                break;
            }
        }
        if (record)
            MoveToFront(record);
        return record;
    }
};

#endif
