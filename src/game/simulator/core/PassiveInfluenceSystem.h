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
    // The first of its lists; the rest aren't laid out here. Name ours.
    eastl::list<PassiveInfluencePerson *, eastl::allocator> mPeople; // 0x00

    ~PassiveInfluenceSystem(); // 0x1A0878
    void FlushSystem(); // 0x1DB3A0
    int CheckObjects(int a);  // 0x1A2180  Wii's name
    int ShouldItemAffectPerson(class PassiveInfluenceItem *item, class cXPerson *person); // 0x1A2088
    int SetSkillNameID(cXObject *object, const AnimRef *anim); // 0x1A2690; 0 when it isn't there
    void ClearInfluenceMotiveDeltas(cXObject *object);
    void SetInfluenceMotiveDelta(cXObject *object, u8 motive, f32 delta, s16 limit, s8 type);
    void RemoveObjectFromMap(cXObject *object); // 0x1A0F08
    // Wii: AddObjectToMap(cXObject *, sc, sc, sc, sc, s, s).
    void AddObjectToMap(cXObject *object, s8 a, s8 b, s8 count, s8 flags, s16 trigger,
                        s16 lockout); // 0x1A09E0
};

#endif
