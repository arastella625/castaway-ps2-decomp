#include "game/simulator/core/cXObject.h"

#include "game/simulator/core/IconGroupInline.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core2/StackElem.h"
#include "game/simulator/core2/TreeSim.h"
#include "game/simulator/utility/WorldDirection.h"
#include "weather/WeatherManager.h"

#define OBJECT_ERROR_CHECK(condition, code) TREE_CHECK(this, condition, code, return -1)

// Primitive 0x34: the light in a room, or the weather. Wii: RoomEffectParam.
class RoomEffectParam {
public:
    // Names ours, by what each one calls. The Gets write temp 0.
    enum Effect {
        kSetIntensity,      // 0   first operand / 512
        kSetColorIntensity, // 1   the first is the colour, 0 to 2; the second / 512
        kLightning,         // 2
        kNothing3,          // 3
        kNothing4,          // 4
        kGetWeatherState,   // 5   and the step within it in temp 1
        kSetWeatherState,   // 6   the state and the step
        kGetRainLevel,      // 7
        kSetRainLevel,      // 8
        kGetWindLevel,      // 9
        kSetWindLevel,      // 10
        kGetWindSpeed,      // 11
        kSetWindSpeed,      // 12
        kGetWindDirection,  // 13
        kSetWindDirection,  // 14
        kGetGloom,          // 15  thousandths
        kSetGloom,          // 16
        kGetFog,            // 17  thousandths
        kSetFog,            // 18
        kGetCloudLevel,     // 19
        kSetCloudLevel,     // 20
        kGet1000,           // 21  always 1000
        kNothing22,         // 22
        kGetCanChange,      // 23
        kSetCanChange       // 24
    };
    u8 mEffect;           // 0x00
    u8 mFlags;            // 0x01  1 every room but this one, 2 the stack object's room
    s8 mScope0;           // 0x02
    s8 mScope1;           // 0x03
    s16 mData0;           // 0x04
    s16 mData1;           // 0x06

    // Wii's names.
    int GetFlagNotRoom() const { return mFlags & 1; }
    int GetFlagUseTargetRoom() const { return (mFlags >> 1) & 1; }
};

