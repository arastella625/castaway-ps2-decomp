#include "game/cas/CasSimDescription.h"

#include "common/EResourceManager.h"
#include "common/ReconBuffer.h"
#include "common/StringFunctions.h"
#include "engine/effects/EffectsManager.h"
#include "game/cas/CasUtils.h"
#include "game/cas/LatticeParam.h"
#include "game/simulator/core/ClothingItem.h"
#include "game/simulator/core/Family.h"
#include "game/simulator/core/InventoryItems.h"
#include "game/simulator/core/Neighborhood.h"

Character::eSpecies CasSimDescription::GetSpecies() const
{
    return (Character::eSpecies)(flags[0] == false);
}

int CasSimDescription::GetSimType() const
{
    return 0;
}

// Resets the sim. `a` becomes flag 0. With `b`, only the clothes from part 0x1d on are
// reset and the rest of the sim is kept. `c` also gives the sim the default names.
void CasSimDescription::ClearSim(bool a, bool b, bool c)
{
    bool oldFlag = GetFlag(0);
    if (c) {
        if (!b) {
            SetFlag(1, false);
            SetFlag(0, a);
            field_0x80 = -1;
            ewcsncpy(firstName, _globals.GetNewUIString("default_player1_first_name", 0), 32);
            firstName[31] = 0;
            ewcsncpy(lastName, _globals.GetNewUIString("default_player1_last_name", 0), 32);
            lastName[31] = 0;
        }
    }
    if (textureInfo == 0 || oldFlag != GetFlag(0))
        InitQuickdataPointers();
    magic = -275;
    version = 7;
    for (u8 part = b ? 0x1d : 0x1a; part <= 0x28; part++)
        bodyParts[part - 0x1a]->SetToDefault(a);
    if (!b) {
        BodyType() = 0;
        SkinColor() = 0;
        skinTextureOffset = 0;
        skinHitPoints = typeInfo->skinHitPointsPerState;
        int column = a == false;
        for (int i = 0; i < Sim::TATTOO_LOCATION_COUNT; i++)
            tattooIndices[i] = gDefaultTattooIndices[i][column];
        Character::eSpecies species = GetSpecies();
        LatticeParam *lattice = LatticeParam::Instance();
        for (int i = 0; i < Sim::LATTICE_MORPH_REGION_COUNT; i++)
            LatticeMorphValue((Sim::eLatticeMorphRegion)i)
                = lattice->GetMorphValNormal(species, (Sim::eLatticeMorphRegion)i);
        MorphTargetParam *morph = MorphTargetParam::Instance();
        for (int i = 0; i < Sim::MORPH_TARGET_REGION_COUNT; i++)
            MorphTargetValue((Sim::eMorphTargetRegion)i)
                = morph->GetMorphValNormal(species, (Sim::eMorphTargetRegion)i);
        for (u32 i = 0; i < PERSONALITY_COUNT; i++)
            personalityValues[i] = zodiacPersonalityValues[0][i];
        archetype = 0;
    }
}

// Reads or writes a saved sim. Streams older than version 4 have a different layout and
// go to DoStreamTSC5. The second parameter is not used; the version is the one in the stream.
void CasSimDescription::DoStream(ReconBuffer *buffer, int unused, bool a)
{
    if (a)
        buffer->Recon16(&magic, 1);
    else
        magic = -275;
    buffer->Recon8(&version, 1);
    if (version < 7) {
        if (version < 4) {
            DoStreamTSC5(buffer);
            return;
        }
    }
    buffer->Recon16((s16 *)firstName, 32);
    buffer->Recon16((s16 *)lastName, 32);
    buffer->Recon32((int *)&flags, 1);
    if (buffer->IsReading())
        InitQuickdataPointers();
    if (version >= 5)
        buffer->Recon32(&field_0x80, 1);
    for (int i = 0; i < Character::BODY_PART_COUNT; i++)
        bodyParts[i]->DoStream(buffer, version);
    buffer->ReconFloat(latticeMorphValues, 4);
    buffer->ReconFloat(morphTargetValues, 4);
    buffer->Recon8((s8 *)tattooIndices, 4);
    buffer->Recon8((s8 *)personalityValues, 5);
    buffer->Recon8((s8 *)&archetype, 1);
    buffer->Recon8((s8 *)&bodyType, 1);
    buffer->Recon8((s8 *)&skinColor, 1);
    buffer->Recon8((s8 *)&skinTextureOffset, 1);
    if (version >= 6)
        buffer->Recon16(&skinHitPoints, 1);
    if (buffer->IsReading())
        version = 7;
}

// Streams older than version 4: only the names are kept, the rest is read past.
void CasSimDescription::DoStreamTSC5(ReconBuffer *buffer)
{
    s8 byte = 0;
    bool flag = false;
    f32 value = 0.0f;
    buffer->Recon16((s16 *)firstName, 32);
    buffer->Recon16((s16 *)lastName, 32);
    buffer->ReconBool(&flag);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->ReconBool(&flag);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->ReconBool(&flag);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->ReconBool(&flag);
    buffer->ReconBool(&flag);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->ReconFloat(&value, 1);
    buffer->ReconFloat(&value, 1);
    buffer->ReconFloat(&value, 1);
    buffer->ReconFloat(&value, 1);
    buffer->ReconFloat(&value, 1);
    buffer->ReconFloat(&value, 1);
    buffer->ReconFloat(&value, 1);
    buffer->ReconFloat(&value, 1);
    for (int i = 0; i < 3; i++)
        buffer->Recon8(&byte, 1);
    buffer->ReconBool(&flag);
    for (int i = 0; i < 5; i++)
        buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    if (version >= 2)
        buffer->Recon8(&byte, 1);
    if (buffer->IsReading())
        version = 7;
}

