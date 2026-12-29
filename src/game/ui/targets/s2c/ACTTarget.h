#ifndef GAME_UI_TARGETS_S2C_ACTTARGET_H
#define GAME_UI_TARGETS_S2C_ACTTARGET_H

#pragma interface

#include "common/eastl.h"
#include "common/types.h"
#include "game/simulator/utility/BString2.h"
#include "game/statemachine/UIObjectBase.h"

class ERShader;
class Interaction;
class cXPerson;

// Wii: ACTTarget, the HUD's queue of actions, in Flash's "AQU" movie. PS2 vtable 0x4CE5B8:
// GetLocalizable and Draw are UIObjectBase's.
class ACTTarget : public UIObjectBase {
public:
    // Wii: ACTTarget::ACTRecord, a place in the queue. Names ours.
    struct ACTRecord {
        int field_0x0;    // 0x00  the cancel cursor moves on to a record whose number is below 9
        int mUsed;        // 0x04  RemoveAllActions passes over a record without it
        int field_0x8;    // 0x08  Wii 0x5, a byte
        int mRemoved;     // 0x0c  Wii 0x6, a byte
        int mPlace;       // 0x10  Wii 0x8, an index into mPlaces
        int mX;           // 0x14  Wii 0xC
        int mY;           // 0x18
        int mShownX;      // 0x1c  Wii 0x14, where the movie's item is or is going. Names ours.
        int mShownY;      // 0x20
        int mTweening;    // 0x24  Wii 0x1C, a byte: cleared by "AQU_item_tween<n>"
        const char *mItemName;    // 0x28  Wii 0x20, the movie's item
        const char *mPictureName; // 0x2c  Wii 0x24, the action's picture on it
        const char *mIconName;    // 0x30  Wii 0x28, the frame the pictures below go on
        const char *mCallback;    // 0x34  Wii 0x2C, "AQU_item_tween<n>"
        BString2 field_0x38;      // 0x38
        int mID;                    // 0x3c  Wii 0x34, the action's
        const Interaction *mAction; // 0x40
        cXPerson *mPerson;          // 0x44  Wii 0x3C, whose action it is
        ACTRecord *mNext;           // 0x48  Wii 0x40
        ACTRecord *mPrev;           // 0x4c  Wii 0x44
    };

    // Wii: ACTTarget::iqRecord, an action that waits to get a place. Field names ours.
    class iqRecord {
    public:
        cXPerson *mPerson;          // 0x00
        const Interaction *mAction; // 0x04
        int mID;                    // 0x08
        BString2 mName;             // 0x0c
        u32 mIcon;                  // 0x10
        ERShader *mShader;          // 0x14
        u32 mInsertGUID;            // 0x18
        // vptr                        0x1c

        iqRecord(const Interaction *action, int id, cXPerson *person, const BString2 &name, u32 icon,
                 ERShader *shader, u32 insertGUID)
        {
            mAction = action;
            mID = id;
            mPerson = person;
            mName = name;
            mIcon = icon;
            mShader = shader;
            mInsertGUID = insertGUID;
        }
        virtual ~iqRecord(); // 0x2B8DD0
    };

    struct Place {
        f32 mX; // 0x0
        f32 mY; // 0x4
    };

    Place mPlaces[9];             // 0x088  Wii 0xA4; name ours, as those down to mRecords
    bool mLoaded;                 // 0x0d0  Wii 0xEC, a byte: Flash asked "AQU_exists"
    bool mShown;                  // 0x0d4  cleared by "AQU_hide_callback"
    bool mMoviePending;           // 0x0d8  the movie is moving; cleared by either callback
    bool mWanted;                 // 0x0dc  Show and HideActionQueue set and clear it
    ACTRecord *mFirst;            // 0x0e0  Wii 0xF0
    ACTRecord *mLast;             // 0x0e4  Wii 0xF4
    ACTRecord mRecords[18];       // 0x0e8
    int mCancelMode;              // 0x688  Wii 0x608, a byte
    ACTRecord *mCancelRecord;     // 0x68c  Wii 0x60C, the action the cancel cursor is on
    ACTRecord *mLastCancelRecord; // 0x690  Wii 0x610, the one it left. Names ours.
    eastl::list<iqRecord *, eastl::allocator> mQueue; // 0x694  Wii 0x614

    virtual ~ACTTarget();                                          // 0x2958E8
    virtual void SetVariable(const char *name, const char *value); // 0x2B8E60
    virtual int GetVariable(const char *name);                     // 0x2B8F60, a char *
    virtual void Update();                                         // 0x295B58

    void ShowActionQueue(); // 0x2B8FE0, Wii's names
    void HideActionQueue(); // 0x2B8FF0
    ACTRecord *GetRecord(); // 0x2B9000, a free one or null
    // Before the action with the ID insertGUID, or last.
    void PlaceItem(ACTRecord *record, const Interaction *action, int id, cXPerson *person,
                   const BString2 &name, u32 icon, ERShader *shader, u32 insertGUID); // 0x296030

    void UpdateCancelModeWidgets(); // 0x296848
    void AddAction(const Interaction *action, const BString2 &name, u32 icon, ERShader *shader,
                   u32 insertGUID); // 0x295E50
    void RemoveAction(const Interaction *action); // 0x2962C0
    // Wii's names.
    void ReOrderActionQueue();                    // 0x296538
    void DebugListValidation() const;             // 0x2B9058, empty
    const Interaction *GetInteractionFromID(int id) const; // 0x2B9060
    void ExitCancelMode();                        // 0x2B90F8
    void CancelCurrentObject();                   // 0x296668
    inline const Interaction *GetInteractionFromIDInline(int id) const;
    // Wii: a function, inlined on PS2.
    void RemoveAllActions()
    {
        for (int i = 0; i < 18; i++) {
            if (mRecords[i].mUsed) {
                mRecords[i].mAction = GetInteractionFromID(mRecords[i].mID);
                if (mRecords[i].mAction)
                    RemoveAction(mRecords[i].mAction);
            }
        }
        if (mCancelRecord)
            ExitCancelMode();
    }
};

#endif
