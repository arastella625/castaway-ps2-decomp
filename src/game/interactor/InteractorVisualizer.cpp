// The game calls CTilePt's copies here (DrawWallpaperRoomPreview).
#define CTILEPT_DECLARE_ONLY
#include "game/interactor/InteractorVisualizer.h"
#include "game/interactor/InteractorVisualizerInline.h"
#include "game/interactor/WallToolInline.h"
#include "game/interactor/FloorPainter.h"
#include "common/EGlobal.h"
#include "common/EVec3Length.h"
#include "common/FastSqrt.h"
#include "engine/graphics/ERC.h"
#include "engine/graphics/ERShader.h"
#include "engine/resource/ERModel.h"
#include "engine/manager/EShaderManager.h"
#include "engine/manager/EModelManager.h"
#include "engine/manager/ETextureManager.h"
#include "game/interactor/InteractorManager.h"
#include "game/interactor/DirectInteractor.h"
#include "game/interactor/BlueprintInteractor.h"
#include "game/interactor/ObjectManipulator.h"
#include "game/interactor/SimInteractor.h"
#include "game/interactor/WallManipulator.h"
#include "game/interactor/WallPainter.h"
#include "game/interactor/CameraManager.h"
#include "game/simulator/core/CTilePt.h"
#include "game/simulator/core/FixedWorld.h"
#include "game/EHouse.h"
#include "game/EIWallPart.h"
#include "game/simulator/core/Lot.h"
#include "base/core/EContainerStream.h"
#include "game/level/ELevelDrawData.h"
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

extern "C" f32 atan2f(f32 y, f32 x); // 0x35DAE0
extern "C" f32 fabsf(f32 x);         // abs.s here

// Wii: Normalize__5EVec2Fv, inlined on PS2.
static inline void Normalize(EVec2 &v)
{
    f32 length = fastsqrtf(v.x * v.x + v.y * v.y);
    if (length != 0.0f)
        v *= 1.0f / length;
}