// The same for a pet of the earlier game, which carries its version in the stream.
void CasSimDescription::DoStreamTSC5Pet(ReconBuffer *buffer, int version, bool a)
{
    s8 petVersion = 0;
    s8 byte = 0;
    s16 word = 0;
    bool flag = false;
    f32 value = 0.0f;
    if (a)
        buffer->Recon16(&magic, 1);
    else
        magic = -275;
    buffer->ReconBool(&flag);
    buffer->Recon8(&petVersion, 1);
    buffer->Recon16((s16 *)firstName, 32);
    buffer->Recon16((s16 *)lastName, 32);
    buffer->ReconBool(&flag);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    if (petVersion >= 4) {
        buffer->Recon16(&word, 1);
        buffer->Recon16(&word, 1);
        buffer->Recon16(&word, 1);
        buffer->Recon16(&word, 1);
    } else {
        buffer->Recon8(&byte, 1);
        buffer->Recon8(&byte, 1);
        buffer->Recon8(&byte, 1);
        if (petVersion >= 2)
            buffer->Recon8(&byte, 1);
    }
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->ReconFloat(&value, 1);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->ReconFloat(&value, 1);
    buffer->Recon8(&byte, 1);
    buffer->Recon8(&byte, 1);
    buffer->ReconFloat(&value, 1);
    buffer->ReconFloat(&value, 1);
    buffer->Recon8(&byte, 1);
    if (petVersion >= 3) {
        for (int i = 0; i < 5; i++)
            buffer->Recon8(&byte, 1);
        buffer->Recon8(&byte, 1);
    }
    if (buffer->IsReading())
        this->version = 7;
}

#ifdef NON_MATCHING
// 1 of 304 words differs. The game starts the first name's loop with `move a0,a1`, a copy of
// the flag's 0; ours loads the 0 again, as both do in the last name's loop. Tried: the counter
// set from the flag, one counter for both loops, int and u8 counters, the search as an inline
// function, a goto and a flag test in the loop's condition.
// Sprintf with three floats passed as singles, as SPRINTF_FLOAT does for one.
typedef int (*SprintfRange)(char *buffer, const char *format, f32 value, int index, f32 start, f32 end);
#define SPRINTF_RANGE ((SprintfRange)(int (*)(char *, const char *, ...))Sprintf)

// Puts back into range whatever a saved Sim has wrong.
void CasSimDescription::Verify()
{
    char text[0x200];
    u32 i;
    bool terminated = false;
    for (u32 i = terminated; i < 32; i++) {
        if (firstName[i] == 0) {
            terminated = true;
            break;
        }
    }
    if (!terminated) {
        AssertWithInfoOutOfLine("first name is not null-terminated");
        ewcsncpy(firstName, _globals.GetNewUIString("default_player1_first_name", 0), 32);
        firstName[31] = 0;
    }
    terminated = false;
    for (u32 i = 0; i < 32; i++) {
        if (lastName[i] == 0) {
            terminated = true;
            break;
        }
    }
    if (!terminated) {
        AssertWithInfoOutOfLine("last name is not null-terminated");
        ewcsncpy(lastName, _globals.GetNewUIString("default_player1_last_name", 0), 32);
        lastName[31] = 0;
    }
    if (bodyType != 0 && bodyType != 1) {
        Sprintf(text, "Invalid Body Type: %d.  Must be %d or %d.  Resetting to %d", bodyType, 0, 1, 0);
        AssertWithInfoOutOfLine(text);
        BodyType() = 0;
    }
    if (skinColor >= 5) {
        Sprintf(text, "Bad skin color: %d.  Resetting to %d", skinColor, 0);
        AssertWithInfoOutOfLine(text);
        SkinColor() = 0;
    }
    for (u8 part = 0x1a; part <= 0x28; part++)
        bodyParts[(u8)(part - 0x1a)]->Validate();
    Character::eSpecies species = GetSpecies();
    LatticeParam *lattice = LatticeParam::Instance();
    for (int i = 0; i < Sim::LATTICE_MORPH_REGION_COUNT; i++) {
        Sim::eLatticeMorphRegion region = (Sim::eLatticeMorphRegion)i;
        if (latticeMorphValues[i] < lattice->GetMorphValStart(species, region)
            || latticeMorphValues[i] > lattice->GetMorphValEnd(species, region)) {
            SPRINTF_RANGE(text, "bad lattice morph value %f for index %d.  Must be in range [%f,%f]",
                          latticeMorphValues[i], i, lattice->GetMorphValStart(species, region),
                          lattice->GetMorphValEnd(species, region));
            AssertWithInfoOutOfLine(text);
            latticeMorphValues[i] = lattice->GetMorphValNormal(species, region);
        }
    }
    MorphTargetParam *morph = MorphTargetParam::Instance();
    for (int i = 0; i < Sim::MORPH_TARGET_REGION_COUNT; i++) {
        Sim::eMorphTargetRegion region = (Sim::eMorphTargetRegion)i;
        if (morphTargetValues[i] < morph->GetMorphValStart(species, region)
            || morphTargetValues[i] > morph->GetMorphValEnd(species, region)) {
            SPRINTF_RANGE(text, "bad morph target value %f for index %d.  Must be in range [%f,%f]",
                          morphTargetValues[i], i, morph->GetMorphValStart(species, region),
                          morph->GetMorphValEnd(species, region));
            AssertWithInfoOutOfLine(text);
            morphTargetValues[i] = morph->GetMorphValNormal(species, region);
        }
    }
    bool valid = true;
    for (i = 0; i < PERSONALITY_COUNT; i++) {
        if (personalityValues[i] > 10) {
            Sprintf(text, "Bad Personality Value %d for index %i.  Must be in range [0,%d]", personalityValues[i],
                    i, 10);
            AssertWithInfoOutOfLine(text);
            valid = false;
            break;
        }
    }
    if (!valid) {
        for (i = 0; i < PERSONALITY_COUNT; i++)
            personalityValues[i] = zodiacPersonalityValues[0][i];
    }
    if (archetype > 11) {
        Sprintf(text, "Bad aspiration value %d.  Must be in range [0,%d]", archetype, 11);
        AssertWithInfoOutOfLine(text);
        archetype = 0;
    }
}
#endif

