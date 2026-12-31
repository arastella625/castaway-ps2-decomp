#ifndef GAME_CAS_SIMBODYPARTLOWERBODY_H
#define GAME_CAS_SIMBODYPARTLOWERBODY_H

#pragma interface

#include "game/cas/SimBodyPart.h"

// Declares every virtual function this class overrides, in vtable order.
// The ones not defined in the .cpp are not decompiled yet.
class SimBodyPartLowerBody : public SimBodyPart {
public:
    virtual ~SimBodyPartLowerBody();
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
};
// Inline so that CasSimDescription's destructor inlines it, as the game does.
#ifndef SIMBODYPART_DESTRUCTOR_OUT_OF_LINE // the class's own .cpp has the copy the vtable names
inline SimBodyPartLowerBody::~SimBodyPartLowerBody() {}
#endif
STATIC_ASSERT(SimBodyPartLowerBody_size, sizeof(SimBodyPartLowerBody) == 0x24);

#endif
