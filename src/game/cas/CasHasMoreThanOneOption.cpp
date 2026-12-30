// Split from CasSimDescription.cpp, because the rebuild takes one jump table from a file.
#include "game/cas/CasSimDescription.h"
#include "game/cas/CasUtils.h"
#include "game/simulator/core/InventoryItems.h"

// Whether stepping through the choices for a part would change anything. Counts them the way
// GetAdjacentIndex walks them.
bool CasSimDescription::ChangeEventTypeHasMoreThanOneOption(CasEventChangeCharacter::CharacterPart part)
{
    u8 count = 0;
    switch ((u32)part) {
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
        Character::eBodyPart type = CasEventChangeCharacter::GetBodyPart(part);
        u8 index = GetBodyPartIndex(type);
        count = bodyParts[index]->GetNumPossibleClothingSets();
        break;
    }
    case 0xe: {
        if (GetFlag(0)) {
            count = 1;
            break;
        }
        Character::eBodyPart type = CasEventChangeCharacter::GetBodyPart(part);
        u8 index = GetBodyPartIndex(type);
        u8 current = bodyParts[index]->ModelCodeIndex();
        count = bodyParts[index]->GetNumPossibleModelCodes() - 1;
        u8 left = count - 1;
        u8 code = WRAP_INDEX(current + 1, count);
        Sim::BodyPartGeometryTSC6 *set = bodyParts[index]->GetClothingSetData();
        while (set != 0 && code != current && current != 1) {
            if (code == 1) {
                code = WRAP_INDEX(code + 1, count);
            } else {
                u8 model = bodyParts[index]->CalculateModelIndexFromModelCodeIndexAndStyleIndex(
                    code, bodyParts[index]->StyleIndex());
                if (set->modelIDs[model] == 0)
                    left = left - 1;
                code = WRAP_INDEX(code + 1, count);
            }
        }
        count = left + 1;
        break;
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
        Character::eBodyPart type = CasEventChangeCharacter::GetBodyPart(part);
        u8 index = GetBodyPartIndex(type);
        count = bodyParts[index]->GetNumPossibleTextureVariations() - 1;
        u8 left = count;
        if (UseDyesForTextureVariation(type)) {
            InventoryItems *inventory = CasUtils::GetCASInventory();
            if (inventory == 0)
                break;
            s16 owned[9];
            inventory->GetDyesInInventory(owned);
            u8 current = bodyParts[index]->TextureIndex();
            u8 texture = WRAP_INDEX(current + 1, count);
            Sim::BodyPartGeometryTSC6 *set = bodyParts[index]->GetClothingSetData();
            while (set != 0 && texture != current) {
                s16 needed[9];
                bodyParts[index]->GetRequiredDyesForTextureVariation(texture, needed);
                bool enough = true;
                for (s16 i = 1; enough && i < 9; i++) {
                    if (needed[i] > owned[i])
                        enough = false;
                }
                if (!enough)
                    left = left - 1;
                texture = WRAP_INDEX(texture + 1, count);
            }
        }
        count = left + 1;
        break;
    }
    case 0x1:
    case 0x4:
    case 0x7:
        return false;
    case 0x14:
    case 0x1c:
    case 0x21: {
        Character::eBodyPart type = CasEventChangeCharacter::GetBodyPart(part);
        u8 index = GetBodyPartIndex(type);
        u8 current = bodyParts[index]->StyleIndex();
        count = bodyParts[index]->GetNumPossibleStyles(bodyParts[index]->ModelCodeIndex()) - 1;
        Sim::BodyPartGeometryTSC6 *set = bodyParts[index]->GetClothingSetData();
        if (set->modelIDs.size() == 0) {
            count = 1;
            break;
        }
        u8 left = count;
        u8 style = WRAP_INDEX(current + 1, count);
        while (set != 0 && style != current) {
            if (set->modelIDs[style] == 0)
                left = left - 1;
            style = WRAP_INDEX(style + 1, count);
        }
        count = left + 1;
        break;
    }
    // BUG: no break, so the count of styles is lost and the tattoos are counted instead.
    case 0xf: {
        Character::eBodyPart type = CasEventChangeCharacter::GetBodyPart(part);
        u8 index = GetBodyPartIndex(type);
        u8 current = bodyParts[index]->StyleIndex();
        count = bodyParts[index]->GetNumPossibleStyles(bodyParts[index]->ModelCodeIndex()) - 1;
        Sim::BodyPartGeometryTSC6 *set = bodyParts[index]->GetClothingSetData();
        u8 left = count;
        u8 style = WRAP_INDEX(current + 1, count);
        while (set != 0 && style != current) {
            if (set->modelIDs[style] == 0) 
                left = left - 1;
            style = WRAP_INDEX(style + 1, count);
        }
        count = left + 1;
    }
    case 0x17:
    case 0x18:
    case 0x19:
    case 0x1a: {
        Sim::eTattooLocation location = CasEventChangeCharacter::GetTattooLocation(part);
        count = CasUtils::GetNumTattooTextures(GetFlag(0), location);
        break;
    }
    case 0x27:
        return true;
    case 0x2b:
        count = 5;
        break;
    }
    return count > 1;
}