// Most values are read through the other sim's virtual getters and written through this
// sim's virtual accessors, one call each.
void CasSimDescription::CopyFrom(const CasSimDescription &other)
{
    if (this != &other) {
        magic = other.magic;
        version = other.version;
        flags = other.flags;
        field_0x80 = other.field_0x80;
        ewcsncpy(firstName, other.firstName, 32);
        ewcsncpy(lastName, other.lastName, 32);
        BodyType() = other.GetBodyType();
        SkinColor() = other.GetSkinColor();
        textureInfo = other.GetBodyData();
        typeInfo = other.GetBodyPartTypeInfoTable();
        InitBodyPartData();
        skinTextureOffset = other.skinTextureOffset;
        skinHitPoints = other.skinHitPoints;
        for (u8 part = 0x1a; part <= 0x28; part++)
            CopyBodyPart((Character::eBodyPart)part, other);
        for (int i = 0; i < Sim::TATTOO_LOCATION_COUNT; i++)
            tattooIndices[i] = other.GetTattooIndex((Sim::eTattooLocation)i);
        for (int i = 0; i < Sim::LATTICE_MORPH_REGION_COUNT; i++)
            LatticeMorphValue((Sim::eLatticeMorphRegion)i) = other.GetLatticeMorphValue((Sim::eLatticeMorphRegion)i);
        for (int i = 0; i < Sim::MORPH_TARGET_REGION_COUNT; i++)
            MorphTargetValue((Sim::eMorphTargetRegion)i) = other.GetMorphTargetValue((Sim::eMorphTargetRegion)i);
        for (int i = 0; i < PERSONALITY_COUNT; i++)
            PersonalityValue((PersonalityEnum)i) = other.GetPersonalityValue((PersonalityEnum)i);
        Archetype() = other.GetArchetype();
    }
}

void CasSimDescription::CopyBodyPart(Character::eBodyPart part, const CasSimDescription &other)
{
    u8 index = GetBodyPartIndex(part);
    SimBodyPart *source = other.GetBodyPartByIndex(index);
    if (source != 0) {
        bodyParts[index]->CopyFrom(source);
    } else {
        bodyParts[index]->SetClothingSetIndex(other.GetClothingSetIndex(part));
        bodyParts[index]->SwitchToFirstAvailableDegradationStage();
    }
}

u8 CasSimDescription::GetClothingSetIndex(Character::eBodyPart part) const
{
    return bodyParts[GetBodyPartIndex(part)]->clothingSetIndex;
}

void CasSimDescription::SetClothingSetIndex(Character::eBodyPart part, u8 index)
{
    bodyParts[GetBodyPartIndex(part)]->SetClothingSetIndex(index);
}

u8 CasSimDescription::GetTextureIndex(Character::eBodyPart part) const
{
    return bodyParts[GetBodyPartIndex(part)]->textureIndex;
}

void CasSimDescription::SetTextureIndex(Character::eBodyPart part, u8 index)
{
    bodyParts[GetBodyPartIndex(part)]->textureIndex = index;
}

u8 &CasSimDescription::TextureIndex(Character::eBodyPart part)
{
    return bodyParts[GetBodyPartIndex(part)]->textureIndex;
}

u8 CasSimDescription::GetStyleIndex(Character::eBodyPart part) const
{
    return bodyParts[GetBodyPartIndex(part)]->styleIndex;
}

void CasSimDescription::SetStyleIndex(Character::eBodyPart part, u8 index)
{
    bodyParts[GetBodyPartIndex(part)]->styleIndex = index;
}

u8 &CasSimDescription::StyleIndex(Character::eBodyPart part)
{
    return bodyParts[GetBodyPartIndex(part)]->styleIndex;
}

u8 CasSimDescription::GetModelCodeIndex(Character::eBodyPart part) const
{
    return bodyParts[GetBodyPartIndex(part)]->modelCodeIndex;
}

void CasSimDescription::SetModelCodeIndex(Character::eBodyPart part, u8 index)
{
    bodyParts[GetBodyPartIndex(part)]->modelCodeIndex = index;
}

u8 &CasSimDescription::ModelCodeIndex(Character::eBodyPart part)
{
    return bodyParts[GetBodyPartIndex(part)]->modelCodeIndex;
}

u8 CasSimDescription::GetTattooIndex(Sim::eTattooLocation location) const
{
    return tattooIndices[location];
}

