#include "game/interactor/InteractorVisualizer.h"
#include "game/interactor/FloorPainter.h"
#include "common/EGlobal.h"
#include "engine/graphics/ERC.h"
#include "engine/graphics/ERShader.h"
#include "engine/manager/EShaderManager.h"
#include "engine/manager/EModelManager.h"
#include "engine/manager/ETextureManager.h"
#include "game/interactor/InteractorManager.h"
#include "game/interactor/DirectInteractor.h"
#include "game/interactor/BlueprintInteractor.h"
#include "game/interactor/ObjectManipulator.h"
#include "game/interactor/SimInteractor.h"
#include "game/CameraDirector.h"
#include "game/GameData.h"
#include "game/PlumbBob.h"
#include "game/simulator/core2/cXPerson.h"

// Out of line in the game for the model and shader maps' vectors: compact_map::insert calls
// them (0x17BF00, 0x17BF18).
bool eastl::vector<eastl::pair<u32, ERModel *>, eastl::allocator>::empty() const
{
    return mpBegin == mpEnd;
}

bool eastl::vector<eastl::pair<u32, ERShader *>, eastl::allocator>::empty() const
{
    return mpBegin == mpEnd;
}

// Puts the floor cursor's draw entry in the house's list for the painter's player.
void InteractorModule::InteractorVisualizer::PreDraw(FloorPainter &p)
{
    InteractorResourceSet *set = GetInteractorResourceSet(&p);
    if (set) {
        EOrderTableData *data = set->GetOrderTableData(0);
        if (data) {
            data->mPlayer = p.GetPlayerId();
            _globals.mHouse->InsertHouseObject(data);
        }
    }
}

InteractorModule::InteractorVisualizer::~InteractorVisualizer()
{
}

void InteractorModule::InteractorVisualizer::Initialize()
{
    for (int i = 0; i < 2; i++) {
        if (!mOrderData[i])
            mOrderData[i] = new EOrderTableData;
        mOrderData[i]->field_0x18 = 0;
        mOrderData[i]->field_0x1c = 0;
        mOrderData[i]->mOwner = 0;
        mOrderData[i]->mPlayer = 0;
        mOrderData[i]->field_0x30[0] = 0;
        mOrderData[i]->mPos = 0;
        mOrderData[i]->mCallback = InteractorOrderTableCallback;
    }
}

void InteractorModule::InteractorVisualizer::Shutdown()
{
    delete mOrderData[0];
    mOrderData[0] = 0;
    delete mOrderData[1];
    mOrderData[1] = 0;
}

void InteractorModule::InteractorVisualizer::SetupDrawCallback(EHouse *house, int player)
{
    Interactor *interactor = InteractorManager::GetSingletonInline()->GetPlayerInteractorInline(player, -1);
    if (interactor)
        interactor->PreDraw(*this);
}

void InteractorModule::InteractorVisualizer::DrawBPVisuals(ERC *rc, Interactor &i)
{
    DrawBPGrid(rc, i);
    DrawBPWallCaps(rc, i);
}

bool InteractorModule::InteractorVisualizer::SelectShader(Interactor &i, int id)
{
    InteractorResourceSet *set = GetInteractorResourceSet(&i);
    if (!set)
        return false;
    ERShader *shader = set->GetShader(id);
    if (!shader)
        return false;
    shader->Select(s_pERC, 0);
    return true;
}

// White ambient light and nothing else.
void InteractorModule::InteractorVisualizer::SetDefaultLights()
{
    mLights.mNumDirectional = 0;
    mLights.mNumPoints = 0;
    mLights.mAmbient = white;
    s_pERC->Lights(&mLights);
}

void InteractorModule::InteractorVisualizer::Draw(DirectInteractor &d)
{
    PlumbBob *plumbBob = PlumbBob::GetPlumbob();
    cXPerson *person = _globals.GetSelectedPerson();
    if (plumbBob) {
        plumbBob->SetPlayerColor();
        if (person && person->IsInWorldOutOfLine() && person->GetData(0x22) == 0 &&
            !_globals.mCameraDirector->IsInSocialModePlayerControlledCameraMode())
            plumbBob->Draw(s_pERC);
    }
}

// DrawBPVisuals, inlined below.
static inline void DrawBPVisualsInline(InteractorModule::InteractorVisualizer *visualizer, ERC *rc,
                                       InteractorModule::Interactor &i)
{
    visualizer->DrawBPGrid(rc, i);
    visualizer->DrawBPWallCaps(rc, i);
}

// The blueprint grid and the cursor on it, then the object in hand where it would stand.
void InteractorModule::InteractorVisualizer::Draw(ObjectManipulator &m)
{
    if (m.GetDrawState()) {
        if (BlueprintInteractor::m_blueprintMode) {
            DrawBPVisualsInline(this, s_pERC, m);
            if (m.GetIsCursorModelEnabled()) {
                const EVec3 &color = _gd.GetPlayer()->GetInteractorColor();
                EVec3 &pos = m.GetSnappedPos();
                EMat4 mat;
                mat.Translate(EVec3(pos.x, pos.y, s_gridDrawOffset[_globals.mHouse->GetLotNum() - 1]));
                DrawResource(m, 0x8BC514D2, color, &mat);
            }
        }
        PlacementObject *placement = m.GetPlacementObject();
        if (placement->GetDrawOverrideFlag())
            Draw(*placement, m.GetSnappedPos());
    }
}

