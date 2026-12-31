#ifndef GAME_CAS_SIMBODYPARTHEAD_H
#define GAME_CAS_SIMBODYPARTHEAD_H

#pragma interface

#include "game/cas/SimBodyPart.h"

// Declares every virtual function this class overrides, in vtable order.
// The ones not defined in the .cpp are not decompiled yet.
class SimBodyPartHead : public SimBodyPart {
public:
    virtual ~SimBodyPartHead();
    virtual void Validate();
    virtual int GetType() const;
    virtual int GetBodyPartIndex() const;
    virtual int GetBodyPartDBIndex() const;
    virtual int GetTattooLocation() const;
    virtual bool IsLayered() const;
    virtual bool IsRequiredBodyPart() const;
    virtual int GetLayoutMapNumber() const;
    virtual TRect<u16> GetLayoutMapRect() const;
    virtual int GetImageModelSetType() const;
    virtual u8 CalculateModelIndexFromModelCodeIndexAndStyleIndex(u8 modelCodeIndex, u8 styleIndex) const;
    virtual u8 CalculateModelCodeIndexFromModelIndex(u8 modelIndex) const;
    virtual u8 CalculateStyleIndexFromModelIndex(u8 modelIndex) const;
    virtual s32 GetIsDamaged();
    virtual s32 GetCurrentHitPoints();
    virtual BitFlags<u32> ApplyDamage(const Weather::DamageEvent &event, s16 a);
};
// Inline so that CasSimDescription's destructor inlines it, as the game does.
#ifndef SIMBODYPART_DESTRUCTOR_OUT_OF_LINE // the class's own .cpp has the copy the vtable names
inline SimBodyPartHead::~SimBodyPartHead() {}
#endif
STATIC_ASSERT(SimBodyPartHead_size, sizeof(SimBodyPartHead) == 0x24);

#endif
