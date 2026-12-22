#include "game/simulator/core/Interaction.h"

#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/cXObject.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core2/cXPerson.h"
#include "common/ReconBuffer.h"

cXObject *Interaction::GetStackObjectOutOfLine() const
{
    return mStackObject;
}

u32 Interaction::GetPerson() const
{
    return field_0x8;
}

// Wii: GetEntry, through cXObject::GetTreeTab.
TreeTableEntry *Interaction::GetEntry() const
{
    if (mStackObject == 0)
        return 0;
    return (TreeTableEntry *)mStackObject->mSelector->GetTreeTab()->GetEntry(mTreeTabIndex);
}

void Interaction::SetUniqueID()
{
    field_0x30 = ++sLastUniqueID;
}

// A name nobody set is built from the tree table entry, with "*" in front of a debug-only one.
// GetEntry is written out here: the game inlines it.
const BString2 &Interaction::GetName() const
{
    static const u16 debugMark[] = {'*', 0};
    Interaction *self = (Interaction *)this;
    if (mName.length() == 0) {
        TreeTableEntry *entry = 0;
        if (mStackObject)
            entry = (TreeTableEntry *)mStackObject->mSelector->GetTreeTab()->GetEntry(mTreeTabIndex);
        if (entry) {
            if (entry->GetDebugOnly())
                self->mName = debugMark;
            self->mName += entry->GetName();
        }
    }
    self->mFlags &= ~0x80;
    return mName;
}

// Bit 7 of the flags: the name was set, not built from the tree table.
void Interaction::SetName(const BString2 &name)
{
    mName = name;
    mFlags |= 0x80;
}

cXObject *Interaction::GetIconObject() const
{
    return mIconObject;
}

Interaction::Interaction(const Interaction &other) : mName(other.mName)
{
    field_0x4 = 0;
    field_0x8 = other.field_0x8;
    mStackObject = other.mStackObject;
    mIconObject = other.mIconObject;
    mTreeTabIndex = other.mTreeTabIndex;
    mExtraCount = 0;
    mExtra = 0;
    field_0x28 = other.field_0x28;
    field_0x2c = other.field_0x2c;
    field_0x30 = other.field_0x30;
    mFlags = other.mFlags;
    field_0x38 = other.field_0x38;
    field_0x18[0] = other.field_0x18[0];
    field_0x18[1] = other.field_0x18[1];
    field_0x18[2] = other.field_0x18[2];
    field_0x18[3] = other.field_0x18[3];
    if (other.mExtraCount)
        SetLocalVars(other.mExtra, other.mExtraCount);
}

// BUG: without variables to copy, this one's own are lost, not freed.
Interaction &Interaction::operator=(const Interaction &other)
{
    mName = other.mName;
    field_0x4 = 0;
    field_0x8 = other.field_0x8;
    mStackObject = other.mStackObject;
    mIconObject = other.mIconObject;
    mTreeTabIndex = other.mTreeTabIndex;
    field_0x18[0] = other.field_0x18[0];
    field_0x18[1] = other.field_0x18[1];
    field_0x18[2] = other.field_0x18[2];
    field_0x18[3] = other.field_0x18[3];
    if (other.mExtraCount) {
        SetLocalVars(other.mExtra, other.mExtraCount);
    } else {
        mExtra = 0;
        mExtraCount = 0;
    }
    field_0x28 = other.field_0x28;
    field_0x2c = other.field_0x2c;
    field_0x30 = other.field_0x30;
    mFlags = other.mFlags;
    field_0x38 = other.field_0x38;
    return *this;
}

void Interaction::SetLocalVars(s16 *vars, int count)
{
    if (mExtra)
        delete[] mExtra;
    mExtraCount = count;
    mExtra = new s16[(count + 3) & -4];
    for (int i = 0; i < mExtraCount; i++)
        mExtra[i] = vars[i];
}

int Interaction::GetTextColor() const
{
    return (u32)(mFlags & 0x7000) >> 12;
}

