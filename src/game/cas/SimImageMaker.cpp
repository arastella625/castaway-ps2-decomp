#include "game/cas/SimImageMaker.h"

#include "engine/graphics/ERC.h"
#include "engine/resource/ERTexture.h"
#include "game/cas/CasUtils.h"
#include "game/cas/ReleaseMacros.h"
#include "game/cas/SimModelTSC6.h"
#include "game/cas/SimRenderer.h"

extern u32 _framecount; // 0x49FDB8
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

// Two reads with their own shapes: the node info comes from the maker, the matrices through the
// controller's address, as in CasSimRenderer::Draw.
static inline int GetNodeCount(const EAnimController::NodeInfo *info)
{
    return info ? info->GetSize() : 0;
}
static inline EMat4 *GetNodeMatrices(EAnimController &c) { return c.mNodeMatrices; }

void SimImageMaker::RenderCharacter(ERC *erc)
{
    SimRenderer::Render(erc, mModel, mModels, mAnimController, mShader,
                        GetNodeMatrices(mAnimController), GetNodeCount(mAnimController.mNodeInfo));
}

// Puts the skeleton in the picture's pose and hands its matrices to the renderer.
void SimImageMaker::PoseCharacter(ERC *erc)
{
    EMat4 orient;
    int index = SimModelTSC6::ConvertSpeciesToGenderIndex(mSpecies);
    mAnimController.Init(kSkeletonID[index], (eAnimatedObjectType)5, 0);
    mAnimController.SetTrackAnim((eTrackFlags)1, mAnimID, -1, -1.0f, 0);
    mAnimController.SetModelScaler(1.0f / 4096.0f);
    mAnimController.CalcOrientMatrix(EVec3(0.0f, 0.0f, 0.0f), EVec3(0.0f, 0.0f, 0.0f), EVec3(1.0f, 1.0f, 1.0f), orient);
    mAnimController.ClearLastComputeFrame();
    mAnimController.Compute(orient, _framecount);
    mAnimController.ClearLastComputeFrame();
    int count = GetNodeCount(mAnimController.mNodeInfo);
    EMat4 *matrices = GetNodeMatrices(mAnimController);
    erc->ModelMatrixList(matrices, count);
}