u8 &CasSimDescription::TattooIndex(Sim::eTattooLocation location)
{
    return tattooIndices[location];
}

f32 CasSimDescription::GetLatticeMorphValue(Sim::eLatticeMorphRegion region) const
{
    return latticeMorphValues[region];
}

f32 &CasSimDescription::LatticeMorphValue(Sim::eLatticeMorphRegion region)
{
    return latticeMorphValues[region];
}

f32 CasSimDescription::GetMorphTargetValue(Sim::eMorphTargetRegion region) const
{
    return morphTargetValues[region];
}

void CasSimDescription::SetMorphTargetValue(Sim::eMorphTargetRegion region, f32 value)
{
    morphTargetValues[region] = value;
}

f32 &CasSimDescription::MorphTargetValue(Sim::eMorphTargetRegion region)
{
    return morphTargetValues[region];
}

f32 CasSimDescription::GetMorphTargetWeightScaleFactor()
{
    return 1.0f;
}

u8 CasSimDescription::GetPersonalityValue(PersonalityEnum personality) const
{
    return personalityValues[personality];
}

u8 &CasSimDescription::PersonalityValue(PersonalityEnum personality)
{
    return personalityValues[personality];
}

u8 *CasSimDescription::GetPersonalityArray()
{
    return personalityValues;
}

u8 CasSimDescription::GetArchetype() const
{
    return archetype;
}

u8 &CasSimDescription::Archetype()
{
    return archetype;
}

u8 CasSimDescription::GetBodyType() const
{
    return bodyType;
}

u8 &CasSimDescription::BodyType()
{
    return bodyType;
}

u8 CasSimDescription::GetSkinColor() const
{
    return skinColor;
}

u8 &CasSimDescription::SkinColor()
{
    return skinColor;
}

const char *CasSimDescription::GetTypeCode() const
{
    if (flags[0])
        return typeInfo->typeCodes[0];
    return typeInfo->typeCodes[1];
}

SimBodyPart *CasSimDescription::GetBodyPart(Character::eBodyPart part) const
{
    return bodyParts[GetBodyPartIndex(part)];
}

SimBodyPart *CasSimDescription::GetBodyPartByIndex(u8 index) const
{
    if (index < Character::BODY_PART_COUNT)
        return bodyParts[index];
    return 0;
}

u32 CasSimDescription::GetSkinTextureID(Sim::eSimPartsMapLocation location, bool a) const
{
    if (skinColor >= textureInfo->skins.size())
        return 0;
    u8 index = skinTextureOffset + typeInfo->skinTexturesPerLocation * location;
    Sim::BodyPartSkinTSC6 *skin = &textureInfo->skins[skinColor];
    if (skin == 0 || index >= skin->textureIDs.size())
        return 0;
    return CasUtils::GetGameStateTextureID(skin->textureIDs[index], a);
}

EString CasSimDescription::GetSkinTextureName(Sim::eSimPartsMapLocation location, bool a) const
{
    EString name;
    if (skinColor >= textureInfo->skins.size())
        return 0;
    u8 index = skinTextureOffset + typeInfo->skinTexturesPerLocation * location;
    Sim::BodyPartSkinTSC6 *skin = &textureInfo->skins[skinColor];
    if (skin == 0 || index >= skin->textureIDs.size())
        return 0;
    name.Format("%s_%u%s", skin->name, skinTextureOffset, a ? "_GAME" : "");
    return name;
}

u32 CasSimDescription::GetTattooTextureID(Sim::eTattooLocation location, bool a) const
{
    if (tattooIndices[location] >= (u8)textureInfo->tattooTextures[(u8)location].size())
        return 0;
    return CasUtils::GetGameStateTextureID(
        textureInfo->tattooTextures[(u8)location][tattooIndices[location]].textureID, a);
}

EString CasSimDescription::GetTattooClothingSetName(Sim::eTattooLocation location) const
{
    EString name;
    if (tattooIndices[location] < (u8)textureInfo->tattooTextures[(u8)location].size())
        name.Format("%s", textureInfo->tattooTextures[(u8)location][tattooIndices[location]].name);
    return name;
}

EString CasSimDescription::GetCompositeTextureBaseName() const
{
    EString name;
    name.Format("%S_%S", firstName, lastName);
    name.MakeLegalSymbolName();
    return name;
}

EString CasSimDescription::GetCompositeTextureName(const char *base, Sim::eSimPartsMapLocation location) const
{
    EString name;
    switch (location) {
    case 1:
        name.Format("%s_cur_%s", GetTypeCode(), base);
        break;
    case 2:
        name.Format("%s_cll_%s", GetTypeCode(), base);
        break;
    case 3:
        name.Format("%s_clr_%s", GetTypeCode(), base);
        break;
    case 0:
    default:
        name.Format("%s_cul_%s", GetTypeCode(), base);
        break;
    }
    return name;
}

u32 CasSimDescription::GetCompositeTextureID(const char *base, Sim::eSimPartsMapLocation location) const
{
    return EResourceManager::CalcId(GetCompositeTextureName(base, location).c_str(), true);
}

void CasSimDescription::FillInTextureBlendInfo(Character::eBodyPart part, bool a, TextureBlendInfo *info) const
{
    u8 index = GetBodyPartIndex(part);
    info->part = part;
    info->rect = bodyParts[index]->GetLayoutMapRect();
    info->layoutMapNumber = bodyParts[index]->GetLayoutMapNumber();
    info->textureID = bodyParts[index]->GetTextureID(a);
    info->reflectionMaskID = bodyParts[index]->GetReflectionMaskID(a);
    info->layered = bodyParts[index]->IsLayered();
}

