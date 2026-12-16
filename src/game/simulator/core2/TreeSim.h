#ifndef GAME_SIMULATOR_CORE2_TREESIM_H
#define GAME_SIMULATOR_CORE2_TREESIM_H

// The vtable stays an external symbol, so the rebuild links to the game's copy at 0x4B8220.
#pragma interface

#include "common/EVec3.h"
#include "common/types.h"
#include "game/simulator/core/Behavior.h"
#include "game/simulator/core2/TreeStack.h"

class cXObject;
class cXPerson;
class cXMTObject;
class cXPortal;
class XPrimParam;

// Wii: IBaseSimInstance. Only the call TreeSim makes is declared; its slot is proven by the
// PS2 vtable offset 0x28 in TreeSim::GetISimInstance.
class IBaseSimInstance {
public:
    virtual void Slot1();
    // +0x10, +0x18 and +0x20 on PS2: TryGrab reads the flags, sets bits 0xC0 (and 0x100 for
    // a parenting prop bone), then calls the first. The names are ours.
    virtual void ApplyFlags();
    virtual void SetFlags(int flags);
    virtual int GetFlags();
    virtual IBaseSimInstance *GetISimInstance();
    virtual void Slot6();
    virtual void Slot7();
    virtual void Slot8();
    virtual void Slot9();
    virtual void Slot10();
    virtual void Slot11();
    virtual void Slot12();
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
    // At +0x110 on PS2; cXObject::ReconStream passes it the colour index. The name is ours.
    virtual void SetColorIndex(u8 index);
    virtual void Slot35();
    virtual void Slot36();
    virtual void Slot37();
    virtual void Slot38();
    // At +0x138: whether the object has anything for the action menu, by its caller.
    virtual int Slot39();
    virtual void Slot40();
    virtual void Slot41();
    virtual void Slot42();
    virtual void Slot43();
    virtual void Slot44();
    virtual void Slot45();
    virtual void Slot46();
    virtual void Slot47();
    virtual void Slot48();
    virtual void Slot49();
    virtual void Slot50();
    virtual void Slot51();
    virtual void Slot52();
    virtual void Slot53();
    virtual void Slot54();
    virtual void Slot55();
    // At +0x1C0: where it is drawn, by ObjectManipulator::GradualCenterToObject. Name ours.
    virtual EVec3 GetCenter();
};

// Set when a tree stops on an error. A word on PS2 (sw), a byte on Wii.
extern int g_bTreeAssert;

// The tree interpreter: it runs an object's behaviour trees one node at a time on a TreeStack.
// The virtual functions are in the order of the Wii vtable, which the PS2 one follows.
// cXObject and its subclasses derive from this class and supply TryElement, the switch over
// primitive opcodes, and Error.
// Stops the tree with an error. On the Wii every use is the same three steps in a row.
#define TREE_ERROR(code)   \
    g_bTreeAssert = 1;     \
    SetError(code);        \
    Error(code)
#define TREE_ERROR_LOOP(code) \
    do {                      \
        TREE_ERROR(code);     \
    } while (0)

// The same as an assert: a do/while(0) around the test. The loop shows in the game's code in
// two ways: the compiler treats a branch out of a loop as unlikely, so it fills the delay slot
// from the error path, and the label after the loop is aligned to eight bytes.
#define TREE_CHECK(sim, condition, code, failed) \
    do {                                         \
        if (!(condition)) {                      \
            g_bTreeAssert = 1;                   \
            (sim)->SetError(code);               \
            (sim)->Error(code);                  \
            failed;                              \
        }                                        \
    } while (0)

class TreeSim {
public:
    cXObject *mObject;               // 0x00
    cXPerson *mPerson;               // 0x04
    cXMTObject *mMTObject;           // 0x08
    cXPortal *mPortal;               // 0x0c
    IBaseSimInstance *mISimInstance; // 0x10
    void *mESimPerson;               // 0x14
    int mIterations;                 // 0x18
    f32 field_0x1c;                  // 0x1c  Simulate clears it, RunCheckTree saves and restores it
    TreeStack mStack;                // 0x20
    int mLastTransition;             // 0x3c  the target of the last move: a node, or 0xfe, 0xff
    int mLastResult;                 // 0x40  1 if the last primitive took its true branch
    s16 *mDefaultParams;             // 0x44  used by Gosub when a call passes none
    s16 mError;                      // 0x48
    int mNoMainTreeSim;              // 0x4c  HasMainTreeSim is its negation

    static s16 sMaxIterations;
    static int sInMainSim;
    static int sBreakOnCallTreeStringFailure;

    TreeSim();
    virtual cXPortal *GetPortal() const;
    virtual cXPerson *GetPerson() const;
    virtual cXMTObject *GetMTObject() const;
    virtual cXObject *GetObject() const;
    virtual ~TreeSim();
    // Returns: 1 take the true target, 0 the false target, 2 stop for this tick, 3 run the same
    // node again, -1 or 4 fail. long is 64 bits on the EE, which DoNodeActionPrimitive shows.
    virtual long TryElement(StackElem *elem, s16 opcode, XPrimParam *param) = 0;
    virtual void Error(s16 code) = 0;
    virtual void StackJustPopped();
    virtual int HandleBreakpoint(StackElem *elem, BehaviorNode *node);
    // Runs a tree to its end in one go. Returns 1 if it returned true, 0 if false or on error.
    // The tree ID is an int here where the Wii's is a short: cXObject::RunTree and the copy
    // ApplyDamage inlines pass HasFunction's int result without narrowing it, which this
    // compiler always does for a short parameter. The body still treats it as a short.
    virtual int RunCheckTree(Behavior *behavior, s16 stackObject, int treeID, s16 *params);
    virtual void Initialize(int stackSize, s16 *defaultParams);
    virtual int Simulate(int a);
    virtual StackElem *GetHighLevelAction();
    virtual StackElem *GetCurElem();
    virtual StackElem *GetMainSimElem();
    virtual StackElem *GetNthElem(s16 index);
    virtual s16 GetStackSize();
    virtual int GetCurrentPrimitive();
    virtual int GetIterations();
    virtual int GetLastTransition();
    virtual int GetLastResult();
    virtual IBaseSimInstance *GetISimInstance();
    virtual int HasMainTreeSim();
    virtual void SetNoMainTreeSim(bool none);

    void SetError(s16 code) { mError = code; }
    s16 GetError() { return mError; }
    void ClearError() { mError = 0; }
    // cXObject derives from TreeSim, and this header can't include it, so this is the cast.
    TreeSim *ObjectAsTreeSim() const { return (TreeSim *)mObject; }
    void Reset(Behavior *behavior, s16 treeID);
    int RunOneTickTree(Behavior *behavior, s16 stackObject, s16 treeID, s16 *params);
    int Gosub(Behavior *behavior, const s16 *params, s16 treeID);
    int DoNodeAction(StackElem *elem);
    int DoNodeActionNormal(StackElem *elem, BehaviorNode *node);
    int DoNodeActionPrimitive(StackElem *elem, BehaviorNode *node);
    int DoNodeActionTransition(StackElem *elem);
};

#endif
