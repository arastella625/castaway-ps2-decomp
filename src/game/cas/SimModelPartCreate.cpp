#include "game/cas/SimModelPart.h"

SimModelPart *SimModelPart::CreateInstance(Character::eBodyPart part)
{
    switch (part) {
    case 0x1a:
        return new SimModelPartHead;
    case 0x1b:
        return new SimModelPartFacialFeature;
    case 0x1c:
        return new SimModelPartHair;
    case 0x1d:
        return new SimModelPartGlasses;
    case 0x1e:
        return new SimModelPartTorso;
    case 0x1f:
        return new SimModelPartLowerBody;
    case 0x20:
        return new SimModelPartShoes;
    case 0x21:
        return new SimModelPartHat;
    case 0x22:
        return new SimModelPartNecklaceEarring;
    case 0x23:
        return new SimModelPartArmAccessory;
    case 0x24:
        return new SimModelPartBelt;
    case 0x25:
        return new SimModelPartAddonUpperBody;
    case 0x26:
        return new SimModelPartAddonLowerBody;
    case 0x27:
        return new SimModelPartSleeves;
    case 0x28:
        return new SimModelPartUnused;
    default:
        return new SimModelPartUnused;
    }
}