// Lists the clothing textures that go into one of the four composite maps, and returns
// how many there are.
int CasSimDescription::GetClothingTextureInfo(Sim::eSimPartsMapLocation location, TextureBlendInfo *info,
                                              bool a) const
{
    int count = 0;
    switch (location) {
    case 0:
        FillInTextureBlendInfo((Character::eBodyPart)0x27, a, &info[count++]);
        FillInTextureBlendInfo((Character::eBodyPart)0x20, a, &info[count++]);
        break;
    case 1:
        FillInTextureBlendInfo((Character::eBodyPart)0x1e, a, &info[count++]);
        break;
    case 2:
        FillInTextureBlendInfo((Character::eBodyPart)0x1c, a, &info[count++]);
        FillInTextureBlendInfo((Character::eBodyPart)0x21, a, &info[count++]);
        FillInTextureBlendInfo((Character::eBodyPart)0x25, a, &info[count++]);
        FillInTextureBlendInfo((Character::eBodyPart)0x1b, a, &info[count++]);
        FillInTextureBlendInfo((Character::eBodyPart)0x1d, a, &info[count++]);
        FillInTextureBlendInfo((Character::eBodyPart)0x22, a, &info[count++]);
        FillInTextureBlendInfo((Character::eBodyPart)0x23, a, &info[count++]);
        FillInTextureBlendInfo((Character::eBodyPart)0x24, a, &info[count++]);
        break;
    case 3:
        FillInTextureBlendInfo((Character::eBodyPart)0x1f, a, &info[count++]);
        break;
    }
    return count;
}

#ifdef NON_MATCHING
// 39 of 60 words differ, most of them only shifted. The code is the same up to the end of
// the loop inside clear(). There the game closes the loop with a "branch likely" (bnel)
// where this has a plain bne, and afterwards it keeps the body part index in a1 where this
// uses a2, which also moves the blocks that follow. Both say the game's compiler thought
// the loop's pointer was still needed after the loop, so the source shape of
// eastl::vector::clear() here is still a guess. The loop's padding itself matches
// (tools/asm_filter.py).
bool CasSimDescription::GetValidClothingSetIndexes(
    Character::eBodyPart part, eastl::vector<Sim::ClothingSetIndexInfo, eastl::allocator> &indexes)
{
    indexes.clear();
    u8 index = CasUtils::GetBodyPartDBIndexInline(part);
    if (index == 0x7f)
        return false;
    return bodyParts[index]->GetValidClothingSetIndexes(indexes);
}
#endif

// Fills the list with the tattoos the Sim may have at a location, "none" first. Returns how many.
int CasSimDescription::GetValidTattooIndexes(
    Sim::eTattooLocation location, eastl::vector<Sim::ClothingSetIndexInfo, eastl::allocator> &indexes)
{
    int count = 0;
    bool male = GetFlag(0);
    u8 total = textureInfo->tattooTextures[location].size();
    bool useArchetype = CasUtils::UseArchetypeInline();
    u8 none = gDefaultTattooIndices[location][male == false];
    if (none < total) {
        Sim::ClothingSetIndexInfo info;
        info.clothingSetIndex = none;
        info.itemID = 0;
        info.flags = 1;
        info.iconTextureID = CasUtils::GetNoneIconTextureID();
        indexes.push_back(info);
        count = 1;
    }
    s16 personData = 0;
    if (!useArchetype) {
        int neighborID = UIDB::UIDBGetInt("CAS_neighborID");
        Neighbor *neighbor = GetNeighborhood()->FindNeighborByID(neighborID);
        if (neighbor != 0)
            personData = neighbor->GetNeighborPersonData(0xe);
    }
    for (u8 i = 0; i < total; i++) {
        Sim::BodyPartTextureTSC6 *texture = &textureInfo->tattooTextures[location][i];
        if (i == none)
            continue;
        if (useArchetype && _globals.mEnableClothingCatalog == 0 && (texture->field_0xc & 1) == 0)
            continue;
        if (!useArchetype && (int)((texture->field_0xc & 0xf00) >> 8) * 100 > personData)
            continue;
        Sim::ClothingSetIndexInfo info;
        info.clothingSetIndex = i;
        info.itemID = 0;
        info.flags = 1;
        info.iconTextureID = texture->field_0x8;
        indexes.push_back(info);
        count++;
    }
    return count;
}

