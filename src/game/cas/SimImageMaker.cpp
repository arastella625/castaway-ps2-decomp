#include "game/cas/SimImageMaker.h"

#include "engine/resource/ERTexture.h"
#include "game/cas/CasUtils.h"
#include "game/cas/ReleaseMacros.h"
#include "game/cas/SimModelTSC6.h"
#include "game/cas/SimRenderer.h"

extern "C" void *memset(void *block, int value, unsigned int size);

// CharacterImageMaker.cpp has the function; ~SimImageMaker contains it.
inline CharacterImageMaker::~CharacterImageMaker()
{
}

SimImageMaker::SimImageMaker(SimModelTSC6 *model)
{
    Init();
    mModel = model;
}

SimImageMaker::~SimImageMaker()
{
    Shutdown();
}

int SimImageMaker::Init()
{
    SetToDefaultValues();
    return 1;
}

void SimImageMaker::Shutdown()
{
    RELEASE_RESOURCE(mBackground);
    memset(mModels, 0, sizeof(mModels));
}

void SimImageMaker::Reset()
{
    Shutdown();
    Init();
    SetToDefaultValues();
}

void SimImageMaker::SetModel(Character::eBodyPart part, const EIStaticModel *model)
{
    mModels[CasUtils::GetBodyPartIndexInline(part)] = model;
}

// Takes from the Sim the models one kind of picture needs.
void SimImageMaker::SetImageModels(Sim::eImageModelSetType type)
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

void SimImageMaker::SetPortraitModels()
{
}

void SimImageMaker::SetSpecies(Character::eSpecies species)
{
    mSpecies = species;
    mAnimID = kDefaultAnimID[SimModelTSC6::ConvertSpeciesToGenderIndex(species)];
}

#ifdef NON_MATCHING
// 1 of 18 words differs: the game loads the node info from the maker (0x40 from this) and the
// matrices from the controller (0x18 from its address); here both go through the controller.
// Tried: both as locals in either order, the matrices read directly (then both go through the
// maker), a reference to the controller, and seven spellings of GetNodeCount.
void SimImageMaker::RenderCharacter(ERC *erc)
{
    SimRenderer::Render(erc, mModel, mModels, mAnimController, mShader,
                        mAnimController.GetNodeMatrices(), mAnimController.GetNodeCount());
}
#endif
