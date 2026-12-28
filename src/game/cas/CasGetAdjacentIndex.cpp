// Split from CasSimDescription.cpp, because the rebuild takes one jump table from a file.
#include "game/cas/CasSimDescription.h"
#include "game/cas/CasUtils.h"
#include "game/simulator/core/InventoryItems.h"

// The next choice (or the one before) for the part of the Sim the event names. Model codes and
// styles without a model are skipped, and so are textures the player hasn't the dyes for.
u8 CasSimDescription::GetAdjacentIndex(const CasEventChangeCharacter &event, bool next)
{
    int step = 1;
    if (!next)
        step = -1;
    u8 last = 0;
    u8 index = 0;
    switch ((u32)event.GetPart()) {
    case 0x0:
    case 0x6:
    case 0xa:
    case 0xd:
    case 0x12:
    case 0x13:
    case 0x1b:
    case 0x1e:
    case 0x20:
    case 0x23:
    case 0x25: {
        Character::eBodyPart type = CasEventChangeCharacter::GetBodyPart(event.GetPart());
        u8 part = GetBodyPartIndex(type);
        last = bodyParts[part]->GetNumPossibleClothingSets() - 1;
        index = bodyParts[part]->GetClothingSetIndex();
        break;
    }
    case 0xe: {
        Character::eBodyPart type = CasEventChangeCharacter::GetBodyPart(event.GetPart());
        u8 part = GetBodyPartIndex(type);
        index = bodyParts[part]->ModelCodeIndex();
        last = bodyParts[part]->GetNumPossibleModelCodes() - 1;
        u8 code = WRAP_INDEX(index + step, last);
        Sim::BodyPartGeometryTSC6 *set = bodyParts[part]->GetClothingSetData();
        while (set != 0 && code != index && index != 1) {
            if (code == 1) {
                code = WRAP_INDEX(code + step, last);
            } else {
                u8 model = bodyParts[part]->CalculateModelIndexFromModelCodeIndexAndStyleIndex(
                    code, bodyParts[part]->StyleIndex());
                if (set->modelIDs[model] != 0)
                    return code;
                code = WRAP_INDEX(code + step, last);
            }
        }
        return index;
    }
    case 0x2:
    case 0x8:
    case 0xb:
    case 0x10:
    case 0x15:
    case 0x1d:
    case 0x1f:
    case 0x22:
    case 0x24:
    case 0x26: {
        Character::eBodyPart type = CasEventChangeCharacter::GetBodyPart(event.GetPart());
        u8 part = GetBodyPartIndex(type);
        index = bodyParts[part]->TextureIndex();
        last = bodyParts[part]->GetNumPossibleTextureVariations() - 1;
        if (UseDyesForTextureVariation(type)) {
            InventoryItems *inventory = CasUtils::GetCASInventory();
            if (inventory != 0) {
                s16 owned[9];
                inventory->GetDyesInInventory(owned);
                u8 texture = WRAP_INDEX(index + step, last);
                while (texture != index) {
                    s16 needed[9];
                    bodyParts[part]->GetRequiredDyesForTextureVariation(texture, needed);
                    bool enough = true;
                    for (s16 i = 1; enough && i < 9; i++) {
                        if (needed[i] > owned[i])
                            enough = false;
                    }
                    if (enough)
                        return texture;
                    texture = WRAP_INDEX(texture + step, last);
                }
            }
        }
        break;
    }
    case 0x4:
    case 0x7:
    case 0xf:
    case 0x14:
    case 0x1c:
    case 0x21: {
        Character::eBodyPart type = CasEventChangeCharacter::GetBodyPart(event.GetPart());
        u8 part = GetBodyPartIndex(type);
        index = bodyParts[part]->StyleIndex();
        last = bodyParts[part]->GetNumPossibleStyles(bodyParts[part]->ModelCodeIndex()) - 1;
        Sim::BodyPartGeometryTSC6 *set = bodyParts[part]->GetClothingSetData();
        u8 style = WRAP_INDEX(index + step, last);
        while (set != 0 && style != index) {
            if (set->modelIDs[style] != 0)
                return style;
            style = WRAP_INDEX(style + step, last);
        }
        return index;
    }
    case 0x17:
    case 0x18:
    case 0x19:
    case 0x1a: {
        Sim::eTattooLocation location = CasEventChangeCharacter::GetTattooLocation(event.GetPart());
        last = CasUtils::GetNumTattooTextures(GetFlag(0), location) - 1;
        index = tattooIndices[location];
        break;
    }
    case 0x27:
        return bodyType == 0;
    case 0x2b:
        index = skinColor;
        last = 4;
        break;
    }
    return WRAP_INDEX(index + step, last);
}