// Before version 0x74 the join flag had an int of its own.
void Interaction::DoStream(ReconBuffer *buffer, int version)
{
    ObjectModule *module = GetObjectModule();
    bool join = false;
    if (version < 0x74) {
        int value = IsJoin() ? 1 : 0;
        buffer->ReconInt(&value, 1);
        join = value == 1;
    }
    buffer->Recon32((int *)&field_0x30, 1);
    module->DoReconPerson(buffer, (cXPerson **)&field_0x8);
    module->DoReconObject(buffer, &mStackObject);
    module->DoReconObject(buffer, &mIconObject);
    buffer->ReconInt(&mTreeTabIndex, 1);
    buffer->Recon16(field_0x18, 4);
    buffer->ReconInt((int *)&field_0x28, 1);
    buffer->Recon16(&field_0x38, 1);
    buffer->ReconFloat(&field_0x2c, 1);
    buffer->ReconInt(&mFlags, 1);
    if (version < 0x74)
        SetJoin(join);
    if ((int)field_0x30 > sLastUniqueID)
        sLastUniqueID = field_0x30;
}

// The action takes its attenuation, tree and two of its flags from its tree table entry.
Interaction::Interaction(cXPerson *person, cXObject *object, int index, int priority)
{
    field_0x4 = 0;
    field_0x8 = (u32)person;
    mStackObject = object;
    mIconObject = object;
    mTreeTabIndex = -1;
    mExtraCount = 0;
    mExtra = 0;
    field_0x28 = priority;
    field_0x2c = 0;
    field_0x30 = 0;
    mFlags = 0;
    field_0x38 = 0;
    if (object)
        mTreeTabIndex = index;
    field_0x18[0] = 0;
    field_0x18[1] = 0;
    field_0x18[2] = 0;
    field_0x18[3] = 0;
    TreeTableEntry *entry = GetEntry();
    if (entry) {
        field_0x2c = entry->GetAttenuationValue(((cXPerson *)field_0x8)->GetPersonData(13) != 0);
        field_0x38 = entry->GetActionTreeID();
        SetAutoFirstSelect(entry->GetAutoFirstSelect());
        SetMustRun(entry->GetMustRun());
    }
}

// The action that joins what the other Sim is doing: the tree table entry that the other's entry
// names as its join. Without one the action has no object, and is called "?".
Interaction::Interaction(cXPerson *person, cXPerson *other)
{
    field_0x4 = 0;
    field_0x8 = (u32)person;
    mStackObject = 0;
    mExtraCount = 0;
    mExtra = 0;
    field_0x28 = 50;
    field_0x2c = 0;
    field_0x30 = 0;
    field_0x38 = 0;
    Interaction *action = other->GetCurrentAction();
    mIconObject = action->mIconObject;
    mTreeTabIndex = action->mTreeTabIndex;
    mFlags = action->mFlags;
    field_0x18[0] = 0;
    field_0x18[1] = 0;
    field_0x18[2] = 0;
    field_0x18[3] = 0;
    SetJoin(true);
    mFlags &= ~7;
    if (action->mStackObject) {
        TreeTab *table = action->mStackObject->mSelector->GetTreeTab();
        TreeTableEntry *entry = (TreeTableEntry *)table->GetEntry(action->mTreeTabIndex);
        if (entry) {
            int index = entry->GetJoinIndex();
            TreeTableEntry *join = (TreeTableEntry *)table->GetEntry(index);
            if (join) {
                mStackObject = action->mStackObject;
                mTreeTabIndex = index;
                mName = join->GetName();
                field_0x2c = join->GetAttenuationValue(((cXPerson *)field_0x8)->GetPersonData(13) != 0);
                SetAutoFirstSelect(join->GetAutoFirstSelect());
                field_0x38 = join->GetActionTreeID();
            }
        }
    }
    if (mStackObject == 0)
        mName = (const u16 *)L"?";
}
