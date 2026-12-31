#include "game/ui/core/UITables.h"
#include "game/ui/core/CUnlockDisplay.h"

UIUpdateTable::UIUpdateTable()
{
    mHead = 0;
    mTail = 0;
    mFree = 0;
    MakeRecords(64);
}

UI3D::~UI3D()
{
    DeleteRecords();
    UIUpdateTable::Instance()->UnInstallEntry(mUpdateFunctor);
}

UIUpdateTable::~UIUpdateTable()
{
    DeleteRecords();
}

UIDrawTable::UIDrawTable()
{
    mHead = 0;
    mTail = 0;
    mFree = 0;
    MakeRecords(64);
}

UIDrawTable::~UIDrawTable()
{
    DeleteRecords();
}

UIUserDrawCBTable::UIUserDrawCBTable()
{
    mHead = 0;
    mTail = 0;
    mFree = 0;
    MakeRecords(32);
}

UIUserDrawCBTable::~UIUserDrawCBTable()
{
    DeleteRecords();
}

int UIUpdateTable::InstallEntry(UpdateTablePriority priority, CBFunctor0 &functor, const char *bank)
{
    if (mFree) {
        for (Record *record = mHead; record != 0; record = record->mNext) {
            if (record->mFunctor == &functor)
                return 0;
        }
        AddRecord(priority, functor, bank);
        return 1;
    }
    return 0;
}

int UIUpdateTable::UnInstallEntry(CBFunctor0 &functor)
{
    Record *record = mHead;
    while (record != 0) {
        Record *next = record->mNext;
        if (record->mFunctor == &functor) {
            RemoveRecord(record);
            return 1;
        }
        record = next;
    }
    return 0;
}

int UIDrawTable::InstallEntry(DrawTablePriority priority, CBFunctor1<ERC *> &functor, const char *bank)
{
    if (mFree) {
        for (Record *record = mHead; record != 0; record = record->mNext) {
            if (record->mFunctor == &functor)
                return 0;
        }
        AddRecord(priority, functor, bank);
        return 1;
    }
    return 0;
}

int UIDrawTable::UnInstallEntry(CBFunctor1<ERC *> &functor)
{
    Record *record = mHead;
    while (record != 0) {
        Record *next = record->mNext;
        if (record->mFunctor == &functor) {
            RemoveRecord(record);
            return 1;
        }
        record = next;
    }
    return 0;
}

void UIUpdateTable::ExecuteUpdatesPreFlash()
{
    Record *record = mHead;
    while (record != 0) {
        Record *next = record->mNext;
        if (record->mPriority > 0x32) {
            if (record->mFunctor)
                (*record->mFunctor)();
        }
        record = next;
    }
}

void UIUpdateTable::ExecuteUpdatesPostFlash()
{
    Record *record = mHead;
    while (record != 0) {
        Record *next = record->mNext;
        if (record->mPriority <= 0x32)
            (*record->mFunctor)();
        record = next;
    }
}

void UIDrawTable::ExecuteDrawsPreFlash(ERC *rc)
{
    Record *record = mHead;
    while (record != 0) {
        Record *next = record->mNext;
        if (record->mPriority > 0x32)
            (*record->mFunctor)(rc);
        record = next;
    }
}

int UIUserDrawCBTable::InstallEntry(const char *name, Functor *functor, const char *bank)
{
    if (mFree) {
        if (FindEntry(name)) {
            delete functor;
            return 0;
        }
        AddRecord(name, functor, bank);
        return 1;
    }
    delete functor;
    return 0;
}

int UIUserDrawCBTable::UnInstallAllName(const char *bank)
{
    int found = 0;
    Record *record = mHead;
    while (record != 0) {
        Record *next = record->mNext;
        if (strcmp(record->mBank, bank) == 0) {
            RemoveRecord(record);
            found = 1;
        }
        record = next;
    }
    return found;
}

UserDrawCBTableRecord *UIUserDrawCBTable::FindEntry(const char *name)
{
    return Find(name);
}

// What a draw callback is told; nothing fills it in here.
extern structDrawCBparams s_drawCBparams; // 0x511570

void UIUserDrawCBTable::ExecuteCallback(ERC *rc, const char *name)
{
    Record *record = Find(name);
    if (record) {
        MoveToFront(record);
        (*record->mFunctor)(rc, &s_drawCBparams);
    }
}