long cXObject::TryRoomEffect(StackElem *elem, XPrimParam *primParam)
{
    RoomEffectParam *param = (RoomEffectParam *)primParam;
    u8 effect = param->mEffect;
    int notRoom = param->GetFlagNotRoom();
    int useTarget = param->GetFlagUseTargetRoom();
    s16 value0 = 0;
    s16 value1 = 0;
    u16 room = GetRoom();
    cXObject *target = GetObjectFromID(elem->mStackObject);
    if (target && useTarget)
        room = target->GetRoom();
    if (effect == RoomEffectParam::kSetIntensity || effect == RoomEffectParam::kSetColorIntensity
        || effect == RoomEffectParam::kSetWeatherState || effect == RoomEffectParam::kSetRainLevel
        || effect == RoomEffectParam::kSetWindLevel || effect == RoomEffectParam::kSetWindSpeed
        || effect == RoomEffectParam::kSetWindDirection || effect == RoomEffectParam::kSetGloom
        || effect == RoomEffectParam::kSetFog || effect == RoomEffectParam::kSetCloudLevel
        || effect == RoomEffectParam::kSetCanChange) {
        if (InterpValue(param->mScope0, param->mData0, 0, 0, &value0, 0) == -1)
            return -1;
    }
    if (effect == RoomEffectParam::kSetColorIntensity || effect == RoomEffectParam::kSetWeatherState) {
        if (InterpValue(param->mScope1, param->mData1, 0, 0, &value1, 0) == -1)
            return -1;
    }
    f32 operand0 = value0;
    f32 operand1 = value1;
    if ((s16)room < 0)
        return 0;
    OBJECT_ERROR_CHECK(RoomManager::GetRoomManager()->GetRoom(room), 0x28);
    switch (effect) {
    case RoomEffectParam::kSetIntensity:
        operand0 *= 1.0f / 512.0f;
        RoomManager::SetRoomIntensityScale(room, notRoom, operand0);
        return 1;
    case RoomEffectParam::kSetColorIntensity:
        OBJECT_ERROR_CHECK(!(operand0 >= 3.0f), 0xd);
        operand1 *= 1.0f / 512.0f;
        RoomManager::SetRoomIntensityColorScale(room, notRoom, (int)operand0, operand1);
        return 1;
    case RoomEffectParam::kLightning:
        GetWeatherManager()->TriggerLightningEffect();
        return 1;
    case RoomEffectParam::kNothing3:
        return 1;
    case RoomEffectParam::kNothing4:
        return 1;
    case RoomEffectParam::kGetWeatherState:
        mTemps[0] = GetWeatherManager()->GetWeatherState();
        mTemps[1] = GetWeatherManager()->GetWeatherStateSequenceNumber();
        return 1;
    case RoomEffectParam::kSetWeatherState:
        OBJECT_ERROR_CHECK(!(operand0 >= 4.0f), 0xd);
        OBJECT_ERROR_CHECK(!(operand1 >= GetWeatherManager()->GetNumWeatherSequences(
                               WeatherManager::ms_szWeatherStateNames[(s16)operand0])), 0xd);
        GetWeatherManager()->SetWeatherState(WeatherManager::ms_szWeatherStateNames[(s16)operand0],
                                             (int)operand1, false);
        return 1;
    case RoomEffectParam::kGetRainLevel:
        if (GetWeatherManager()->IsRaining())
            mTemps[0] = GetWeatherManager()->GetRainLevel();
        else
            mTemps[0] = 0;
        return 1;
    case RoomEffectParam::kSetRainLevel:
        OBJECT_ERROR_CHECK(!(operand0 >= 5.0f), 0xd);
        GetWeatherManager()->SetRainLevel((s16)operand0);
        return 1;
    case RoomEffectParam::kGetWindLevel:
        if (!GetWeatherManager()->IsWindDisabled())
            mTemps[0] = GetWeatherManager()->GetWindLevel();
        else
            mTemps[0] = 0;
        return 1;
    case RoomEffectParam::kSetWindLevel:
        OBJECT_ERROR_CHECK(!(operand0 >= 5.0f), 0xd);
        GetWeatherManager()->SetWindLevel((s16)operand0);
        return 1;
    case RoomEffectParam::kGetWindSpeed:
        mTemps[0] = (s16)GetWeatherManager()->GetWindSpeed();
        return 1;
    case RoomEffectParam::kSetWindSpeed:
        OBJECT_ERROR_CHECK(!(operand0 >= WeatherManager::MAX_WIND_SPEED), 0xd);
        GetWeatherManager()->SetWindSpeed(operand0);
        return 1;
    case RoomEffectParam::kGetWindDirection:
        mTemps[0] = GetObjectDirectionFromWorldDirectionVector(GetWeatherManager()->GetWindDirection());
        return 1;
    case RoomEffectParam::kSetWindDirection: {
        OBJECT_ERROR_CHECK((s16)operand0 < 8, 0xd);
        EVec3 direction = GetWorldDirectionVectorFromObjectDirection((s16)operand0);
        GetWeatherManager()->SetWindDirection(direction);
        return 1;
    }
    case RoomEffectParam::kGetGloom:
        mTemps[0] = (s16)(GetWeatherManager()->GetGloomLevel() * 1000.0f);
        return 1;
    case RoomEffectParam::kSetGloom:
        GetWeatherManager()->SetGloomLevel(operand0 * 0.001f);
        return 1;
    case RoomEffectParam::kGetFog:
        mTemps[0] = (s16)(GetWeatherManager()->GetFogIntensity() * 1000.0f);
        return 1;
    case RoomEffectParam::kSetFog:
        GetWeatherManager()->SetFogIntensity(operand0 * 0.001f);
        return 1;
    case RoomEffectParam::kGetCloudLevel:
        mTemps[0] = GetWeatherManager()->GetCloudLevel();
        return 1;
    case RoomEffectParam::kSetCloudLevel:
        OBJECT_ERROR_CHECK(!(operand0 >= 3.0f), 0xd);
        GetWeatherManager()->SetCloudLevel((s16)operand0);
        return 1;
    case RoomEffectParam::kGet1000:
        mTemps[0] = 1000;
        return 1;
    case RoomEffectParam::kNothing22:
        return 1;
    case RoomEffectParam::kGetCanChange:
        mTemps[0] = GetWeatherManager()->GetWeatherCanChange();
        return 1;
    case RoomEffectParam::kSetCanChange:
        GetWeatherManager()->SetWeatherCanChange(operand0 != 0.0f);
        return 1;
    }
    return 0;
}

#ifdef NON_MATCHING
// 5 of 422 words with the group cast to u8 for IconGroup, 4 differences in 421 words as written.
// The game works the group out again for IconGroup's constructor, by shifting the unsigned word that
// the index came from; here GCSE keeps the first result. Tried: thirty spellings of that argument,
// the icon as unsigned, as a union with bit fields and through an accessor, six parameter types for
// the constructor, and the sprite test as an empty branch, nested, with a flag and duplicated.
// It needs a file of its own when it matches: its jump table has an even number of entries.
// Primitive 0x29: show an icon in a balloon over me or the stack object. Wii: SetBalloonParam.
class SetBalloonParam {
public:
    u16 mTarget;   // 0x00  bit 0 the stack object, 5 to 10 a local for GetLocalNum. Name ours
    s16 mIcon;     // 0x02  the index, and the group in the high byte. Name ours
    s16 mDuration; // 0x04  0 to take the balloon away, -1 for ever. Name ours
    u16 mOptions;  // 0x06  the balloon's type, then bits. Name ours

