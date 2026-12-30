#ifndef GAME_UI_TARGETS_CAS_CASTARGETTSC6INLINE_H
#define GAME_UI_TARGETS_CAS_CASTARGETTSC6INLINE_H

// CASTargetTSC6's helpers that more than one of its files contains.

#include "game/ui/targets/cas/CASTargetTSC6.h"

// Wii: vector::back, whose value the assignment copies through a temporary.
static inline CASTargetTSC6::CASUIScreenState
LastState(eastl::vector<CASTargetTSC6::CASUIScreenState, eastl::allocator> &states)
{
    return *(states.end() - 1);
}

// The game's out-of-line copy is 0x2945C8; PrintCurrentAndMaxOptionString contains the body.
inline Character::eBodyPart CASTargetTSC6::ConvertPartUIFocusToBodyPartInline(int focus)
{
    switch (focus) {
    case 18:
    case 19:
    case 20:
    case 21:
    case 22:
    case 24:
    case 33:
        return (Character::eBodyPart)0x1a;
    case 32:
        return (Character::eBodyPart)0x1b;
    case 12:
    case 29:
        return (Character::eBodyPart)0x1c;
    case 35:
    case 44:
        return (Character::eBodyPart)0x1e;
    case 37:
        return (Character::eBodyPart)0x1f;
    case 38:
        return (Character::eBodyPart)0x20;
    case 30:
        return (Character::eBodyPart)0x21;
    case 31:
        return (Character::eBodyPart)0x1d;
    case 40:
        return (Character::eBodyPart)0x23;
    case 41:
        return (Character::eBodyPart)0x24;
    case 42:
        return (Character::eBodyPart)0x22;
    case 45:
        return (Character::eBodyPart)0x27;
    }
    return (Character::eBodyPart)0x28;
}

#endif
