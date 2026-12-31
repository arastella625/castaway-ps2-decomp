#ifndef GAME_CAS_SIMBODYPARTSLEEVES_H
#define GAME_CAS_SIMBODYPARTSLEEVES_H

#pragma interface

#include "game/cas/SimBodyPart.h"

// Declares every virtual function this class overrides, in vtable order.
// The ones not defined in the .cpp are not decompiled yet.
class SimBodyPartSleeves : public SimBodyPart {
public:
    SimBodyPartSleeves() : field_0x24(2) {} // the Wii keeps it, PS2 inlines it
    virtual ~SimBodyPartSleeves();
    u8 field_0x24; // 0x24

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
    virtual u8 CalculateStyleIndexFromModelIndex(u8 modelIndex) const;
    virtual void SwitchToFirstAvailableDegradationStage();
    virtual s32 GetIsDamaged();
    virtual BitFlags<u32> ApplyDamage(const Weather::DamageEvent &event, s16 a);
    virtual BitFlags<u32> Degrade();
    virtual BitFlags<u32> Repair();

    // Not virtual.
    void SwitchToMatchTorsoSettings();
    // Wii's name: the sleeve's style count from the type table, 2 without one.
    void CalculateModelOffset(); // 0x13C840
};
// Inline so that CasSimDescription's destructor inlines it, as the game does.
#ifndef SIMBODYPART_DESTRUCTOR_OUT_OF_LINE // the class's own .cpp has the copy the vtable names
inline SimBodyPartSleeves::~SimBodyPartSleeves() {}
#endif
STATIC_ASSERT(SimBodyPartSleeves_size, sizeof(SimBodyPartSleeves) == 0x28);

#endif
