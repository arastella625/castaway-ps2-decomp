#ifndef GAME_SIMULATOR_CORE2_OBJTESTSIM_H
#define GAME_SIMULATOR_CORE2_OBJTESTSIM_H

#include "common/types.h"
#include "game/simulator/core/cXObject.h"

class StackElem;
class Interaction;
class TTabScratchEntry;
class cXPerson;

// One ad of a tree table entry, 16 bytes.
struct CheckTreeAd {
    u32 field_0x0;       // 0x00
    s16 mPersonalityVar; // 0x04
    s16 mMin;            // 0x06
    s16 mRange;          // 0x08
    s16 field_0xa;       // 0x0a
    u32 field_0xc;       // 0x0c
};

// Wii: TTabScratchEntry, seen through the one virtual call InterpValue makes. TTabScratchEntry.h
// declares the same class as plain functions, from before its vtable was known; the slots here
// keep CountAds where the vtable has it.
class CheckTreeAdsVirtuals {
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
    virtual void Slot34();
    virtual void Slot35();
    virtual void Slot36();
    virtual void Slot37();
    virtual void Slot38();
    virtual void Slot39();
    virtual void Slot40();
    virtual void Slot41();
    virtual void Slot42();
    virtual int CountAds() const;
};

class CheckTreeAds : public CheckTreeAdsVirtuals {
public:
    u32 field_0x4;       // 0x04
    CheckTreeAd mAds[1]; // 0x08
};

// Wii: ObjTestSim. sCheckTreeModEntry is what GetCheckTreeAds reads. 0x1C bytes: RunImmediateAction
// keeps one on its stack. The constructor and destructor are functions on Wii and inline on PS2.
class ObjTestSim {
public:
    cXPerson *mPerson;      // 0x00
    cXObject *mStackObject; // 0x04  the interaction leader of the object given
    s16 mSavedTemps[8];     // 0x08  mTempObject's temps, put back by the destructor
    cXObject *mTempObject;  // 0x18

#ifdef OBJTESTSIM_DECLARE_ONLY // for the files whose functions call the two
    ObjTestSim(cXPerson *person, cXObject *object); // 0x1DA5A0
    ~ObjTestSim();                                  // 0x1DA5D8
#else
    ObjTestSim(cXPerson *person, cXObject *object)
    {
        mPerson = person;
        mStackObject = 0;
        mTempObject = 0;
        SetStackObject(object);
    }
#endif
    // Wii: ObjTestSim(cXPerson *), inline in TryFindBestAction.
    ObjTestSim(cXPerson *person)
    {
        mPerson = person;
        mStackObject = 0;
        mTempObject = 0;
    }
#ifndef OBJTESTSIM_DECLARE_ONLY
    ~ObjTestSim()
    {
        if (mTempObject) {
            for (int i = 0; i < 8; i++)
                mTempObject->SetTemp(i, mSavedTemps[i]);
            mTempObject = 0;
        }
    }
#endif
    void SetStackObject(cXObject *object); // 0x1DA640
    // Its body, for cXPerson::GatherInteractions, which has it inlined.
    void SetStackObjectInline(cXObject *object)
    {
        if (object)
            object = object->GetInteractionLeader();
        mStackObject = object;
    }
    void AppendInteractionsForAuto(class InteractionList &list); // 0x19FCC0  Wii's name
    void AppendInteractionsForMenu(class InteractionList &menu, int count, bool nearOnly); // 0x19F968  Wii's name
    void TestInteraction(Interaction *action, bool a, bool b, bool c, TTabScratchEntry **entry); // 0x19F548
    static int IsMenuInProgress();
    // Its body, for MakeNewMenuItem, which has it inlined.
    static int IsMenuInProgressInline() { return sMenuBuilder && sMenu && sInteraction; }
    // Wii's name. A colour of 1 hides the interaction; 2 shows it greyed out.
    static void SetupInteractionColors(Interaction *action, s16 color); // 0x1DA678
    static void MakeNewMenuItem(const u16 *text, const s16 *object, StackElem *elem, s16 a);
    static CheckTreeAds *sCheckTreeModEntry;
    // Wii's names: the test whose menu tree is running, the menu it fills and the interaction
    // it was asked about.
    static ObjTestSim *sMenuBuilder;       // 0x4922DC
    static class InteractionList *sMenu;   // 0x50A6D8
    static Interaction *sInteraction;      // 0x50A6E0
    int RunMenuCheckTree(InteractionList &menu, Interaction &action); // 0x1DA6D0  Wii's name
};

#endif
