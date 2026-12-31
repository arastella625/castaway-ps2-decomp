#ifndef GAME_UI_CORE_UITABLES_H
#define GAME_UI_CORE_UITABLES_H

#pragma interface

#include "common/types.h"
#include "game/ui/core/CommandTable.h"

class CUnlockDisplay;
class ERC;
class ERShader;

// Wii: structDrawCBparams, what a draw callback gets: the box, and the two colours of
// AptParagraph::Draw (KPKTarget::DrawUserText). Names ours.
struct structDrawCBparams {
    struct EVec2 *mMin;      // 0x0
    struct EVec2 *mMax;      // 0x4
    struct EVec4 *mMultiply; // 0x8
    struct EVec4 *mAdd;      // 0xc
};

// The UI's tables. Each is two doubly linked lists of records, the ones in use and the free
// ones, and its constructor makes every record it will ever hold. The Wii has the same code
// once per table, as AddRecord, RemoveRecord and so on; on PS2 those are inlined, so they're
// written once here. The class and its member names are ours, apart from AddRecord and
// RemoveRecord. Every table's vptr follows the three words.
template <class R>
class UIRecordList {
public:
    R *mHead; // 0x00
    R *mTail; // 0x04
    R *mFree; // 0x08

    // Every record of a table, from the constructor.
    void MakeRecords(int count)
    {
        R *previous = 0;
        for (int i = 0; i < count; i++) {
            R *record = new R;
            if (mFree == 0) {
                mFree = record;
            } else {
                previous->mNext = record;
                record->mPrev = previous;
            }
            previous = record;
        }
    }
    void DeleteRecords()
    {
        R *record = mFree;
        if (mHead) {
            mTail->mNext = mFree;
            mFree->mPrev = mTail;
            record = mHead;
        }
        do {
            R *next = record->mNext;
            delete record;
            record = next;
        } while (record);
    }
    R *TakeFree()
    {
        R *record = mFree;
        mFree = record->mNext;
        if (mFree)
            mFree->mPrev = 0;
        return record;
    }
    void Append(R *record)
    {
        if (mHead == 0) {
            mHead = record;
            record->mPrev = 0;
            mTail = record;
            record->mNext = 0;
        } else {
            mTail->mNext = record;
            record->mPrev = mTail;
            mTail = record;
            record->mNext = 0;
        }
    }
    // RemoveRecord's first half: the record goes to the front of the free list, where mFree
    // then finds it to clear.
    void Unlink(R *record)
    {
        if (record->mPrev)
            record->mPrev->mNext = record->mNext;
        if (record->mNext)
            record->mNext->mPrev = record->mPrev;
        if (mHead == record)
            mHead = record->mNext;
        if (mTail == record)
            mTail = record->mPrev;
        record->mPrev = 0;
        record->mNext = 0;
        if (mFree == 0) {
            mFree = record;
        } else {
            record->mNext = mFree;
            mFree->mPrev = record;
            mFree = record;
        }
    }
    // A record that's looked up moves to the front of the list.
    void MoveToFront(R *record)
    {
        if (record != mHead) {
            if (record == mTail)
                mTail = record->mPrev;
            else
                record->mNext->mPrev = record->mPrev;
            record->mPrev->mNext = record->mNext;
            record->mPrev = 0;
            record->mNext = mHead;
            mHead->mPrev = record;
            mHead = record;
        }
    }
};


class GetVariableCommandTableRecord {
public:
    GetVariableCommandTableRecord *mPrev; // 0x00
    GetVariableCommandTableRecord *mNext; // 0x04
    const char *mName;  // 0x08
    CBFunctor1wRet<const char *, char *> *mFunctor; // 0x0c
    // vptr                0x10

    GetVariableCommandTableRecord() : mPrev(0), mNext(0), mName(0), mFunctor(0) {}
    virtual ~GetVariableCommandTableRecord();
};

