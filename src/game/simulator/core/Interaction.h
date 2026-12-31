#ifndef GAME_SIMULATOR_CORE_INTERACTION_H
#define GAME_SIMULATOR_CORE_INTERACTION_H

// The vtable stays an external symbol, so the rebuild links to the game's copy at 0x4BC2B0.
#pragma interface

#include "common/types.h"
#include "game/simulator/utility/BString2.h"

class CTilePt;
class cXObject;
class cXPerson;


// One row of a tree table: only the slots AddAction and Interaction::GetName call.
class TreeTableEntry {
public:
    virtual void Slot0();
    virtual void Slot1();
    virtual void Slot2();
    virtual void Slot3();
    virtual void Slot4();
    virtual void Slot5();
    virtual void Slot6();
    virtual void Slot7();
    virtual void Slot8();
    virtual void Slot9();
    virtual int GetImmediate();
    virtual void Slot11();
    virtual int GetAllowConsecutive();
    virtual void Slot13();
    virtual void Slot14();
    virtual void Slot15();
    virtual void Slot16();
    virtual void Slot17();
    virtual void Slot18();
    virtual void Slot19();
    virtual void Slot20();
    virtual void Slot21();
    virtual void Slot22();
    virtual void Slot23();
    virtual void Slot24();
    virtual void Slot25();
    virtual void Slot26();
    virtual void Slot27();
    virtual void Slot28();
    virtual void Slot29();
    virtual void Slot30();
    virtual void Slot31();
    virtual void Slot32();
    virtual void Slot33();
    virtual int GetJoinIndex(); // ITreeTableEntry slot 34
    virtual void Slot35();
    virtual int GetDebugOnly();
    virtual void Slot37();
    virtual void Slot38();
    virtual void Slot39();
    virtual int GetAutoFirstSelect();
    virtual void Slot41();
    virtual int GetManualOnly();
    virtual void Slot43();
    virtual void Slot44();
    virtual void Slot45();
    virtual void Slot46();
    virtual void Slot47();
    virtual void Slot48();
    virtual void Slot49();
    virtual s16 GetActionTreeID(); // ITreeTableEntry slot 50 (cXPerson::TryGosubFoundAction)
    virtual void Slot51();
    virtual void Slot52();
    virtual void Slot53();
    virtual void Slot54();
    virtual void Slot55();
    virtual f32 GetAttenuationValue(bool visitor);
    virtual void Slot57();
    virtual void Slot58();
    virtual void Slot59();
    virtual void Slot60();
    virtual void Slot61();
    virtual void Slot62();
    virtual int GetMustRun();
    virtual void Slot64();
    virtual const u16 *GetName();
};