// Wii: Translate__5EMat4Ffff.
static inline void Translate(EMat4 &mat, f32 x, f32 y, f32 z)
{
    mat.Translate(EVec3(x, y, z));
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

InteractorModule::InteractorResourceSet::InteractorResourceSet()
    : mModelIDs(static_cast<const eastl::allocator &>(eastl::allocator())),
      mShaderIDs(static_cast<const eastl::allocator &>(eastl::allocator())),
      mTextureIDs(static_cast<const eastl::allocator &>(eastl::allocator())),
      mOrderTable(static_cast<const eastl::allocator &>(eastl::allocator()))
{
}

InteractorModule::InteractorVisualizer::InteractorVisualizer()
{
    mOrderData[1] = 0;
    mOrderData[0] = 0;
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

int InteractorModule::InteractorVisualizer::CreateResources(WallPainter &p)
{
    InteractorResourceSet *set = CreateResourceSet(p);
    if (!set)
        return 0;
    set->AddModel(0xD5D17E48);
    set->AddModel(0xC167C449);
    set->AddModel(0x6591A8D0);
    set->AddShader(0x84853612);
    set->AddShader(0x3B494D6C);
    set->AddShader(0xEA1905EB);
    EOrderTableData data;
    data.SetDefaults();
    data.field_0x4 = 0x2000;
    data.mCallback = InteractorOrderTableCallback;
    data.mPlayer = p.GetPlayerId();
    data.mPos = p.GetPos();
    data.field_0x30[0] = 1;
    set->AddOrderTableData(data);
    return 1;
}

int InteractorModule::InteractorVisualizer::CreateResources(ObjectManipulator &m)
{
    InteractorResourceSet *set = CreateResourceSet(m);
    if (set) {
        set->AddModel(0x8BC514D2);
        set->AddShader(0xD6D29D8A);
        set->AddShader(0x0260A272);
        set->AddShader(0x9B7019A9);
        set->AddShader(0x728C8C40);
        set->AddShader(0x3CDD7E46);
        EOrderTableData data;
        data.SetDefaults();
        data.field_0x4 = 0x1000;
        data.mCallback = InteractorOrderTableCallback;
        data.mPlayer = m.GetPlayerId();
        data.mPos = m.GetPos();
        data.field_0x30[0] = 1;
        set->AddOrderTableData(data);
        return 1;
    }
    return 0;
}

// The paint roller where the line starts and at the cursor, and the paper on the walls between.
void InteractorModule::InteractorVisualizer::Draw(WallPainter &p)
{
    InteractorResourceSet *set = GetInteractorResourceSet(&p);
    if (!set)
        return;
    const EVec3 &color = _gd.GetPlayer()->GetInteractorColor();
    int anchorOn = p.GetIsAnchorDrawingOn();
    if (BlueprintInteractor::m_blueprintMode)
        DrawBPVisuals(s_pERC, p);
    EMat4 mat;
    if (anchorOn) {
        mat.Translate(p.GetAnchorDrawPos());
        DrawResource(p, 0xD5D17E48, color, &mat);
    }
    mat.Translate(p.GetSnappedPos());
    if (p.IsRoomPreview()) {
        DrawWallpaperRoomPreview(p);
        EVec3 roomColor(p.IsValidWallSegment() ? green : red);
        DrawResource(p, 0xC167C449, roomColor, &mat);
    } else if (p.IsAnchored()) {
        bool moved = p.GetSnappedPos() != p.GetAnchorPos();
        if (moved) {
            EVec3 line = p.GetSnappedPos() - p.GetAnchorDrawPos();
            mat.PreRotateZ(atan2f(line.y, line.x) + p.GetCursorRotationAdjustment());
        }
        if (p.IsValidWallSegment()) {
            if (moved)
                DrawWallpaperPreviewOnAffectedWalls(p);
            DrawResource(p, 0x6591A8D0, green, &mat);
        } else if (moved) {
            ERShader *shader = set->GetShader(0xEA1905EB);
            if (shader)
                DrawVerticalRect(shader, (const EVec2 &)p.GetAnchorPos(), (const EVec2 &)p.GetSnappedPos(),
                                 p.GetPaperToolHeight(), 0, 0.0f);
            DrawResource(p, 0x6591A8D0, red, &mat);
        }
    } else if (anchorOn) {
        DrawResource(p, 0xC167C449, color, &mat);
    }
}

// The paper on every wall of the room the line starts in.
void InteractorModule::InteractorVisualizer::DrawWallpaperRoomPreview(WallPainter &p)
{
    InteractorResourceSet *set = GetInteractorResourceSet(&p);
    if (!set)
        return;
    ERoom *walls = _globals.mHouse ? _globals.mHouse->mWalls : 0;
    CTilePt tile;
    if (walls) {
        EVec3 swapped;
        EVec3 anchor;
        ERShader *shader = set->GetShader(p.GetShaderID());
        if (!shader)
            return;
        shader->Select(s_pERC, 0);
        s_pERC->EnableGeometryModes(8);
        mLights.mNumDirectional = 0;
        mLights.mNumPoints = 0;
        mLights.mAmbient = white;
        s_pERC->Lights(&mLights);
        anchor = p.GetAnchorPos();
        swapped.x = anchor.y;
        swapped.y = anchor.x;
        swapped.z = anchor.z;
        tile = CTilePt(swapped);
        u16 room = GetRoomIdFromPoint(tile);
        EVec2 from;
        from.x = p.GetPos()->x;
        from.y = p.GetPos()->y;
        walls->DrawWallpaperPreview(s_pERC, room, from);
    }
}

// The paper on the walls along the line, on the side the camera sees; false when there are
// none. The rectangle above them shows which.
int InteractorModule::InteractorVisualizer::DrawWallpaperPreviewOnAffectedWalls(WallPainter &p)
{
    InteractorResourceSet *set = GetInteractorResourceSet(&p);
    if (!set)
        return false;
    ERShader *shader;
    if (p.IsSellMode())
        shader = set->GetShader(0x84853612);
    else
        shader = set->GetShader(p.GetShaderID());
    if (!shader)
        return false;
    shader->Select(s_pERC, 0);
    EVec3 from(p.GetAnchorPos());
    EVec3 to(p.GetSnappedPos());
    EVec3 side;
    GetVisibleSideOfWall(CameraManager::GetSingleton()->GetCamera(), from, to, &side);
    from += side;
    to += side;
    int drawn = DrawWallpaperRectPreview(shader, (const EVec2 &)from, (const EVec2 &)to, p.GetWallHeight());
    if (drawn)
        shader = set->GetShader(0x3B494D6C);
    else
        shader = set->GetShader(0xEA1905EB);
    DrawVerticalRect(shader, (const EVec2 &)p.GetAnchorPos(), (const EVec2 &)p.GetSnappedPos(),
                     p.GetPaperToolHeight(), 0, 0.0f);
    return drawn;
}

// The wall tool where the line starts and at the cursor, and the wall or room between.
void InteractorModule::InteractorVisualizer::Draw(WallManipulator &m)
{
    if (!m.GetIsDrawingEnabled())
        return;
    if (BlueprintInteractor::m_blueprintMode)
        DrawBPVisuals(s_pERC, m);
    EMat4 mat;
    mat.Translate(*m.GetAnchorDrawPos());
    const EVec3 &color = _gd.GetPlayer()->GetInteractorColor();
    f32 angle = 0.0f;
    if (m.IsAnchored() || m.IsRoomPreview()) {
        EVec3 &start = *m.GetAnchorDrawPos();
        EVec3 line = m.GetSnappedPos() - start;
        angle = atan2f(line.y, line.x);
        if (angle != 0.0f)
            mat.PreRotateZ(angle);
    }
    DrawResource(m, 0x05072619, color, &mat);
    mat.Translate(m.GetSnappedPos());
    if (m.IsAnchored() || m.IsRoomPreview()) {
        if (angle != 0.0f)
            mat.PreRotateZ(angle);
        if (m.IsValidWallSegment()) {
            DrawResource(m, 0x153D4C3A, green, &mat);
            if (m.IsSellMode() && !m.IsRoomPreview())
                DrawPreviewOnAffectedWalls(m, m.GetAnchorPos(), m.GetSnappedPos());
        } else {
            DrawResource(m, 0x153D4C3A, red, &mat);
        }
        EVec3 &anchor = m.GetAnchorPos();
        if (m.GetSnappedPos() != anchor) {
            if (m.IsRoomPreview())
                DrawRoomPreview(m);
            else
                DrawWallRectPreview(m);
        }
    } else {
        DrawResource(m, 0xC29189E2, _gd.GetPlayer()->GetInteractorColor(), &mat);
    }
}

// The wall from the anchor to the cursor, with a cap on it in blueprint mode.
void InteractorModule::InteractorVisualizer::DrawWallRectPreview(WallManipulator &m)
{
    f32 repeat = 1.0f; // a variable: as a constant GCC keeps it in a saved register
    InteractorResourceSet *set = GetInteractorResourceSet(&m);
    if (!set)
        return;
    ERShader *shader;
    if (m.IsValidWallSegment()) {
        if (m.IsFenceMode())
            shader = set->GetShader(0x9B0C648D);
        else
            shader = set->GetShader(0x899BA3EB);
    } else {
        shader = set->GetShader(0x7604C163);
    }
    if (!shader)
        return;
    DrawVerticalRect(shader, (const EVec2 &)m.GetAnchorPos(), (const EVec2 &)m.GetSnappedPos(), m.GetWallHeight(),
                     m.GetTexGenMode(), repeat);
    if (BlueprintInteractor::m_blueprintMode) {
        EVec2 along(ToEVec2(m.GetSnappedPos() - m.GetAnchorPos()));
        Normalize(along);
        along *= 0.05f;
        EVec2 side(-along.y, along.x);
        DrawWallCapQuad(shader, (EVec2 &)m.GetAnchorPos(), (EVec2 &)m.GetSnappedPos(), side, m.GetWallHeight());
    }
}

// An upright strip, a tile a square. Mode 1 runs the texture up the wall, 2 along it, and anything
// else gives every corner its middle.
void InteractorModule::InteractorVisualizer::DrawVerticalRect(ERShader *shader, const EVec2 &from, const EVec2 &to, f32 height,
                          int texGenMode, f32 alpha)
{
    if (!shader)
        return;
    shader->Select(s_pERC, 0);
    s_pERC->ZTest(true, 2, 1, 0);
    ELights lights;
    lights.mNumPoints = 0;
    lights.mNumDirectional = 0;
    lights.mAmbient = EVec3(1.0f);
    s_pERC->Lights(&lights);
    s_pERC->EnableGeometryModes(8);
    s_pERC->ModelMatrixId();
    int stepsX = (int)(fabsf(to.x - from.x) + 0.5f);
    int steps = (int)(fabsf(to.y - from.y) + 0.5f);
    if (steps < stepsX)
        steps = stepsX;
    if (!steps)
        return;
    int count = steps + 1;
    int positionSize = count * 0x20;
    int uvSize = count * 0x10;
    int normalSize = count * 8;
    u8 *block = (u8 *)s_pERC->Alloc(positionSize + uvSize + normalSize, 0x10);
    if (!block)
        return;
    f32 (*positions)[4] = (f32(*)[4])block;
    f32 (*uvs)[2] = (f32(*)[2])(block + positionSize);
    u8 (*normals)[4] = (u8(*)[4])((u8 *)uvs + uvSize);
    f32 (*position)[4] = positions;
    f32 (*uv)[2] = uvs;
    u8 (*normal)[4] = normals;
    f32 x = from.x;
    f32 y = from.y;
    EVec2 step((to - from) * (1.0f / (f32)steps));
    EVec2 across;
    EVec2 next;
    f32 u, v;
    if (texGenMode == 2) {
        u = 0.0f;
        v = (f32)(-steps / 2);
        across.Set(1.0f, 0.0f);
        next.Set(0.0f, alpha);
    } else if (texGenMode == 1) {
        v = 0.0f;
        u = (f32)(-steps / 2);
        across.Set(0.0f, 1.0f);
        next.Set(alpha, 0.0f);
    } else {
        across = EVec2(0.0f);
        next = EVec2(0.0f);
        u = v = 0.5f;
    }
    int n = count;
    while (n--) {
        (*position)[0] = x;
        (*position)[1] = y;
        (*position)[2] = 0.0f;
        (*position)[3] = 0.0f;
        position++;
        (*uv)[0] = u;
        (*uv)[1] = v;
        uv++;
        (*normal)[0] = 0;
        (*normal)[1] = 0x7f;
        (*normal)[2] = 0;
        (*normal)[3] = 0x7f;
        normal++;
        (*position)[0] = x;
        (*position)[1] = y;
        (*position)[2] = height;
        (*position)[3] = 0.0f;
        position++;
        (*uv)[0] = u + across.x;
        (*uv)[1] = v + across.y;
        uv++;
        (*normal)[0] = 0;
        (*normal)[1] = 0x7f;
        (*normal)[2] = 0;
        (*normal)[3] = 0x7f;
        normal++;
        x += step.x;
        y += step.y;
        u += next.x;
        v += next.y;
    }
    s_pERC->TriStrip(count * 2, positions[0], uvs[0], 0, (const s8 *)normals, 0, 0, false);
}

// One of the interactor's models, lit from the camera's right.
void InteractorModule::InteractorVisualizer::DrawResource(Interactor &i, int id, const EVec3 &color, EMat4 *mat)
{
    InteractorResourceSet *set = GetInteractorResourceSet(&i);
    if (!set)
        return;
    ERModel *model = set->GetModel(id);
    if (!model)
        return;
    mLights.mNumPoints = 0;
    mLights.mNumDirectional = 1;
    ESimsCam *camera = _globals.GetCam();
    EVec3 &direction = mLights.mDirectional[0].mDirection;
    direction = camera->mTarget - camera->mEye;
    f32 y = mLights.mDirectional[0].mDirection.y;
    mLights.mDirectional[0].mDirection.y = mLights.mDirectional[0].mDirection.x;
    mLights.mDirectional[0].mDirection.x = -y;
    Normalize(direction);
    mLights.mDirectional[0].mColor = color;
    mLights.mAmbient = color * PlumbBob::s_plumbBobParms.mAmbient;
    mat->PreScale(model->mScale);
    s_pERC->Lights(&mLights);
    s_pERC->ModelMatrices(mat, 1);
    model->Draw(s_pERC);
}

// The floor tool at the anchor and at the cursor, and the floor or room between.
void InteractorModule::InteractorVisualizer::Draw(FloorPainter &p)
{
    if (!p.GetDrawState())
        return;
    if (BlueprintInteractor::m_blueprintMode)
        DrawBPVisuals(s_pERC, p);
    EVec3 &snapped = p.mSnapPos;
    EVec3 &anchor = p.mAnchor;
    EMat4 mat;
    Translate(mat, snapped.x, snapped.y, 0.0f);
    if (!p.IsInAnchorState()) {
        const EVec3 &color = _gd.GetPlayer()->GetInteractorColor();
        if (p.mHitPointValid) {
            DrawResource(p, 0xF01FADBC, color, &mat);
            DrawResource(p, 0x01950A92, color, &mat);
        }
        if (p.IsInFillState()) {
            mLights.mNumDirectional = 0;
            mLights.mNumPoints = 0;
            mLights.mAmbient = p.IsInInvalidState() ? red : white;
            s_pERC->Lights(&mLights);
            FloorPainter::SelectedFloor floor = p.GetSelectedFloorData();
            int id;
            if (p.IsInPlaceMode())
                id = floor.mShader->mShaderId;
            else
                id = 0x636C94C0;
            if (SelectShader(p, id)) {
                s_pERC->EnableGeometryModes(8);
                DrawFloorRoomPreview(s_pERC, p.mSnapPos);
            }
        }
    } else if (p.IsInAnchorState()) {
        EVec3 offset(0.125f, 0.125f, 0.1f);
        f32 angle = 0.0f;
        EMat4 anchorMat;
        anchorMat.Id();
        EMat4 snappedMat;
        snappedMat.Id();
        EVec3 snappedTile;
        EVec3 anchorTile;
        SnapPositionToTile(snapped, snappedTile, kSnapCenter);
        SnapPositionToTile(anchor, anchorTile, kSnapCenter);
        EVec3 line = snappedTile - anchorTile;
        Normalize(line);
        if (0.0f != line.x || 0.0f != line.y) {
            if (line.x >= 0.0f && line.y > 0.0f) {
                Translate(anchorMat, anchor.x - offset.x, anchor.y - offset.y, offset.z);
                Translate(snappedMat, snapped.x + offset.x, snapped.y + offset.y, offset.z);
            } else if (line.x < 0.0f && line.y >= 0.0f) {
                Translate(anchorMat, anchor.x + offset.x, anchor.y - offset.y, offset.z);
                Translate(snappedMat, snapped.x - offset.x, snapped.y + offset.y, offset.z);
                angle = 1.5707964f;
            } else if (line.x <= 0.0f && line.y < 0.0f) {
                Translate(anchorMat, anchor.x + offset.x, anchor.y + offset.y, offset.z);
                Translate(snappedMat, snapped.x - offset.x, snapped.y - offset.y, offset.z);
                angle = 3.1415927f;
            } else if (line.x > 0.0f && line.y <= 0.0f) {
                Translate(anchorMat, anchor.x - offset.x, anchor.y + offset.y, offset.z);
                Translate(snappedMat, snapped.x + offset.x, snapped.y - offset.y, offset.z);
                angle = 4.712389f;
            }
        } else {
            Translate(anchorMat, anchor.x - offset.x, anchor.y - offset.y, offset.z);
            Translate(snappedMat, snapped.x + offset.x, snapped.y + offset.y, offset.z);
        }
        if (angle != 0.0f) {
            anchorMat.PreRotateZ(angle);
            snappedMat.PreRotateZ(angle);
        }
        DrawResource(p, 0xF01FADBC, _gd.GetPlayer()->GetInteractorColor(), &anchorMat);
        DrawResource(p, 0x01950A92, green, &snappedMat);
        mLights.mNumDirectional = 0;
        mLights.mNumPoints = 0;
        mLights.mAmbient = p.IsInInvalidState() ? red : white;
        s_pERC->Lights(&mLights);
        if (p.IsInBuildState()) {
            FloorPainter::SelectedFloor floor = p.GetSelectedFloorData();
            if (!SelectShader(p, floor.mShader->mShaderId))
                return;
        } else if (p.IsInRemoveState()) {
            if (!SelectShader(p, 0x636C94C0))
                return;
        }
        DrawFloorRectPreview(s_pERC, p.mAnchor, p.mSnapPos);
    }
}

// The four walls of the room being drawn, or the ones that would go in remove mode.
void InteractorModule::InteractorVisualizer::DrawRoomPreview(WallManipulator &m)
{
    EVec3 anchor;
    EVec3 snapped;
    InteractorResourceSet *set = GetInteractorResourceSet(&m);
    if (!set)
        return;
    EVec3 corners[4];
    m.FillRoomEndpointsArray(corners);
    bool sell = false;
    ERShader *shader;
    if (m.IsValidWallSegment()) {
        if (m.IsSellMode()) {
            sell = true;
            shader = set->GetShader(0x899BA3EB);
        } else {
            shader = set->GetShader(0x899BA3EB);
        }
    } else {
        shader = set->GetShader(0x7604C163);
    }
    if (!shader)
        return;
    if (sell) {
        for (int i = 0; i < 4; i++)
            DrawPreviewOnAffectedWalls(m, corners[i], corners[(i + 1) % 4]);
    }
    f32 height = m.GetWallHeight();
    int mode = m.GetTexGenMode();
    snapped = m.GetSnappedPos();
    anchor = m.GetAnchorPos();
    for (int i = 0; i < 4; i++)
        DrawVerticalRect(shader, ToEVec2(corners[i]), ToEVec2(corners[(i + 1) % 4]), height, mode, 1.0f);
}

// The floor between two points: a strip for each row, all from one set of texture coordinates and
// normals. Only the rows' y changes, so the first loop fills the rest once. The first point is on
// the world's grid and loses the house's offset here; the second is not (Wii too).
void InteractorModule::InteractorVisualizer::DrawFloorRectPreview(ERC *rc, const EVec3 &from, const EVec3 &to)
{
    const EVec2 &offset = _globals.mHouse->mPos;
    int ax = (int)(from.x - offset.x);
    int ay = (int)(from.y - offset.y);
    int bx = (int)to.x;
    int by = (int)to.y;
    f32 x0 = (bx < ax ? bx : ax) - 0.5f;
    f32 x1 = (bx > ax ? bx : ax) + 0.5f;
    f32 y0 = (by < ay ? by : ay) - 0.5f;
    f32 y1 = (by > ay ? by : ay) + 0.5f;

    x0 += _globals.mHouse->mPos.x;
    x1 += _globals.mHouse->mPos.x;
    y1 += _globals.mHouse->mPos.y;
    y0 += _globals.mHouse->mPos.y;
    rc->ModelMatrixId();
    rc->SetMipMap(0.2f, 0);
    rc->EnableGeometryModes(8);
    f32 positions[126 * 4];
    f32 uvs[126 * 2];
    u32 normals[126];
    int columns = (int)(x1 - x0 + 0.5f);
    int rows = (int)(y1 - y0 + 0.5f);

    f32 *position = positions;
    f32 *uv = uvs;
    u32 *normal = normals;
    f32 u = -(f32)(columns / 2);
    int points = columns + 1;
    int count = points * 2;
    int i = points;
    f32 x = x0;
    while (i--) {
        position[0] = x;
        position[2] = 0.05f;
        position[3] = 0.0f;
        position += 4;
        uv[0] = u;
        uv[1] = 0.0f;
        uv += 2;
        *normal++ = 0x807f0000;
        position[0] = x;
        position[2] = 0.05f;
        position[3] = 0.0f;
        position += 4;
        uv[0] = u;
        uv[1] = 1.0f;
        uv += 2;
        *normal++ = 0x807f0000;
        x += 1.0f;
        u += 1.0f;
    }
    f32 y = y0;
    while (rows--) {
        f32 *p = positions;
        i = points;
        while (i--) {
            p[1] = y;
            p += 4;
            p[1] = y + 1.0f;
            p += 4;
        }
        rc->TriStrip(count, positions, uvs, 0, (s8 *)normals, 0, 0, 0);
        y += 1.0f;
    }
}

#ifdef NON_MATCHING // 12 of 371 words
// A square over every tile of the room the point is in.
// Only the stack slots of six saved addresses differ: the game gives verts[3]'s before
// verts[1]'s and the next tile's after both. About 30 spellings of the loop, the copies and the
// two setters left them or changed more.
void InteractorModule::InteractorVisualizer::DrawFloorRoomPreview(ERC *rc, const EVec3 &pos)
{
    CTilePt tile((int)pos.y, (int)pos.x, 1);
    u16 id = GetFixedWorld()->GetRoom(tile);
    RoomManager *manager = gRoomManager;
    if (id == 0xfffb) {
        Room *roomA;
        Room *roomB;
        int sideA;
        int sideB;
        manager->ResolveDiagonal(tile, &roomA, &roomB, &sideA, &sideB);
        id = roomA->GetRoomID();
    }
    Room *room = manager ? manager->GetRoom(id) : 0;
    if (room && id) {
        const eastl::vector<CTilePt, eastl::allocator> &tiles = room->mTiles;
        const CTilePt *it = tiles.begin();
        if (tiles.begin() != tiles.end()) {
            rc->SetMipMap(0.2f, 0);
            rc->ModelMatrixId();
            const EVec2 &offset = _globals.mHouse->mPos;
            for (; it != tiles.end(); ++it) {
                f32 y = it->GetYOutOfLine();
                f32 x = it->GetXOutOfLine();
                f32 y0 = y - 0.5f;
                f32 y1 = y + 0.5f;
                f32 x0 = x - 0.5f;
                f32 x1 = x + 0.5f;
                y0 += offset.x;
                y1 += offset.x;
                x1 += offset.y;
                x0 += offset.y;
                EGEVert verts[4];
                verts[0].mColor[0] = 0x80;
                verts[0].mColor[1] = 0x80;
                verts[0].mColor[2] = 0x80;
                verts[0].mColor[3] = 0x80;
                verts[0].mNormal[0] = 0;
                verts[0].mNormal[1] = 0;
                verts[0].mNormal[2] = 0x7f;
                verts[0].mNormal[3] = 0x80;
                SetUV(verts[0].mUVs, EVec2(1.0f, 0.0f));
                SetVec4(verts[0].mPosition, y1, x0, 0.05f, 1.0f);
                verts[1] = verts[0];
                SetUV(verts[1].mUVs, EVec2(0.0f, 0.0f));
                SetVec4(verts[1].mPosition, y0, x0, 0.05f, 1.0f);
                verts[2] = verts[0];
                SetUV(verts[2].mUVs, EVec2(1.0f, 1.0f));
                SetVec4(verts[2].mPosition, y1, x1, 0.05f, 1.0f);
                verts[3] = verts[0];
                SetUV(verts[3].mUVs, EVec2(0.0f, 1.0f));
                SetVec4(verts[3].mPosition, y0, x1, 0.05f, 1.0f);
                rc->TriStrip(verts, 4);
            }
        }
    }
}
#endif

// Wii: ERoomWall, a straight run of wall parts. Only its list is known here.
struct RoomWallParts {
    u8 pad_0x0[0x14];
    TNodeList<EIWallPart *> mParts; // 0x14  Wii +0x18
};

// The top of every wall as the blueprint shows it: a strip along it, and one to each side
// where there is a door.
void InteractorModule::InteractorVisualizer::DrawBPWallCaps(ERC *rc, Interactor &i)
{
    int directions[4];
    directions[0] = 0;
    directions[1] = 1;
    directions[2] = 5;
    directions[3] = 6;
    ERoom *walls = _globals.mHouse ? _globals.mHouse->mWalls : 0;
    cFixedWorld *world = GetFixedWorld();
    InteractorResourceSet *set = GetInteractorResourceSet(&i);
    ERShader *wallShader = set->GetShader(0x0260A272);
    ERShader *doorShader = set->GetShader(0x9B7019A9);
    ERShader *windowShader = set->GetShader(0x728C8C40);
    ERShader *doorSideShader = set->GetShader(0x3CDD7E46);
    for (int d = 0; d < 4; d++) {
        NLIteratorPtrType *wallNode = walls->GetWallListByDirection(directions[d])->Head();
        while (wallNode) {
            RoomWallParts *wall = (RoomWallParts *)TNodeList<ERoomWall *>::GetValue(wallNode);
            NLIteratorPtrType *node = wall->mParts.Head();
            while (node) {
                EIWallPart *part = TNodeList<EIWallPart *>::GetValue(node);
                CTilePt tileA;
                CTilePt tileB;
                part->GetPoints(tileA, tileB, false);
                TileWalls tileWalls = world->GetWall(tileA);
                if (tileWalls.HasWall()) {
                    int segment = TileWalls::GetWallBetween(CTilePt::GetTileDirection(tileA, tileB));
                    if (tileWalls.HasWall(segment)) {
                        int style = tileWalls.GetStyle(segment);
                        bool door = false;
                        ERShader *shader;
                        if (IsDoorlikeStyle(style)) {
                            shader = doorShader;
                            door = true;
                        } else if (IsWindowStyle(style)) {
                            shader = windowShader;
                        } else {
                            shader = wallShader;
                        }
                        EVec2 start;
                        EVec2 end;
                        EVec2 normal;
                        part->GetPoints(start, end);
                        part->GetNormal(normal);
                        EVec2 from;
                        EVec2 to;
                        if (part->IsDiagonal()) {
                            from = start + (start - end) * 0.035f + normal * 0.015f;
                            to = end + (end - start) * 0.035f + normal * 0.015f;
                            normal *= 0.035f;
                        } else {
                            from = start;
                            to = end;
                            normal *= 0.05f;
                        }
                        DrawWallCapQuad(shader, from, to, normal, 3.025f);
                        if (door) {
                            part->GetNormal(normal);
                            normal *= 0.5f;
                            from = start + normal;
                            to = end + normal;
                            DrawWallCapQuad(doorSideShader, from, to, normal, 0.1f);
                            normal *= -1.0f;
                            from = start + normal;
                            to = end + normal;
                            DrawWallCapQuad(doorSideShader, from, to, normal, 0.1f);
                        }
                    }
                }
                node = node->mNext;
            }
            wallNode = wallNode->mNext;
        }
    }
}

// A flat strip `offset` to each side of the line, facing up.
void InteractorModule::InteractorVisualizer::DrawWallCapQuad(ERShader *shader, EVec2 &from, EVec2 &to,
                                                             EVec2 &offset, f32 height)
{
    if (!shader)
        return;
    shader->Select(s_pERC, 0);
    s_pERC->ZTest(true, 2, 1, 0);
    ELights lights;
    lights.mNumPoints = 0;
    lights.mNumDirectional = 0;
    lights.mAmbient = EVec3(1.0f);
    s_pERC->Lights(&lights);
    s_pERC->EnableGeometryModes(8);
    s_pERC->ModelMatrixId();
    u8 *block = (u8 *)s_pERC->Alloc(0x70, 0x10);
    if (!block)
        return;
    f32 (*positions)[4] = (f32(*)[4])block;
    u8 (*normals)[4] = (u8(*)[4])(block + 0x60);
    f32 (*position)[4] = positions;
    f32 *uvs = (f32 *)(block + 0x40);
    u8 (*normal)[4] = normals;
    int n = 3;
    f32 *corner1 = positions[1];
    f32 *corner2 = positions[2];
    f32 *corner3 = positions[3];
    do {
        (*normal)[0] = 0;
        (*normal)[1] = 0x7f;
        (*normal)[2] = 0;
        (*normal)[3] = 0x7f;
        normal++;
        (*position)[2] = height;
        (*position)[3] = 0.0f;
        position++;
    } while (n--);
    positions[0][0] = from.x + offset.x;
    positions[0][1] = from.y + offset.y;
    uvs[0] = 0.0f;
    uvs[1] = 1.0f;
    positions[1][0] = to.x + offset.x;
    corner1[1] = to.y + offset.y;
    uvs[2] = 1.0f;
    uvs[3] = 1.0f;
    positions[2][0] = from.x - offset.x;
    corner2[1] = from.y - offset.y;
    uvs[4] = 0.0f;
    uvs[5] = 0.0f;
    positions[3][0] = to.x - offset.x;
    corner3[1] = to.y - offset.y;
    uvs[6] = 1.0f;
    uvs[7] = 0.0f;
    s_pERC->TriStrip(4, positions[0], uvs, 0, (const s8 *)normals, 0, 0, false);
}

// The blueprint's lot-wide grid, a strip of squares per row, then the grid around the cursor.
void InteractorModule::InteractorVisualizer::DrawBPGrid(ERC *rc, Interactor &i)
{
    rc->ModelMatrixId();
    mLights.mNumDirectional = 0;
    mLights.mNumPoints = 0;
    mLights.mAmbient = EVec3(1.0f);
    s_pERC->EnableGeometryModes(8);
    s_pERC->Lights(&mLights);
    if (!SelectShader(i, 0xD6D29D8A))
        return;
    cFixedWorld *world = GetFixedWorld();
    int first = 1;
    int lastY = world->GetYSize() - 1;
    int lastX = world->GetXSize() - 1;
    f32 left = lastY < first ? lastY : first;
    f32 right = first < lastY ? lastY : first;
    f32 top = lastX < first ? lastX : first;
    f32 bottom = first < lastX ? lastX : first;
    f32 height = s_gridDrawOffset[_globals.mHouse->mLot - 1];
    rc->SetMipMap(0.2f, 0);
    f32 positions[126][4];
    f32 uvs[126][2];
    int normals[126];
    int columns = (int)(right - left + 0.5f);
    int rows = (int)(bottom - top + 0.5f);
    f32 u = -(f32)(columns / 2);
    f32 (*position)[4] = positions;
    f32 (*uv)[2] = uvs;
    int *normal = normals;
    int count = columns + 1;
    int vertices = count * 2;
    int n = count;
    while (n--) {
        (*position)[0] = left;
        (*position)[2] = height;
        (*position)[3] = 0.0f;
        position++;
        (*uv)[0] = u;
        (*uv)[1] = 0.0f;
        uv++;
        *normal++ = 0x807f0000;
        (*position)[0] = left;
        (*position)[2] = height;
        (*position)[3] = 0.0f;
        position++;
        (*uv)[0] = u;
        (*uv)[1] = 1.0f;
        uv++;
        *normal++ = 0x807f0000;
        left += 1.0f;
        u += 1.0f;
    }
    f32 x = top;
    while (rows--) {
        f32 (*corner)[4] = positions;
        n = count;
        while (n--) {
            (*corner)[1] = x;
            corner++;
            (*corner)[1] = x + 1.0f;
            corner++;
        }
        rc->TriStrip(vertices, positions[0], uvs[0], 0, (const s8 *)normals, 0, 0, false);
        x += 1.0f;
    }
    if (Interactor::s_pBPG)
        Interactor::s_pBPG->Draw(rc);
}

#ifdef NON_MATCHING // 4 of 566 words
// The paper in hand on each wall along the line; how many walls it drew.
// $t3 and $t4 are swapped: they hold the addresses of verts[1].field_0x40 and verts[2].mNormal
// while the vertices are copied. DrawFloorRoomPreview and DrawPreviewOnAffectedWalls differ in the
// same way, so the three share one unknown, probably in EGEVert or its setters. About twenty
// shapes tried: EGEVert's operator= written out five ways, setters that return the vector, the
// normal first, *verts, and the loop and the count in other forms.
int InteractorModule::InteractorVisualizer::DrawWallpaperRectPreview(ERShader *shader, const EVec2 &from,
                                                                     const EVec2 &to, f32 height)
{
    CTilePt startTile;
    CTilePt endTile;
    ConvertVertsToTiles(ToEVec3(from), ToEVec3(to), startTile, endTile);
    int direction = CTilePt::GetTileDirection(startTile, endTile);
    if (direction == 8)
        return 0;
    int segment = TileWalls::DirToWallSeg(direction);
    cFixedWorld *world = GetFixedWorld();
    TileWalls walls;
    EVec3 pos(ToEVec3(from));
    EVec3 next(pos);
    GetAdjacentTileCoordinates(direction, 1, next);
    CTilePt tile(startTile);
    CTilePt nextTile(tile + CTilePt::sDirections[direction]);
    SetDefaultLights();
    int drawn = 0;
    while (!world->OutOfBounds(tile) && tile != endTile) {
        walls = world->GetWall(tile);
        if (walls.HasWallNotFence(segment)) {
            EGEVert *verts = (EGEVert *)s_pERC->Alloc(4 * sizeof(EGEVert), 0x10);
            verts[0].mColor[0] = 0x80;
            verts[0].mColor[1] = 0x80;
            verts[0].mColor[2] = 0x80;
            verts[0].mColor[3] = 0x80;
            verts[0].mNormal[0] = 0;
            verts[0].mNormal[1] = 0x7f;
            verts[0].mNormal[2] = 0;
            verts[0].mNormal[3] = 0x80;
            SetUV(verts[0].mUVs, EVec2(1.0f, 1.0f));
            SetVec4(verts[0].mPosition, pos.x, pos.y, height, 1.0f);
            verts[1] = verts[0];
            SetUV(verts[1].mUVs, EVec2(1.0f, 0.0f));
            SetVec4(verts[1].mPosition, next.x, next.y, height, 1.0f);
            verts[2] = verts[0];
            SetUV(verts[2].mUVs, EVec2(0.0f, 1.0f));
            SetVec4(verts[2].mPosition, pos.x, pos.y, 0.05f, 1.0f);
            verts[3] = verts[0];
            SetUV(verts[3].mUVs, EVec2(0.0f, 0.0f));
            SetVec4(verts[3].mPosition, next.x, next.y, 0.05f, 1.0f);
            s_pERC->ZTest(true, 2, 0, 0);
            s_pERC->ModelMatrixId();
            s_pERC->TriStrip(verts, 4);
            drawn++;
        }
        tile = nextTile;
        nextTile += CTilePt::sDirections[direction];
        nextTile.mLevel = 1;
        pos = next;
        GetAdjacentTileCoordinates(direction, 1, next);
    }
    return drawn;
}
#endif

// Wii: make_pair, which takes both by value there; eastl.h's takes references.
template <class T1, class T2>
static inline eastl::pair<T1, T2> MakePairByValue(T1 a, T2 b)
{
    return eastl::pair<T1, T2>(a, b);
}

// A new, empty set for an interactor; none when it has one already.
InteractorModule::InteractorResourceSet *
InteractorModule::InteractorVisualizer::CreateResourceSet(Interactor &i)
{
    if (mSets.find(&i) != mSets.end())
        return 0;
    InteractorResourceSet set;
    eastl::pair<InteractorResourceMap::iterator, bool> result;
    result = mSets.insert(MakePairByValue(&i, set));
    return &result.first->second;
}

// The house's draw list calls this for each entry: the player's interactor draws itself.
void InteractorModule::InteractorVisualizer::InteractorOrderTableCallback(ELevelDrawData &data, EOrderTableData *entry)
{
    s_pERC = data.mRC;
    Interactor *interactor = InteractorManager::GetSingletonInline()->GetPlayerInteractorInline(entry->mPlayer, -1);
    if (interactor) {
        InteractorVisualizer *visualizer = InteractorManager::GetVisualizer();
        interactor->SetDrawState(entry->field_0x30[0]);
        interactor->Draw(*visualizer);
        data.DirtyModelMatrix();
        data.DirtyShader();
        data.DirtyViewMatrix();
        data.DirtyLights();
    }
}

#ifdef NON_MATCHING // 9 of 647 words; it has a jump table, so a match needs a file of its own
// The walls or fences along the line that the wall tool would take down; how many there are.
// Only the order of four stack slots differs: the game saves verts[2].mUVs's address in the first,
// this in the last. See DrawWallpaperRectPreview.
int InteractorModule::InteractorVisualizer::DrawPreviewOnAffectedWalls(WallManipulator &m, EVec3 from, EVec3 to)
{
    CTilePt startTile;
    CTilePt endTile;
    EVec3 side;
    InteractorResourceSet *set = GetInteractorResourceSet(&m);
    if (!set)
        return 0;
    ERShader *shader = set->GetShader(0x84853612);
    if (!shader)
        return 0;
    SetDefaultLights();
    GetVisibleSideOfWall(CameraManager::GetSingleton()->GetCamera(), from, to, &side);
    from += side;
    to += side;
    ConvertVertsToTiles(from, to, startTile, endTile);
    int direction = CTilePt::GetTileDirection(startTile, endTile);
    if (direction == 8)
        return 0;
    int segment = TileWalls::DirToWallSeg(direction);
    cFixedWorld *world = GetFixedWorld();
    TileWalls walls;
    EVec3 pos(from);
    EVec3 next(pos);
    GetAdjacentTileCoordinates(direction, 1, next);
    CTilePt tile(startTile);
    CTilePt nextTile(tile + CTilePt::sDirections[direction]);
    int drawn = 0;
    shader->Select(s_pERC, 0);
    while (!world->OutOfBounds(tile) && tile != endTile) {
        walls = world->GetWall(tile);
        int affected;
        if (m.IsDestructMode())
            affected = walls.HasWall(segment);
        else if (m.IsFenceMode())
            affected = walls.HasFenceNotWall(segment);
        else
            affected = walls.HasWallNotFence(segment);
        if (affected) {
            EGEVert *verts = (EGEVert *)s_pERC->Alloc(4 * sizeof(EGEVert), 0x10);
            verts[0].mColor[0] = 0x80;
            verts[0].mColor[1] = 0x80;
            verts[0].mColor[2] = 0x80;
            verts[0].mColor[3] = 0x80;
            verts[0].mNormal[0] = 0;
            verts[0].mNormal[1] = 0x7f;
            verts[0].mNormal[2] = 0;
            verts[0].mNormal[3] = 0;
            SetUV(verts[0].mUVs, EVec2(1.0f, 1.0f));
            SetVec4(verts[0].mPosition, pos.x, pos.y, m.GetAffectedWallHeight(), 1.0f);
            verts[1] = verts[0];
            SetUV(verts[1].mUVs, EVec2(1.0f, 0.0f));
            SetVec4(verts[1].mPosition, next.x, next.y, m.GetAffectedWallHeight(), 1.0f);
            verts[2] = verts[0];
            SetUV(verts[2].mUVs, EVec2(0.0f, 1.0f));
            SetVec4(verts[2].mPosition, pos.x, pos.y, 0.05f, 1.0f);
            verts[3] = verts[0];
            SetUV(verts[3].mUVs, EVec2(0.0f, 0.0f));
            SetVec4(verts[3].mPosition, next.x, next.y, 0.05f, 1.0f);
            s_pERC->ZTest(true, 2, 0, 0);
            s_pERC->ModelMatrixId();
            s_pERC->TriStrip(verts, 4);
            drawn++;
        }
        tile = nextTile;
        nextTile += CTilePt::sDirections[direction];
        nextTile.mLevel = 1;
        pos = next;
        GetAdjacentTileCoordinates(direction, 1, next);
    }
    return drawn;
}
#endif
