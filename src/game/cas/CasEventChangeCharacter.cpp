#include "game/cas/CasSimDescription.h"

// Which body part a Create-a-Sim choice belongs to; the unused part for the choices that are not
// about one (1 and 5, and the four tattoos at 0x17).
Character::eBodyPart CasEventChangeCharacter::GetBodyPart(CharacterPart part)
{
    switch ((u32)part) {
    case 0:
    case 2:
    case 3:
        return (Character::eBodyPart)0x1e;
    case 4:
        return (Character::eBodyPart)0x27;
    case 6:
    case 7:
    case 8:
    case 9:
        return (Character::eBodyPart)0x1f;
    case 10:
    case 11:
    case 12:
        return (Character::eBodyPart)0x20;
    case 13:
    case 14:
    case 15:
    case 16:
    case 17:
        return (Character::eBodyPart)0x1c;
    case 18:
        return (Character::eBodyPart)0x1a;
    case 19:
    case 20:
    case 21:
    case 22:
        return (Character::eBodyPart)0x1b;
    case 27:
    case 28:
    case 29:
        return (Character::eBodyPart)0x21;
    case 30:
    case 31:
        return (Character::eBodyPart)0x1d;
    case 32:
    case 33:
    case 34:
        return (Character::eBodyPart)0x23;
    case 35:
    case 36:
        return (Character::eBodyPart)0x22;
    case 37:
    case 38:
        return (Character::eBodyPart)0x24;
    }
    return (Character::eBodyPart)0x28;
}

Sim::eTattooLocation CasEventChangeCharacter::GetTattooLocation(CharacterPart part)
{
    switch ((int)part) {
    case 0x17:
        return (Sim::eTattooLocation)0;
    case 0x18:
        return (Sim::eTattooLocation)1;
    case 0x19:
        return (Sim::eTattooLocation)2;
    case 0x1a:
        return (Sim::eTattooLocation)3;
    }
    return (Sim::eTattooLocation)0;
}

void CasEventChangeCharacter::Log() const
{
}