#ifdef NON_MATCHING
// 218 words, the game has 224; 186 line up. All the differences are in the last loop: the game
// builds Rand2f's 0x3F800000 inside the loop, ours keeps it in a saved register, which needs one
// more. Tried: Rand2f with 1.0f, with two unions, with one, and through pointer casts.
// `keepNames` keeps the Sim's names, `clothes` also picks random clothes.
void CasSimDescription::Randomize(Character::eSpecies species, bool keepNames, bool clothes)
{
    bool male = false;
    switch ((int)species) {
    case 0:
        male = true;
        break;
    case 1:
        break;
    default:
        male = rand() % 2 ? 0 : 1;
        break;
    }
    if (keepNames) {
        u16 first[32];
        u16 last[32];
        ewcsncpy(first, firstName, 32);
        ewcsncpy(last, lastName, 32);
        ClearSim(male, false, true);
        ewcsncpy(firstName, first, 32);
        ewcsncpy(lastName, last, 32);
    } else {
        ClearSim(male, false, true);
    }
    int colors = 5;
    SkinColor() = rand() % colors;
    hair.SetToRandom(100);
    facialFeature.SetToRandom(50);
    if (clothes) {
        torso.SetToRandom(100);
        sleeves.SwitchToMatchTorsoSettings();
        lowerBody.SetToRandom(100);
        shoes.SetToRandom(100);
        hat.SetToRandom(25);
        glasses.SetToRandom(25);
        necklaceEarring.SetToRandom(25);
        armAccessory.SetToRandom(10);
        belt.SetToRandom(25);
        addonUpperBody.SetToRandom(10);
        addonLowerBody.SetToRandom(10);
    }
    BodyType() = 0;
    if (rand() % 100 < 25)
        BodyType() = 1;
    SetBodyTypeMorphValues();
    for (u32 i = 0; i < 4; i++) {
        Sim::eMorphTargetRegion region = (Sim::eMorphTargetRegion)i;
        f32 range = MorphTargetParam::Instance()->GetMorphValRange(GetSpecies(), region);
        f32 random = Effects::Rand2f();
        f32 start = MorphTargetParam::Instance()->GetMorphValStart(GetSpecies(), region);
        f32 value = range * random + start;
        SetMorphTargetValue(region, value);
    }
    ChoosePersonalityTraits();
    Verify();
}
#endif

void CasSimDescription::SwitchToFirstAvailableStyle(Character::eBodyPart part)
{
    bodyParts[GetBodyPartIndex(part)]->SwitchToFirstAvailableStyle();
}

void CasSimDescription::AdjustToLegalStyle(Character::eBodyPart part)
{
    bodyParts[GetBodyPartIndex(part)]->AdjustToLegalStyle();
}

// Sets lattice regions 1 to 3 from the body type. Region 0 is left alone.
void CasSimDescription::SetBodyTypeMorphValues()
{
    if (GetBodyType() >= Sim::BODY_TYPE_COUNT) {
        AssertWithInfo("Invalid body type");
        return;
    }
    LatticeMorphValue((Sim::eLatticeMorphRegion)1) = LatticeParam::Instance()->GetMorphValForBodyType(
        GetSpecies(), (Sim::eLatticeMorphRegion)1, (Sim::eBodyType)bodyType);
    LatticeMorphValue((Sim::eLatticeMorphRegion)2) = LatticeParam::Instance()->GetMorphValForBodyType(
        GetSpecies(), (Sim::eLatticeMorphRegion)2, (Sim::eBodyType)bodyType);
    LatticeMorphValue((Sim::eLatticeMorphRegion)3) = LatticeParam::Instance()->GetMorphValForBodyType(
        GetSpecies(), (Sim::eLatticeMorphRegion)3, (Sim::eBodyType)bodyType);
}

void CasSimDescription::InitializeToDefaultCostume(bool a)
{
    ClearSim(a, false, true);
    for (u8 part = 0x1a; part <= 0x28; part++)
        bodyParts[(u8)(part - 0x1a)]->SetToDefault(a);
}

void CasSimDescription::RemoveClothesForTattoo()
{
    for (u8 part = 0x1d; part < 0x28; part++)
        bodyParts[(u8)(part - 0x1a)]->SetToNude(GetFlag(0));
}

// A clothing set with flag bit 7 takes its texture variations from dyes, except when the
// requirements cheat is on or the sim is a ready-made archetype.
bool CasSimDescription::UseDyesForTextureVariation(Character::eBodyPart part)
{
    if (PlanManager::cheatIgnoreRequirements)
        return false;
    if (!(bodyParts[GetBodyPartIndex(part)]->flags.bits & 0x80))
        return false;
    return !CasUtils::UseArchetypeInline();
}

// Puts on every clothing set the named costume lists. False when there is no such costume.
bool CasSimDescription::ChangeToCostume(const char *name)
{
    const Sim::CostumesTSC6 *costume = CasUtils::GetCostumeData(name);
    if (costume == 0)
        return false;
    const VECTOR<char *> *names = GetFlag(0) ? &costume->flagSetNames : &costume->flagClearNames;
    for (u8 part = 0x1a; part <= 0x26; part++) {
        u8 index = CasUtils::GetBodyPartIndexInline((Character::eBodyPart)part);
        if (strlen((*names)[index]) != 0) {
            u8 setIndex = CasUtils::GetClothingSetIndexByName(GetFlag(0), (Character::eBodyPart)part,
                                                              (*names)[index]);
            bodyParts[index]->SetClothingSetIndex(setIndex);
            bodyParts[index]->SwitchToFirstAvailableDegradationStage();
        }
    }
    Verify();
    return true;
}

const char *CasSimDescription::GetBodyPartName(Character::eBodyPart part) const
{
    return typeInfo->bodyPartTypes[GetBodyPartIndex(part)].name;
}

u8 CasSimDescription::GetNumBodyParts() const
{
    return Character::BODY_PART_COUNT;
}

u8 CasSimDescription::GetBodyPartIndex(Character::eBodyPart part) const
{
    return CasUtils::GetBodyPartIndexInline(part);
}

u8 CasSimDescription::GetClothingSetUIIndex(Character::eBodyPart part) const
{
    u8 index = CasUtils::GetBodyPartDBIndexInline(part);
    if (index == 0x7f)
        return 0;
    return bodyParts[index]->GetClothingSetUIIndex();
}