// Wii: GetVariableCommandTable, the commands UIRouter::GetVariable passes a name to.
// PS2 vtable 0x4C5698.
class GetVariableCommandTable : public UIRecordList<GetVariableCommandTableRecord> {
public:
    static GetVariableCommandTable *s_pInstance; // 0x492930, Wii's name
    // Wii keeps it as a function; PS2 inlines it.
    static GetVariableCommandTable *Instance()
    {
        if (s_pInstance == 0)
            s_pInstance = new GetVariableCommandTable;
        return s_pInstance;
    }

    typedef GetVariableCommandTableRecord Record;
    typedef CBFunctor1wRet<const char *, char *> Functor;
    // vptr 0x0c

    GetVariableCommandTable(); // 0x27B220
    virtual ~GetVariableCommandTable(); // 0x27B2D0
    // 1 when it's installed; 0 when the table is full or has the name already.
    int InstallCommand(const char *name, Functor &functor); // 0x27B380
    // Removes every command bound to the functor (UIObjectBaseClean); 1 when there was one.
    int UnInstallAllCommands(Functor &functor); // 0x27B450

    // Inlined on PS2.
    char *ExecuteCommand(const char *key, const char *name)
    {
        for (Record *node = mHead; node != 0; node = node->mNext) {
            if (strcmp(node->mName, key) == 0) {
                MoveToFront(node);
                return (*node->mFunctor)(name);
            }
        }
        strstr(key, "_exists");
        return 0;
    }

    void AddRecord(const char *name, Functor &functor)
    {
        Record *record = TakeFree();
        Append(record);
        record->mName = name;
        record->mFunctor = &functor;
    }
    void RemoveRecord(Record *record)
    {
        Unlink(record);
        mFree->mName = 0;
        mFree->mFunctor = 0;
    }
};

class SetVariableCommandTableRecord {
public:
    SetVariableCommandTableRecord *mPrev; // 0x00
    SetVariableCommandTableRecord *mNext; // 0x04
    const char *mName;  // 0x08
    CBFunctor2<const char *, const char *> *mFunctor; // 0x0c
    // vptr                0x10

    SetVariableCommandTableRecord() : mPrev(0), mNext(0), mName(0), mFunctor(0) {}
    virtual ~SetVariableCommandTableRecord();
};

// Wii: SetVariableCommandTable, the commands UIRouter::SetVariable passes a name and a value to.
// PS2 vtable 0x4C5680.
class SetVariableCommandTable : public UIRecordList<SetVariableCommandTableRecord> {
public:
    static SetVariableCommandTable *s_pInstance; // 0x492934, Wii's name
    // Wii keeps it as a function; PS2 inlines it.
    static SetVariableCommandTable *Instance()
    {
        if (s_pInstance == 0)
            s_pInstance = new SetVariableCommandTable;
        return s_pInstance;
    }

    typedef SetVariableCommandTableRecord Record;
    typedef CBFunctor2<const char *, const char *> Functor;
    // vptr 0x0c

    SetVariableCommandTable(); // 0x27B500
    virtual ~SetVariableCommandTable(); // 0x27B5B0
    // 1 when it's installed; 0 when the table is full or has the name already.
    int InstallCommand(const char *name, Functor &functor); // 0x27B660
    // Removes every command bound to the functor (UIObjectBaseClean); 1 when there was one.
    int UnInstallAllCommands(Functor &functor); // 0x27B820

    // Inlined on PS2.
    void ExecuteCommand(const char *key, const char *name, const char *value)
    {
        for (Record *node = mHead; node != 0; node = node->mNext) {
            if (strcmp(node->mName, key) == 0) {
                MoveToFront(node);
                (*node->mFunctor)(name, value);
                return;
            }
        }
    }
    int UnInstallCommand(const char *name); // 0x27B730

    void AddRecord(const char *name, Functor &functor)
    {
        Record *record = TakeFree();
        Append(record);
        record->mName = name;
        record->mFunctor = &functor;
    }
    void RemoveRecord(Record *record)
    {
        Unlink(record);
        mFree->mName = 0;
        mFree->mFunctor = 0;
    }
};

class GetLocalizableCommandTableRecord {
public:
    GetLocalizableCommandTableRecord *mPrev; // 0x00
    GetLocalizableCommandTableRecord *mNext; // 0x04
    const char *mName;  // 0x08
    CBFunctor1wRet<const char *, u16 *> *mFunctor; // 0x0c
    // vptr                0x10

