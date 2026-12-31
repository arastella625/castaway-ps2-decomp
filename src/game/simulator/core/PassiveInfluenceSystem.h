#ifndef GAME_SIMULATOR_CORE_PASSIVEINFLUENCESYSTEM_H
#define GAME_SIMULATOR_CORE_PASSIVEINFLUENCESYSTEM_H

#include "common/eastl.h"
#include "common/types.h"

class cXObject;
class AnimRef;
class PassiveInfluencePerson;

// Wii: PassiveInfluenceSystem, the simulator's map of what objects advertise to Sims nearby.
class PassiveInfluenceSystem {
public:
    // Its lists, one for each kind of item. Names ours.
    eastl::list<PassiveInfluencePerson *, eastl::allocator> mPeople;         // 0x00
    eastl::list<class PassiveInfluenceObject *, eastl::allocator> mObjects;  // 0x0c
    eastl::list<class PassiveInfluenceTarget *, eastl::allocator> mTargets;  // 0x18
    eastl::list<class PassiveInfluenceMovable *, eastl::allocator> mMovables; // 0x24
    eastl::list<class PassiveInfluencePortal *, eastl::allocator> mPortals;  // 0x30

    static PassiveInfluenceSystem *s_passiveInfluenceSystem; // 0x4922E8  Wii's name

    PassiveInfluenceSystem();  // 0x1A07A8

    ~PassiveInfluenceSystem(); // 0x1A0878
    void FlushSystem(); // 0x1DB3A0
    int CheckObjects(int a);  // 0x1A2180  Wii's name
    int ShouldItemAffectPerson(class PassiveInfluenceItem *item, class cXPerson *person); // 0x1A2088
    // Wii's name. What the influences where a Sim stands do to it, for one frame. Returns the one
    // that changes a motive most, or null.
    PassiveInfluencePerson *NotifySimulator(class cXPerson *person, int x, int y); // 0x1A15C8
    int SetSkillNameID(cXObject *object, const AnimRef *anim); // 0x1A2690; 0 when it isn't there
    void ClearInfluenceMotiveDeltas(cXObject *object); // 0x1A2558
    // 0x1A23E0. It really returns 1, or 0 when the object has no influence that can hold it, but
    // cXObject::TrySetMotiveDelta only matches with void (PassiveInfluenceDeltas.cpp).
    void SetInfluenceMotiveDelta(cXObject *object, u8 motive, f32 delta, s16 limit, s8 type);
    int RemoveObjectFromMap(cXObject *object); // 0x1A0F08; always 1
    void MoveObjectInWorld(cXObject *object);  // 0x1A1260  Wii's name
    // Wii: AddObjectToMap(cXObject *, sc, sc, sc, sc, s, s).
    // 0 when the object is there already or can't be. A portal takes the object whose ID `applied`
    // is as one it has already influenced. The parameters' names are ours.
    int AddObjectToMap(cXObject *object, s8 kind, s8 shape, s8 distance, s8 flags, s16 textDistance,
                       s16 applied); // 0x1A09E0
};

#endif