// Makes an inventory item for each piece of clothing the sim wears, worn down by `count`
// steps first.
void CasSimDescription::CreateWornClothingItemsInInventory(InventoryItems *items, s16 neighborID, int count)
{
    if (items != 0) {
        bool male = GetFlag(0);
        for (u8 part = 0x1d; part <= 0x26; part++) {
            SimBodyPart *bodyPart = bodyParts[GetBodyPartIndex((Character::eBodyPart)part)];
            if (bodyPart->GetClothingSetIndex() != bodyPart->GetNudeClothingSetIndex(male)) {
                s16 id = ClothingItem::FindClothingItemID(
                    CasUtils::GetBodyPartName((Character::eBodyPart)part), bodyPart->GetClothingSetData()->name);
                if (id > 0) {
                    for (int i = 0; i < count; i++)
                        bodyPart->Degrade();
                    ClothingItem *item = new ClothingItem(id, male);
                    items->AddItem(item);
                    bodyPart->SetClothingItem(item);
                    item->SetNeighborID(neighborID);
                    item->CopyFromSimBodyPart(bodyPart);
                }
            }
        }
    }
}

// Ties each piece of clothing the sim wears to the matching item in the family's
// inventory, so that damage to one shows on the other.
void CasSimDescription::SetAllClothingItemsFromInventory(s16 neighborID)
{
    Neighbor *neighbor = GetNeighborhood()->FindNeighborByID(neighborID);
    if (neighbor != 0) {
        Family *family = neighbor->GetFamily();
        if (family != 0) {
            InventoryItems *items = family->GetInventory();
            if (items != 0) {
                bool male = GetFlag(0);
                for (u8 part = 0x1d; part <= 0x26; part++) {
                    SimBodyPart *bodyPart = bodyParts[GetBodyPartIndex((Character::eBodyPart)part)];
                    if (bodyPart->GetClothingSetIndex() != bodyPart->GetNudeClothingSetIndex(male)) {
                        ClothingItem *item = items->GetClothingItem(neighborID, (Character::eBodyPart)part);
                        if (item != 0 && item->IsMale() == male && part == (u8)item->GetBodyPart()
                            && item->GetClothingSetIndex() == bodyPart->GetClothingSetIndex()) {
                            item->CopyFromSimBodyPart(bodyPart);
                            bodyPart->SetClothingItem(item);
                        }
                    }
                }
            }
        }
    }
}

#define MAX(a, b) ((a) > (b) ? (a) : (b))

// Damages every body part, then the skin. The clothes from part 0x1d on shield the skin:
// when the hit points they have left add up to more than the type's threshold, twice the
// scale comes off the skin's share.
BitFlags<u32> CasSimDescription::ApplyDamage(s16 neighborID, const Weather::DamageEvent &event, s16 scale)
{
    BitFlags<u32> result(0);
    Neighbor *neighbor = GetNeighborhood()->FindNeighborByID(neighborID);
    if (neighbor == 0)
        return result;
    Family *family = neighbor->GetFamily();
    if (family == 0)
        return result;
    if (family->GetInventory() == 0)
        return result;
    u32 clothingHitPoints = 0;
    for (u8 part = 0x1a; part <= 0x26; part++) {
        u8 index = GetBodyPartIndex((Character::eBodyPart)part);
        if (part >= 0x1d && event.skinAmount > 0) {
            u8 states = bodyParts[index]->GetNumPossibleDegradationStates();
            int statesLeft = bodyParts[index]->GetNumValidStyles(bodyParts[index]->ModelCodeIndex()) * states
                             - (bodyParts[index]->StyleIndex() * states + bodyParts[index]->DegradationState())
                             - 1;
            statesLeft = MAX(0, statesLeft);
            int perState = bodyParts[index]->GetHitPointsPerDegradationState();
            clothingHitPoints += perState * statesLeft + bodyParts[index]->GetCurrentHitPoints();
        }
        result.setMask(bodyParts[index]->ApplyDamage(event, scale));
    }
    if (event.skinAmount > 0) {
        s16 shield = 0;
        if (clothingHitPoints > typeInfo->field_0x30)
            shield = scale * 2;
        s16 damage = MAX(0, event.skinAmount - shield);
        while (damage > 0) {
            if (skinHitPoints - damage <= 0) {
                damage -= skinHitPoints;
                s16 perState = typeInfo->skinHitPointsPerState;
                BitFlags<u32> degraded = DegradeSkin();
                if (degraded[1]) {
                    result.setFlag(1, true);
                    if (perState - damage > 0) {
                        skinHitPoints = perState - damage;
                        damage = 0;
                    } else {
                        damage -= perState;
                    }
                } else {
                    damage = 0;
                }
            } else {
                skinHitPoints = MAX(0, skinHitPoints - damage);
                damage = 0;
            }
        }
    }
    return result;
}

// The two branches build the same name; PS2 merges them into one block.
inline u32 CasUtils::GetGameStateTextureID(const char *name, bool a)
{
    if (_globals.useGameStateTextures) {
        EString full;
        full.Format("%s%s", name, "_GAME");
        u32 id = EResourceManager::CalcId(full.c_str(), true);
        return id;
    } else if (a) {
        EString full;
        full.Format("%s%s", name, "_GAME");
        u32 id = EResourceManager::CalcId(full.c_str(), true);
        return id;
    }
    return EResourceManager::CalcId(name, true);
}