    GetLocalizableCommandTableRecord() : mPrev(0), mNext(0), mName(0), mFunctor(0) {}
    virtual ~GetLocalizableCommandTableRecord();
};

// Wii: GetLocalizableCommandTable, the commands the text variables are looked up in.
// PS2 vtable 0x4C5668.
class GetLocalizableCommandTable : public UIRecordList<GetLocalizableCommandTableRecord> {
public:
    static GetLocalizableCommandTable *s_pInstance; // 0x492938, Wii's name
    // Wii keeps it as a function; PS2 inlines it.
    static GetLocalizableCommandTable *Instance()
    {
        if (s_pInstance == 0)
            s_pInstance = new GetLocalizableCommandTable;
        return s_pInstance;
    }

    typedef GetLocalizableCommandTableRecord Record;
    typedef CBFunctor1wRet<const char *, u16 *> Functor;
    // vptr 0x0c

    GetLocalizableCommandTable(); // 0x27B8D8
    virtual ~GetLocalizableCommandTable(); // 0x27B988
    // 1 when it's installed; 0 when the table is full or has the name already.
    int InstallCommand(const char *name, Functor &functor); // 0x27BA38
    // Removes every command bound to the functor (UIObjectBaseClean); 1 when there was one.
    int UnInstallAllCommands(Functor &functor); // 0x27BB08
    u16 *ExecuteCommand(const char *key, const char *name); // 0x27BBB8

    void AddRecord(const char *name, Functor &functor)
    {
        Record *record = TakeFree();
        Append(record);
        record->mName = name;
        record->mFunctor = &functor;
    }
    void RemoveRecord(Record *record)
    {
        Unlink(record);
        mFree->mName = 0;
        mFree->mFunctor = 0;
    }
};

class UpdateTableRecord {
public:
    UpdateTableRecord *mPrev; // 0x00
    UpdateTableRecord *mNext; // 0x04
    int mPriority;            // 0x08
    CBFunctor0 *mFunctor;     // 0x0c
    const char *mBank;        // 0x10
    // vptr                      0x14

    UpdateTableRecord() : mPrev(0), mNext(0), mPriority(0x4b), mFunctor(0), mBank(0) {}
    virtual ~UpdateTableRecord();
};

// Wii: UIUpdateTable, the functors UIObjectBase::Update runs each frame, the lowest priority
// first. PS2 vtable 0x4C5650.
class UIUpdateTable : public UIRecordList<UpdateTableRecord> {
public:
    static UIUpdateTable *s_pInstance; // 0x492F40, Wii's name
    // Wii keeps it as a function; PS2 inlines it (UI3D's constructor and destructor).
    static UIUpdateTable *Instance()
    {
        if (s_pInstance == 0)
            s_pInstance = new UIUpdateTable;
        return s_pInstance;
    }

    typedef UpdateTableRecord Record;
    enum UpdateTablePriority { };
    // vptr 0x0c

    UIUpdateTable();          // 0x280568
    virtual ~UIUpdateTable(); // 0x280628
    int InstallEntry(UpdateTablePriority priority, CBFunctor0 &functor, const char *bank); // 0x2806D8
    int UnInstallEntry(CBFunctor0 &functor); // 0x2807D8
    // Priorities over 0x32 run before Flash does, the rest after.
    void ExecuteUpdatesPreFlash();  // 0x280898
    void ExecuteUpdatesPostFlash(); // 0x2808F8

