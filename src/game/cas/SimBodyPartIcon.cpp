// SimBodyPart::CreateIcon, which contains the picture maker's constructor and destructor.

#include "game/cas/SimBodyPart.h"

#include "engine/manager/ETextureManager.h"
#include "engine/resource/ERTexture.h"
#include "game/cas/ReleaseMacros.h"
#include "game/cas/SimImageMaker.h"
#include "game/cas/SimModelTSC6.h"

extern "C" void *memset(void *block, int value, unsigned int size);
extern EVec3 kImageScaleDefault; // 0x50AAD0  Wii: CharacterImageMaker::kDefaultCameraUp

// The functions are in CharacterImageMaker.cpp and SimImageMaker.cpp.
inline CharacterImageMaker::~CharacterImageMaker()
{
}

inline void CharacterImageMaker::OverrideBackgroundInline(u32 background)
{
    RELEASE_RESOURCE(mBackground);
    if (background)
        mBackground = (ERTexture *)_textureman.AddRef(background, 0, 0);
}

inline SimImageMaker::SimImageMaker(SimModelTSC6 *model)
{
    Init();
    mModel = model;
}

inline SimImageMaker::~SimImageMaker()
{
    Shutdown();
}

inline void SimImageMaker::SetSpecies(Character::eSpecies species)
{
    mSpecies = species;
    mAnimID = kDefaultAnimID[SimModelTSC6::ConvertSpeciesToGenderIndex(species)];
}

inline void SimImageMaker::SetImageModels(Sim::eImageModelSetType type)
{
    if (mModel) {
        Character::eBodyPart parts[15];
        memset(parts, 0, sizeof(parts));
        u32 count = 0;
        mModel->GetImageModels(type, parts, 15, count);
        for (u32 i = 0; i < count; i++)
            SetModel(parts[i], mModel->GetModelPart(parts[i]));
    }
}

ETexture *SimBodyPart::CreateIcon(SimModelTSC6 *model, EVec3 *cameraPos, EVec3 *cameraTarget, f32 a, u32 background,
                                  u32 c, int width, int height, int depth, bool g)
{
    if (!model)
        return 0;
    EVec3 pos;
    EVec3 target;
    if (cameraPos)
        pos = *cameraPos;
    else
        pos = GetDefaultCameraPos();
    if (cameraTarget)
        target = *cameraTarget;
    else
        target = GetDefaultCameraTarget();
    u32 anim = GetIconPoseAnimID();
    Character::eSpecies species = model->mSimDescription->GetSpecies();
    SimImageMaker maker(model);
    maker.SetSpecies(species);
    maker.SetImageModels((Sim::eImageModelSetType)GetImageModelSetType());
    maker.OverrideCamera(pos, target, kImageScaleDefault, a);
    if (anim)
        maker.OverridePose(anim);
    maker.OverrideImageSizeInline(width, height, depth);
    maker.SetUseShadowMapAsRenderSurface(g);
    if (background)
        maker.OverrideBackgroundInline(background);
    return maker.CreateImage(false);
}
