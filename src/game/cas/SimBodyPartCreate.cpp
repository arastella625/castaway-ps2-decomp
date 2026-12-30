// SimBodyPart::CreateInstance, which needs every subclass.

#include "game/cas/SimBodyPart.h"

#include "game/cas/SimBodyPartAddonLowerBody.h"
#include "game/cas/SimBodyPartAddonUpperBody.h"
#include "game/cas/SimBodyPartArmAccessory.h"
#include "game/cas/SimBodyPartBelt.h"
#include "game/cas/SimBodyPartFacialFeature.h"
#include "game/cas/SimBodyPartGlasses.h"
#include "game/cas/SimBodyPartHair.h"
#include "game/cas/SimBodyPartHat.h"
#include "game/cas/SimBodyPartHead.h"
#include "game/cas/SimBodyPartLowerBody.h"
#include "game/cas/SimBodyPartNecklaceEarring.h"
#include "game/cas/SimBodyPartShoes.h"
#include "game/cas/SimBodyPartSleeves.h"
#include "game/cas/SimBodyPartTorso.h"
#include "game/cas/SimBodyPartUnused.h"

SimBodyPart *SimBodyPart::CreateInstance(Character::eBodyPart part, bool male)
{
    SimBodyPart *created;
    switch (part) {
    case 0x1a:
        created = new SimBodyPartHead;
        break;
    case 0x1b:
        created = new SimBodyPartFacialFeature;
        break;
    case 0x1c:
        created = new SimBodyPartHair;
        break;
    case 0x1d:
        created = new SimBodyPartGlasses;
        break;
    case 0x1e:
        created = new SimBodyPartTorso;
        break;
    case 0x1f:
        created = new SimBodyPartLowerBody;
        break;
    case 0x20:
        created = new SimBodyPartShoes;
        break;
    case 0x21:
        created = new SimBodyPartHat;
        break;
    case 0x22:
        created = new SimBodyPartNecklaceEarring;
        break;
    case 0x23:
        created = new SimBodyPartArmAccessory;
        break;
    case 0x24:
        created = new SimBodyPartBelt;
        break;
    case 0x25:
        created = new SimBodyPartAddonLowerBody;
        break;
    case 0x26:
        created = new SimBodyPartAddonUpperBody;
        break;
    case 0x27:
        created = new SimBodyPartSleeves;
        break;
    case 0x28:
    default:
        created = new SimBodyPartUnused;
        break;
    }
    created->Init(male);
    return created;
}