    void AddRecord(UpdateTablePriority priority, CBFunctor0 &functor, const char *bank)
    {
        Record *record = TakeFree();
        record->mFunctor = &functor;
        record->mBank = bank;
        record->mPriority = priority;
        if (mHead == 0) {
            mHead = record;
            record->mPrev = 0;
            mTail = record;
            record->mNext = 0;
            return;
        }
        bool added = false;
        for (Record *node = mHead; !added && node != 0; node = node->mNext) {
            if (priority < node->mPriority) {
                record->mPrev = node->mPrev;
                if (node->mPrev) {
                    node->mPrev->mNext = record;
                } else {
                    mHead = record;
                    record->mPrev = 0;
                }
                record->mNext = node;
                node->mPrev = record;
                added = true;
            } else if (node->mNext == 0) {
                node->mNext = record;
                record->mPrev = node;
                mTail = record;
                record->mNext = 0;
                added = true;
            }
        }
    }
    void RemoveRecord(Record *record)
    {
        Unlink(record);
        mFree->mPriority = 0x4b;
        mFree->mFunctor = 0;
        mFree->mBank = 0;
    }
};

class DrawTableRecord {
public:
    DrawTableRecord *mPrev;      // 0x00
    DrawTableRecord *mNext;      // 0x04
    int mPriority;               // 0x08
    CBFunctor1<ERC *> *mFunctor; // 0x0c
    const char *mBank;           // 0x10
    // vptr                         0x14

    DrawTableRecord() : mPrev(0), mNext(0), mPriority(0x4b), mFunctor(0), mBank(0) {}
    virtual ~DrawTableRecord();
};

// Wii: UIDrawTable, the functors run to draw, the highest priority first. PS2 vtable 0x4C5638.
class UIDrawTable : public UIRecordList<DrawTableRecord> {
public:
    static UIDrawTable *s_pInstance; // 0x492940, Wii's name
    // Wii keeps it as a function; PS2 inlines it.
    static UIDrawTable *Instance()
    {
        if (s_pInstance == 0)
            s_pInstance = new UIDrawTable;
        return s_pInstance;
    }

    typedef DrawTableRecord Record;
    enum DrawTablePriority { };
    // vptr 0x0c

    UIDrawTable();          // 0x27C2A8
    virtual ~UIDrawTable(); // 0x27C368
    int InstallEntry(DrawTablePriority priority, CBFunctor1<ERC *> &functor, const char *bank); // 0x27C418
    int UnInstallEntry(CBFunctor1<ERC *> &functor); // 0x27C518
    void ExecuteDrawsPreFlash(ERC *rc); // 0x27C5D8
    void ExecuteDrawsPostFlash(ERC *rc); // 0x27C638

    void AddRecord(DrawTablePriority priority, CBFunctor1<ERC *> &functor, const char *bank)
    {
        Record *record = TakeFree();
        record->mFunctor = &functor;
        record->mBank = bank;
        record->mPriority = priority;
        if (mHead == 0) {
            mHead = record;
            record->mPrev = 0;
            mTail = record;
            record->mNext = 0;
            return;
        }
        bool added = false;
        for (Record *node = mHead; !added && node != 0; node = node->mNext) {
            if (node->mPriority < priority) {
                record->mPrev = node->mPrev;
                if (node->mPrev) {
                    node->mPrev->mNext = record;
                } else {
                    mHead = record;
                    record->mPrev = 0;
                }
                record->mNext = node;
                node->mPrev = record;
                added = true;
            } else if (node->mNext == 0) {
                node->mNext = record;
                record->mPrev = node;
                mTail = record;
                record->mNext = 0;
                added = true;
            }
        }
    }
    void RemoveRecord(Record *record)
    {
        Unlink(record);
        mFree->mPriority = 0x4b;
        mFree->mFunctor = 0;
        mFree->mBank = 0;
    }
};

class UserDrawCBTableRecord {
public:
    typedef CBFunctor2<ERC *, structDrawCBparams *> Functor;
    UserDrawCBTableRecord *mPrev; // 0x00
    UserDrawCBTableRecord *mNext; // 0x04
    const char *mName;            // 0x08
    Functor *mFunctor;            // 0x0c  the table owns it
    const char *mBank;            // 0x10
    // vptr                          0x14

    UserDrawCBTableRecord() : mPrev(0), mNext(0), mName(0), mFunctor(0), mBank(0) {}
    virtual ~UserDrawCBTableRecord();
};