u32 CasSimDescription::GetSkinTexturesDatasetID(bool a) const
{
    if (skinColor < 5) {
        char name[0x100];
        Sprintf(name, "%s_sk_%s", GetTypeCode(), GetSkinColorName());
        return CasUtils::GetGameStateTextureID(name, a);
    }
    return 0;
}

// Wii's body: GetTable<T> and GetRow<T> inlined, the rest as calls.
void CasSimDescription::InitQuickdataPointers()
{
    ERQuickdata *data = CasUtils::GetQuickdata();
    const ERQTable *parts;
    GetTableOut(data, "Sim::SimPartsTSC6", &parts);
    GetRowOut(data, parts, GetFlag(0) ? "male" : "female", &textureInfo);
    if (textureInfo) {
        const ERQTable *types;
        GetTableOut(data, "Sim::BodyPartTypeInfoTableTSC6", &types);
        if (types && types->count) {
            typeInfo = (CasSimTypeInfo *)types->rows;
            if (typeInfo) {
                sleeves.CalculateModelOffset();
                InitBodyPartDataOutOfLine();
            }
        }
    }
}

void CasSimDescription::InitBodyPartDataOutOfLine()
{
    InitBodyPartData();
}

// The neighbour id stored ahead of a saved Sim, or 0 when the buffer is being written.
s16 CasSimDescription::StreamReadUniqueIdentifier(ReconBuffer *buffer, int version)
{
    s16 id = 0;
    if (buffer->IsReading())
        buffer->Recon16(&id, 1);
    return id;
}

// Gives the Sim the typical personality of a random star sign.
void CasSimDescription::ChoosePersonalityTraits()
{
    u8 sign = rand() % 12;
    for (u8 i = 0; i < PERSONALITY_COUNT; i++)
        personalityValues[i] = zodiacPersonalityValues[sign][i];
}

BitFlags<u32> CasSimDescription::Repair(Character::eBodyPart part)
{
    SimBodyPart *bodyPart = bodyParts[GetBodyPartIndex(part)];
    BitFlags<u32> result = bodyPart->Repair();
    bodyPart->SetIsDamaged(false);
    ClothingItem *item = bodyPart->clothingItem;
    if (item) {
        item->CopyFromSimBodyPart(bodyPart);
        item->currentHitPoints = bodyPart->GetHitPointsPerDegradationState();
        item->isDamaged = false;
    }
    return result;
}

void CasSimDescription::AssertWithInfoOutOfLine(const char *info) const
{
    AssertWithInfo(info);
}

CasSimDescription::CasSimDescription(bool a)
    : field_0x80(-1), magic(-275), version(7), textureInfo(0), typeInfo(0)
{
    SetFlag(1, false);
    SetFlag(0, a);
    ewcsncpy(firstName, _globals.GetNewUIString("default_player1_first_name", 0), 32);
    firstName[31] = 0;
    ewcsncpy(lastName, _globals.GetNewUIString("default_player1_last_name", 0), 32);
    lastName[31] = 0;
    Init();
    ClearSim(a, false, false);
}

CasSimDescription::CasSimDescription(const CasSimDescription &other)
    : textureInfo(0), typeInfo(0)
{
    Init();
    CopyFrom(other);
}

// Nothing of its own: the body parts go, last first, each through its inline destructor.
CasSimDescription::~CasSimDescription()
{
}

void CasSimDescription::Init()
{
    textureInfo = 0;
    typeInfo = 0;
    bodyParts[0] = &head;
    bodyParts[1] = &facialFeature;
    bodyParts[2] = &hair;
    bodyParts[3] = &glasses;
    bodyParts[4] = &torso;
    bodyParts[5] = &lowerBody;
    bodyParts[6] = &shoes;
    bodyParts[7] = &hat;
    bodyParts[8] = &necklaceEarring;
    bodyParts[9] = &armAccessory;
    bodyParts[10] = &belt;
    bodyParts[11] = &addonUpperBody;
    bodyParts[12] = &addonLowerBody;
    bodyParts[13] = &sleeves;
    bodyParts[14] = &unused;
    InitBodyPartData();
}

// Puts on an item of the Create-a-Sim inventory, if it is clothing for this body part and sex.
// The item worn before loses its owner.
bool CasSimDescription::WearClothingItem(u8 part, s16 neighborID, s16 itemID)
{
    if (neighborID <= 0)
        return false;
    if (part < 3 || part > 12)
        return false;
    if (CasUtils::UseArchetypeInline())
        return false;
    InventoryItems *inventory = CasUtils::GetCASInventory();
    if (!inventory)
        return false;
    InventoryItem *item = inventory->GetItemByInstanceID(itemID);
    if (!item)
        return false;
    ClothingItem *clothing = 0;
    if (item->IsClothing())
        clothing = (ClothingItem *)item;
    if (!clothing)
        return false;
    if (clothing->IsMale() != GetFlag(0))
        return false;
    if (bodyParts[part]->GetBodyPartIndex() != part)
        return false;
    if (bodyParts[part]->GetBodyPartIndex() != part)
        return false;
    ClothingItem *worn = bodyParts[part]->GetClothingItem();
    if (worn == clothing)
        return true;
    if (worn)
        worn->SetNeighborID(0);
    bodyParts[part]->CopyFromClothingItem(clothing);
    bodyParts[part]->SetClothingItem(clothing);
    clothing->SetNeighborID(neighborID);
    return true;
}