UI3DRecord *UI3D::FindEntry(const char *name)
{
    return Find(name);
}

inline void UI3D::RemoveEntry(Record *record)
{
    Unlink(record);
    if (mFree->mDisplay) {
        delete mFree->mDisplay;
        mFree->mDisplay = 0;
    }
    mFree->field_0xc = 0;
    mFree->field_0x10 = 0;
    mFree->field_0x14 = 0;
    mFree->mName = 0;
    mFree->mBank = 0;
}

int UI3D::UnInstallEntry(const char *name)
{
    Record *record = Find(name);
    if (record) {
        RemoveEntry(record);
        return 1;
    }
    return 0;
}

int UI3D::UnInstallAllEntries(const char *bank)
{
    int found = 0;
    Record *record = mHead;
    while (record != 0) {
        Record *next = record->mNext;
        if (record->mBank == bank) {
            RemoveEntry(record);
            found = 1;
        }
        record = next;
    }
    return found;
}

bool UI3D::ContainsEntry(const char *name)
{
    return Find(name) != 0;
}

// Parked: the assembler filter refuses the loop, which is short enough to need the game's nops.
#ifdef NON_MATCHING
void UI3D::Update3D()
{
    for (Record *record = mHead; record != 0; record = record->mNext)
        record->mDisplay->Update();
}
#endif

CUnlockDisplay *UI3D::GetDisplayObject(const char *name)
{
    Record *record = Find(name);
    if (record)
        return record->mDisplay;
    return 0;
}

// An entry already showing the same model only changes its colour.
int UI3D::AddEntry(const char *name, u32 a, u32 b, u32 c, const char *bank, int d)
{
    if (mFree) {
        Record *record = FindEntry(name);
        if (record) {
            if (record->field_0x14 == c && record->field_0xc == a && record->field_0x10 == b) {
                record->mDisplay->SetMultiColorNumber(d);
                return 1;
            }
            RemoveEntry(record);
        }
        record = TakeFree();
        Append(record);
        record->mName = name;
        record->field_0x20 = d;
        record->mBank = bank;
        record->field_0xc = a;
        record->field_0x10 = b;
        record->field_0x14 = c;
        if (record->mDisplay == 0) {
            record->mDisplay = new CUnlockDisplay;
            UnlockDisplayObjects objects;
            objects.mIds[0] = a;
            objects.mIds[1] = b;
            objects.mIds[2] = c;
            objects.mFlags = 0;
            record->mDisplay->SetupForObject(&objects, EVec3(0.0f, 0.0f, 0.0f), EVec3(0.0f, 0.0f, 0.0f),
                                             EVec3(0.0f, 0.0f, -0.052359883f));
            record->mDisplay->SetDisplayBox(0.4f, 0.4f, 0.6f, 0.6f);
            record->mDisplay->SetDirectLight(0.95f, 0.99f, 0.99f, 0);
            record->mDisplay->SetAmbientLight(0.25f, 0.25f, 0.25f);
            record->mDisplay->SetMultiColorNumber(record->field_0x20);
        }
        return 1;
    }
    return 0;
}

GetVariableCommandTableRecord::~GetVariableCommandTableRecord()
{
}

SetVariableCommandTableRecord::~SetVariableCommandTableRecord()
{
}

GetLocalizableCommandTableRecord::~GetLocalizableCommandTableRecord()
{
}

UpdateTableRecord::~UpdateTableRecord()
{
}

DrawTableRecord::~DrawTableRecord()
{
}

UserDrawCBTableRecord::~UserDrawCBTableRecord()
{
}

void UIDrawTable::ExecuteDrawsPostFlash(ERC *rc)
{
    Record *record = mHead;
    while (record != 0) {
        Record *next = record->mNext;
        if (record->mPriority <= 0x32)
            (*record->mFunctor)(rc);
        record = next;
    }
}

#ifdef NON_MATCHING
// Every word matches. Parked because it holds the constant of a pointer to a member function, which
// the rebuild accepts only by an exception.
UI3D::UI3D() : mUpdateFunctor(ClearLists())
{
    MakeRecords(16);
    mUpdateFunctor = makeFunctor((CBFunctor0 *)0, *this, &UI3D::Update3D);
    UIUpdateTable::Instance()->InstallEntry((UIUpdateTable::UpdateTablePriority)0x4B, mUpdateFunctor, "__3D_UPDATE_");
}
#endif