// Wii: UIUserDrawCBTable, the draw callbacks of the movie's own drawn parts, by name. PS2
// vtable 0x4C5620.
class UIUserDrawCBTable : public UIRecordList<UserDrawCBTableRecord> {
public:
    static UIUserDrawCBTable *s_pInstance; // 0x492F44, Wii's name
    // Wii keeps it as a function; PS2 inlines it.
    static UIUserDrawCBTable *Instance()
    {
        if (s_pInstance == 0)
            s_pInstance = new UIUserDrawCBTable;
        return s_pInstance;
    }

    typedef UserDrawCBTableRecord Record;
    typedef UserDrawCBTableRecord::Functor Functor;
    // vptr 0x0c

    UIUserDrawCBTable();          // 0x280950
    virtual ~UIUserDrawCBTable(); // 0x280A00
    // Takes the functor, which it deletes when it can't add it.
    int InstallEntry(const char *name, Functor *functor, const char *bank); // 0x280AA8
    int UnInstallAllName(const char *bank);            // 0x280B68
    Record *FindEntry(const char *name);               // 0x280C80
    void ExecuteCallback(ERC *rc, const char *name);   // 0x280CD8

    // FindEntry's body, which ExecuteCallback inlines.
    Record *Find(const char *name)
    {
        Record *record;
        for (record = mHead; record != 0; record = record->mNext) {
            if (record->mName == name || strcmp(record->mName, name) == 0)
                break;
        }
        return record;
    }
    void AddRecord(const char *name, Functor *functor, const char *bank)
    {
        Record *record = TakeFree();
        record->mName = name;
        record->mFunctor = functor;
        record->mBank = bank;
        Append(record);
    }
    void RemoveRecord(Record *record)
    {
        Unlink(record);
        if (mFree->mFunctor) {
            delete mFree->mFunctor;
            mFree->mFunctor = 0;
        }
        mFree->mBank = 0;
    }
};

class UI3DRecord {
public:
    UI3DRecord *mPrev;        // 0x00
    UI3DRecord *mNext;        // 0x04
    const char *mName;        // 0x08
    u32 field_0xc;            // 0x0c
    u32 field_0x10;           // 0x10
    u32 field_0x14;           // 0x14
    const char *mBank;        // 0x18
    CUnlockDisplay *mDisplay; // 0x1c
    int field_0x20;           // 0x20
    // vptr                      0x24

    UI3DRecord()
        : mPrev(0), mNext(0), mName(0), field_0xc(0), field_0x10(0), field_0x14(0), mBank(0),
          mDisplay(0), field_0x20(0)
    {
    }
    virtual ~UI3DRecord();
};

// Wii: UI3D, the 3D models in the UI, by name. PS2 vtable 0x4C55D8.
class UI3D : public UIRecordList<UI3DRecord> {
public:
    static UI3D *s_pInstance; // 0x49291C, Wii's name
    // Wii keeps it as a function; PS2 inlines it.
    static UI3D *Instance()
    {
        if (s_pInstance == 0)
            s_pInstance = new UI3D;
        return s_pInstance;
    }

    typedef UI3DRecord Record;
    CBFunctor0 mUpdateFunctor; // 0x0c  Wii +0x10: Update3D, in the update table
    // vptr                       0x1c

    // The lists are cleared before the functor and after the vtable is stored: in the original they
    // are members of this class, not of a base.
    CBFunctorBase::DummyInit *ClearLists()
    {
        mHead = 0;
        mTail = 0;
        mFree = 0;
        return 0;
    }
    UI3D();          // 0x272B68
    virtual ~UI3D(); // 0x27A620
    Record *FindEntry(const char *name);              // 0x27A718
    int UnInstallEntry(const char *name);             // 0x272FD8
    int UnInstallAllEntries(const char *bank);        // 0x27A7C8
    bool ContainsEntry(const char *name);             // 0x27A8F0
    void Update3D();                                  // 0x27A9A0
    // Wii's name: three words of what to show, then the bank.
    int AddEntry(const char *name, u32 a, u32 b, u32 c, const char *bank, int d); // 0x272CE8
    CUnlockDisplay *GetDisplayObject(const char *name); // 0x27A9E0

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
    inline void RemoveEntry(Record *record);
};

#endif