    // Wii's names.
    int GetOverStackObject() const { return mTarget & 1; }
    // BUG: one bit down where the field starts at bit 5, so local 1 reads as 16.
    int GetLocalNum() const { return (mTarget & 0x7e0) >> 1; }
    int GetIndex() const { return mIcon & 0xff; }
    int GetGroup() const { return (mIcon & 0xff00) >> 8; }
    IconGroup::BalloonType GetType() const { return (IconGroup::BalloonType)(mOptions & 0xff); }
    int GetShowWhenInactive() const { return (mOptions >> 8) & 1; }
    int GetShowNotSign() const { return (mOptions >> 9) & 1; }
    int GetReverse() const { return (mOptions >> 10) & 1; }
    int GetDurationIsInLoops() const { return (mOptions >> 11) & 1; }
    int GetOffsetByTemp0() const { return (mOptions >> 12) & 1; }
    int GetBlinkOption() const { return (mOptions >> 13) & 1; }
};

// A balloon that is showing stays when its group ranks higher than the new one's.
long cXObject::TrySetBalloon(StackElem *elem, XPrimParam *primParam)
{
    SetBalloonParam *param = (SetBalloonParam *)primParam;
    cXObject *object;
    if (param->GetOverStackObject()) {
        object = GetObjectFromID(elem->mStackObject);
        OBJECT_ERROR_CHECK(object, 0x15);
    } else {
        object = this;
    }
    if (!object || object->mSpriteSlots.size() == 0)
        return 1;
    SpriteSlot *slot = &object->mSpriteSlots[0];
    int priority;
    switch (param->GetGroup()) {
    case 10:
        priority = 0;
        break;
    case 4:
        priority = 2;
        break;
    case 9:
        priority = 3;
        break;
    default:
        priority = 1;
        break;
    }
    int index = param->GetIndex();
    if (slot->IsActive() && slot->mPriority > priority) {
        if (index == -1 || param->mDuration == 0)
            slot->mOptions |= 0x28;
        return 1;
    }
    slot->mPriority = priority;
    if (index == -1 || param->mDuration == 0) {
        slot->ActivateForTicks(0);
        return 1;
    }
    if (param->GetOffsetByTemp0())
        index += mTemps[0];
    slot->Reset();
    slot->mOptions = 4;
    slot->mPopSize = 1.2f;
    switch (param->GetGroup()) {
    case 6:
        if (index >= 15 && index <= 18)
            slot->mOptions = 0xd;
        slot->mPopSize = 1.5f;
        break;
    case 2:
        if (index >= 70 && index <= 71)
            slot->mOptions = 0xd;
        slot->mPopSize = 1.5f;
        break;
    case 9:
        if (index < 20)
            slot->mOptions = 0x10;
        else
            slot->mOptions = 0xd;
        break;
    case 10:
        slot->mOptions = 0;
        break;
    case 11:
        slot->mOptions = 0;
        break;
    case 13:
        slot->mOptions = 0xd;
        slot->mPopSize = 1.5f;
        break;
    }
    if (param->GetGroup() == 7) {
        switch (param->GetIndex()) {
        case 0: {
            cXObject *shown = GetObjectFromID(elem->mStackObject);
            if (!shown)
                return 1;
            slot->SetSprite(shown->GetSelector()->GetMasterSelector());
            break;
        }
        case 1: {
            Neighbor *neighbor = GetNeighborhood()->FindNeighborByIDJoined(elem->mStackObject);
            if (!neighbor || !neighbor->GetSelector())
                return 1;
            slot->SetSprite(neighbor->GetSelector());
            break;
        }
        case 2: {
            int local = param->GetLocalNum();
            OBJECT_ERROR_CHECK(local < elem->mNumLocals, 0x34);
            cXObject *shown = GetObjectFromID(elem->GetLocals()[local]);
            if (!shown)
                return 1;
            slot->SetSprite(shown->GetSelector()->GetMasterSelector());
            break;
        }
        default:
            return 1;
        }
    } else {
        if (param->GetGroup() != 9 || index >= 20) {
            IconGroup group(param->GetGroup());
            index = group.GetSpriteID(index);
            if (index == 0)
                return 1;
        }
        slot->SetSprite(index, 1, param->GetReverse());
    }
    if (param->GetBlinkOption()) {
        int ticks = mTemps[0];
        if (ticks <= 0)
            ticks = 500;
        slot->AlternateWithSprite(0, ticks);
    }
    slot->mBalloonSprite = IconGroup::GetBalloonSpriteID(param->GetType());
    if (param->GetShowNotSign()) {
        IconGroup group(1);
        slot->mOverlaySprite = group.GetSpriteID(3);
    } else {
        slot->mOverlaySprite = 0;
    }
    slot->mShowOverInactivePeople = param->GetShowWhenInactive();
    if (param->mDuration == -1)
        slot->ActivateForTicks(-1);
    else if (param->GetDurationIsInLoops())
        slot->ActivateForLoops(param->mDuration);
    else
        slot->ActivateForTicks(param->mDuration);
    object->mModule->ClearIdleStatus(object->mID);
    return 1;
}
#endif
