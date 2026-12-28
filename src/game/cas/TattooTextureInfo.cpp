// Split from CasSimDescription.cpp: the game inlines the body parts' own GetType, GetLayoutMapRect
// and GetLayoutMapNumber here, so this file defines them again as inline. The copies the
// vtables point at are in the SimBodyPart files.
#include "game/cas/CasSimDescription.h"
#include "game/cas/CasUtils.h"

inline int SimBodyPartSleeves::GetType() const { return 0x27; }
inline int SimBodyPartSleeves::GetLayoutMapNumber() const { return 0; }
inline TRect<u16> SimBodyPartSleeves::GetLayoutMapRect() const { return TRect<u16>(0, 0x40, 0x80, 0x80); }

inline int SimBodyPartHead::GetType() const { return 0x1a; }
inline int SimBodyPartHead::GetLayoutMapNumber() const { return 0; }
inline TRect<u16> SimBodyPartHead::GetLayoutMapRect() const { return TRect<u16>(0, 0, 0x40, 0x40); }

inline int SimBodyPartTorso::GetType() const { return 0x1e; }
inline int SimBodyPartTorso::GetLayoutMapNumber() const { return 1; }
inline TRect<u16> SimBodyPartTorso::GetLayoutMapRect() const { return TRect<u16>(0, 0, 0x80, 0x80); }

inline int SimBodyPartLowerBody::GetType() const { return 0x1f; }
inline int SimBodyPartLowerBody::GetLayoutMapNumber() const { return 3; }
inline TRect<u16> SimBodyPartLowerBody::GetLayoutMapRect() const { return TRect<u16>(0, 0, 0x80, 0x80); }

// Which tattoo textures go into one map of the Sim's skin, and where. Returns how many.
int CasSimDescription::GetTattooTextureInfo(Sim::eSimPartsMapLocation location, TextureBlendInfo *info, bool a) const
{
    switch ((int)location) {
    case 0:
        info[0].part = (Character::eBodyPart)sleeves.GetType();
        info[0].rect = sleeves.GetLayoutMapRect();
        info[0].layoutMapNumber = sleeves.GetLayoutMapNumber();
        info[0].textureID = CasUtils::GetGameStateTextureID(
            textureInfo->tattooTextures[0][tattooIndices[0]].textureID, a);
        info[0].reflectionMaskID = 0;
        info[1].part = (Character::eBodyPart)head.GetType();
        info[1].rect = head.GetLayoutMapRect();
        info[1].layoutMapNumber = head.GetLayoutMapNumber();
        info[1].textureID = CasUtils::GetGameStateTextureID(
            textureInfo->tattooTextures[3][tattooIndices[3]].textureID, a);
        info[1].reflectionMaskID = 0;
        return 2;
    case 1:
        info[0].part = (Character::eBodyPart)torso.GetType();
        info[0].rect = torso.GetLayoutMapRect();
        info[0].layoutMapNumber = torso.GetLayoutMapNumber();
        info[0].textureID = CasUtils::GetGameStateTextureID(
            textureInfo->tattooTextures[1][tattooIndices[1]].textureID, a);
        info[0].reflectionMaskID = 0;
        return 1;
    case 3:
        info[0].part = (Character::eBodyPart)lowerBody.GetType();
        info[0].rect = lowerBody.GetLayoutMapRect();
        info[0].layoutMapNumber = lowerBody.GetLayoutMapNumber();
        info[0].textureID = CasUtils::GetGameStateTextureID(
            textureInfo->tattooTextures[2][tattooIndices[2]].textureID, a);
        info[0].reflectionMaskID = 0;
        return 1;
    case 2:
        break;
    }
    return 0;
}