// One queued action. The layout is from the Wii constructor; PS2 offsets are the same, with
// the vptr last at 0x3c.
class Interaction {
public:
    BString2 mName;         // 0x00
    u32 field_0x4;          // 0x04
    u32 field_0x8;          // 0x08  GetPerson
    cXObject *mStackObject; // 0x0c
    cXObject *mIconObject;  // 0x10
    s32 mTreeTabIndex;      // 0x14
    s16 field_0x18[4];      // 0x18
    int mExtraCount;        // 0x20  SetLocalVars: how many values mExtra has; name ours
    s16 *mExtra;            // 0x24  SetLocalVars: the local variables; the destructor frees it
    u32 field_0x28;         // 0x28
    f32 field_0x2c;         // 0x2c
    u32 field_0x30;         // 0x30
    int mFlags;             // 0x34  bit 1 continuation, 5 push to head, 6 carry name over, 15 run as sub
    s16 field_0x38;         // 0x38

#ifdef INTERACTION_CTOR_DECLARE_ONLY
    Interaction(); // 0x24D338, for a file whose functions call it
#else
    Interaction()
    {
        field_0x4 = 0;
        field_0x8 = 0;
        mStackObject = 0;
        mIconObject = 0;
        mTreeTabIndex = -1;
        mExtraCount = 0;
        mExtra = 0;
        field_0x28 = 0;
        field_0x2c = 0;
        field_0x30 = 0;
        mFlags = 0;
        field_0x38 = 0;
        field_0x18[0] = 0;
        field_0x18[1] = 0;
        field_0x18[2] = 0;
        field_0x18[3] = 0;
    }
#endif
    Interaction(cXPerson *person, cXObject *object, int index, int priority);
    // Out of line; InteractionList::push_back calls both (core2/InteractionList.cpp).
    Interaction(const Interaction &other);         // 0x24D3B0
    Interaction(cXPerson *person, cXPerson *other); // 0x1F8DE0
    void SetIconObject(cXObject *object) { mIconObject = object; }
    // The out-of-line copy (0x24D738) by a second name: cXPerson::RemoveAction calls it.
    void SetIconObjectOutOfLine(cXObject *object);
    // The constructor and destructor by second names (0x1F8FD8 and 0x24D488): cXPerson's unit calls
    // both out of line where this header's inline destructor would be inlined.
    void ConstructOutOfLine(cXPerson *person, cXObject *object, int index, int priority);
    void DestroyOutOfLine(int flags);
    bool HasID() const { return field_0x30 != 0; } // Wii: HasID, inlined on PS2 (GenericSimCall 2)
    bool GetAutoFirstSelect() const { return mFlags & 1; } // Wii: GetAutoFirstSelect
    bool GetContinuation() const { return (mFlags >> 1) & 1; }
    bool GetAvailable() const { return (mFlags >> 3) & 1; } // Wii: GetAvailable (RunImmediateAction)
    bool GetHidden() const { return (mFlags >> 4) & 1; }
    bool GetCancelled() const { return (mFlags >> 8) & 1; } // Wii: GetCancelled (cXPerson::ShouldInterrupt)
    bool GetPushToHead() const { return (mFlags >> 5) & 1; }
    bool GetCarryNameOver() const { return (mFlags >> 6) & 1; }
    bool GetMustRun() const { return (mFlags >> 10) & 1; }
    int GetID() const { return field_0x30; } // Wii: GetID, inlined on PS2
    bool GetRunAsSub() const { return (mFlags >> 15) & 1; }
    int GetPriority() const { return field_0x28; }
    TreeTableEntry *GetEntry() const;
    static int sLastUniqueID;
    void SetUniqueID();
    const BString2 &GetName() const;
    void SetName(const BString2 &name);
    cXObject *GetIconObject() const;
    void SetFlag(int mask, bool on)
    {
        mFlags &= ~mask;
        if (on)
            mFlags |= mask;
    }
    void SetCarryNameOver(bool on) { SetFlag(0x40, on); }
    void SetContinuation(bool on) { SetFlag(2, on); }
    void SetAutoFirstSelect(bool on) { SetFlag(1, on); } // Wii's names, both inlined on PS2
    void SetMustRun(bool on) { SetFlag(0x400, on); }
    void SetPushToHead(bool on) { SetFlag(0x20, on); }
    void SetRunAsSub(bool on) { SetFlag(0x8000, on); }
    void SetCancelled(bool on) { SetFlag(0x100, on); } // Wii: SetCancelled, inlined on PS2
    // Wii: SetHidden and SetDisabled, inlined on PS2 (ObjTestSim::SetupInteractionColors).
    // Wii's names, inlined on PS2 (ObjTestSim::TestInteraction).
    void SetChecked(bool on) { SetFlag(4, on); }
    void SetAvailable(bool on) { SetFlag(8, on); }
    void SetDebugOverride(bool on)
    {
        mFlags &= ~0x200;
        if (on)
            mFlags |= 0x200;
    }
    bool GetDebugOverride() const { return (mFlags >> 9) & 1; }
    void SetHidden(bool on) { SetFlag(0x10, on); }
    void SetDisabled(bool on) { SetFlag(0x800, on); }
#ifdef INTERACTION_DECLARE_ONLY
    virtual ~Interaction(); // 0x24D488, for a file whose functions call it
#else
    virtual ~Interaction()
    {
        if (mExtra)
            delete[] mExtra;
    }
#endif
    virtual const CTilePt &GetCTilePt() const; // 0x24D740
    virtual void SetShader(void *icon) const;

    Interaction &operator=(const Interaction &other);
    u32 GetPerson() const;
    cXObject *GetStackObject() const { return mStackObject; }
    void SetStackVars(s16 *vars); // 0x24D4F0, Wii's name
    void SetLocalVars(s16 *vars, int count); // 0x24D518; copies them
    int GetTextColor() const;                // 0x24D798
    void DoStream(class ReconBuffer *buffer, int version); // 0x1F9138
    bool IsJoin() const { return (mFlags >> 16) & 1; } // Wii: IsJoin
    void SetJoin(bool on) { SetFlag(0x10000, on); }
    // The out-of-line copy (0x24D720) by a second name: cXPerson::ActionSkipped calls it.
    cXObject *GetStackObjectOutOfLine() const;
    s32 GetTreeTabEntryIndex() const { return mTreeTabIndex; }
};

// Raw storage for an Interaction built and destroyed through the out-of-line names.
struct InteractionStorage {
    u32 words[0x10];
};

#endif