// The plumb bob, the tiles that fade behind the cursor, and the beam at the cursor.
void InteractorModule::InteractorVisualizer::Draw(SimInteractor &s)
{
    PlumbBob *plumbBob = PlumbBob::GetPlumbob();
    if (plumbBob) {
        cXPerson *person = _globals.GetSelectedPerson();
        plumbBob->SetPlayerColor();
        if (person && person->IsInWorldOutOfLine() && person->GetData(0x22) == 0)
            plumbBob->Draw(s_pERC);
    }
    EVec3 &color = PlumbBob::s_plumbBobParms.mColor;
    for (int i = 0; i < 10; i++) {
        FadeSquare *square = s.GetFadeSquare(i);
        if (square->ShouldDraw())
            square->Draw(s_pERC, color);
    }
    s_pERC->SetAlpha(1.0f);
    EVec3 &pos = *s.GetPos();
    f32 scale = s.GetBeamScale();
    EMat4 mat;
    mat.Translate(EVec3(pos.x, pos.y, 0.0f));
    mat.PreScaleOutOfLine(EVec3(1.0f, 1.0f, scale));
    DrawResource(s, 0x13187659, color, &mat);
}

// The destructor is the members' own: each vector's destroy loop and free, last member first.
InteractorModule::InteractorResourceSet::~InteractorResourceSet()
{
}

// Drops one shader: its reference with the shader manager, its map entry and its ID.
bool InteractorModule::InteractorResourceSet::RemoveShader(u32 id)
{
    u32 *it = eastl::find(mShaderIDs.begin(), mShaderIDs.end(), id);
    if (it == mShaderIDs.end())
        return false;
    _shaderman.DelRefAsync(id, 1);
    mShaders.erase(id);
    mShaderIDs.erase(it);
    return true;
}

InteractorModule::InteractorResourceSet *
InteractorModule::InteractorVisualizer::GetInteractorResourceSet(Interactor *i)
{
    if (!i)
        return 0;
    InteractorResourceMap::iterator it = mSets.find(i);
    if (it == mSets.end())
        return 0;
    return &it->second;
}

bool InteractorModule::InteractorVisualizer::DestroyResourceSet(Interactor &i)
{
    InteractorResourceMap::iterator it = mSets.find(&i);
    if (it == mSets.end())
        return false;
    it->second.ClearSet();
    mSets.erase(it);
    return true;
}

// Releases every model, shader and texture the set holds, then empties it.
void InteractorModule::InteractorResourceSet::ClearSet()
{
    u32 *it;
    for (it = mModelIDs.begin(); it != mModelIDs.end(); ++it)
        _modelman.DelRefAsync(*it, 1);
    mModels.clear();
    mModelIDs.clear();
    for (it = mShaderIDs.begin(); it != mShaderIDs.end(); ++it)
        _shaderman.DelRefAsync(*it, 1);
    mShaders.clear();
    mShaderIDs.clear();
    for (it = mTextureIDs.begin(); it != mTextureIDs.end(); ++it)
        _textureman.DelRefAsync(*it, 1);
    mTextures.clear();
    mTextureIDs.clear();
    mOrderTable.clear();
}

// Takes a reference on a shader and records it; false when it was there already or did not
// load.
bool InteractorModule::InteractorResourceSet::AddShader(u32 id)
{
    if (mShaders.find(id) != mShaders.end())
        return false;
    ERShader *shader = (ERShader *)_shaderman.AddRefAsync(id);
    mShaderIDs.push_back(id);
    if (!shader)
        return false;
    eastl::pair<ShaderMap::iterator, bool> result;
    result = mShaders.insert(eastl::make_pair(id, shader));
    return result.second;
}

// The set's shader for an ID, looked up in the manager and kept when the set doesn't have it.
ERShader *InteractorModule::InteractorResourceSet::GetShader(u32 id)
{
    ShaderMap::iterator it = mShaders.find(id);
    if (it == mShaders.end()) {
        ERShader *shader = (ERShader *)_shaderman.GetRef(id);
        if (shader) {
            eastl::pair<ShaderMap::iterator, bool> result;
            result = mShaders.insert(eastl::make_pair(id, shader));
            return shader;
        }
        return 0;
    }
    return it->second;
}

// AddShader's twin for models.
bool InteractorModule::InteractorResourceSet::AddModel(u32 id)
{
    if (mModels.find(id) != mModels.end())
        return false;
    ERModel *model = (ERModel *)_modelman.AddRefAsync(id);
    mModelIDs.push_back(id);
    if (!model)
        return false;
    eastl::pair<ModelMap::iterator, bool> result;
    result = mModels.insert(eastl::make_pair(id, model));
    return result.second;
}

// GetShader's twin for models.
ERModel *InteractorModule::InteractorResourceSet::GetModel(u32 id)
{
    ModelMap::iterator it = mModels.find(id);
    if (it == mModels.end()) {
        ERModel *model = (ERModel *)_modelman.GetRef(id);
        if (model) {
            eastl::pair<ModelMap::iterator, bool> result;
            result = mModels.insert(eastl::make_pair(id, model));
            return model;
        }
        return 0;
    }
    return it->second;
}
