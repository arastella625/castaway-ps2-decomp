#define CTILEPT_DECLARE_ONLY
#include "engine/manager/EShaderManager.h"
#include "engine/resource/ERModel.h"
#include "game/EHouse.h"
#include "game/ERoom.h"
#include "game/ISimsObjectModel.h"
#include "game/animation/EParticleObj.h"
#include "game/animation/WindTree.h"
#include "game/level/EIDirLight.h"
#include "game/level/EIPointLight.h"
#include "game/simulator/core/CTilePt.h"
#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/cXObject.h"
#include "game/simulator/core2/cXPortal.h"

// Wii's names: the rooms on the two sides of an object, by its room variable (ThisSide) or the
// wall it stands in (OtherSide). `sub` is the room and `id` the room that lights it.
void OtherSide(u32 data, bool reset, s16 &id, s16 &sub)
{
    id = sub = ((ISimsObjectModel *)data)->GetAdjacentRoom(reset);
    if (GetRoomManager() && VALIDROOMID(id)) {
        Room *room = GetRoomManager()->GetRoom(id);
        if (room)
            sub = room->field_0xa;
    }
}

void ThisSide(u32 data, bool reset, s16 &id, s16 &sub)
{
    id = sub = ((cXObject *)data)->GetRoom();
    if (GetRoomManager() && VALIDROOMID(id)) {
        Room *room = GetRoomManager()->GetRoom(id);
        if (room)
            sub = room->field_0xa;
    }
}

// cXObject::IsWindow, as in PlaceManipulator.cpp.
static inline bool IsWindow(cXObject *object)
{
    bool window = false;
    if (object->GetTypeOutOfLine() == 8 && (s16)object->GetSelector()->GetFnTable()->HasFunction(kObjEntryPortal) == 0)
        window = true;
    return window;
}

void ISimsObjectModel::SetSOMModel(u32 id)
{
    u32 oldModel = mData.mModelID;
    SetModel(id, mObject->IsRoof(), 0, 0);
    if (IsWindow(mObject) && !mPortalType)
        mPortalType = 1;
    mAnimController.SetModelScaler(mData.mModel->mScale);
    // A new model for an object that animates: the controller starts again with it.
    if (oldModel != id && mAnimMode && field_0x4f4_0) {
        EMat4 orient;
        GetOrient(orient);
        mAnimController.Enable(true, orient);
        mAnimController.Enable(false, orient);
    }
}

void ISimsObjectModel::UpdateParticle(const ObjAnimDef *def)
{
    if (mObject->GetData(0x22) == 0) {
        u32 id = def->mEffectID;
        if (mAnimDef.GetEffectAttachmentId() != id) {
            mAnimDef.SetEffectAttachmentId(id);
            DeleteNonContinualParticleEffects();
            Effects::EParticleObj *particle = new Effects::EParticleObj;
            EMat4 orient;
            GetOrient(orient);
            if (particle->CreateEffects(orient, 0.0f, def))
                mParticles.AddTail(particle);
            else
                delete particle;
        }
    }
}

void ISimsObjectModel::DeleteNonContinualParticleEffects()
{
    bool done = false;
    while (!done) {
        NLIteratorPtrType *found = 0;
        for (NLIteratorPtrType *node = mParticles.Head(); node && !found; node = node->mNext) {
            if (!mParticles.GetValue(node)->field_0x10)
                found = node;
        }
        if (found)
            mParticles.Delete(found);
        else
            done = true;
    }
}

void ISimsObjectModel::ChageShader(u32 oldShader, u32 newShader)
{
    if (mData.mModel) {
        if (mShader) {
            mShader->DelRef();
            mShader = 0;
        }
        if (newShader) {
            mShader = _shaderman.AddRef(newShader, 0, 0);
            ChangeShader(oldShader, newShader);
        }
    }
}

// Starts the animation controller, with a tree's sway where the definition asks for it, and makes
// the lights of the model file.
void ISimsObjectModel::SetupCharacter()
{
    u32 *anims = *(u32 **)&mObject->GetDef()[0x60];
    if (anims && anims[8]) {
        if (mObject->GetDef()[0x4e]) {
            mAnimController.Init(anims[8], (eAnimatedObjectType)6, 0);
            mAnimController.SetProceduralTrack((eTrackFlags)0x100, 0, TreeManager::AnimateEdithTree, this);
        } else {
            mAnimController.Init(anims[8], (eAnimatedObjectType)1, 0);
        }
    }
    if (mData.mModel) {
        int count = mData.mModel->mLights.GetCount();
        for (int i = 0; i < count; i++) {
            EILight *light = 0;
            SimsLightInfo &info = mData.mModel->mLights[i];
            switch ((s16)info.field_0x0) {
            case 0: {
                EIPointLight *point = new EIPointLight;
                point->mFalloffStart = *(f32 *)&info.field_0x18;
                point->mFalloffEnd = *(f32 *)&info.field_0x18 * 2.0f;
                point->mHasFalloff = true;
                point->SetPosition(EVec3(0.0f, 0.0f, 0.0f));
                light = point;
                break;
            }
            case 1: {
                EIDirLight *directional = new EIDirLight;
                directional->SetDir(EVec3(0.0f, 0.0f, 0.0f));
                light = directional;
                break;
            }
            }
            if (light) {
                light->SetColor(info.field_0x8);
                light->SetIntensity(*(f32 *)&info.field_0x14);
                light->field_0x80 = true;
                light->mEnabled = true;
                light->field_0x88 = 0;
                light->UseScaleIntensity(false);
                light->mThisSideData = (u32)mObject;
                light->mThisSideFn = ThisSide;
                mHouse->GetRLevel()->InsertLight(light);
                mPointLights.Add(light);
            }
        }
    }
}

// cFixedWorld::OutOfBounds with a bool result.
static inline bool OutOfBounds(const cFixedWorld *world, const CTilePt &tile)
{
    if (tile.mX < 1 || tile.mX >= world->mXSize - 1 || tile.mY < 1 || tile.mY >= world->mYSize - 1)
        return true;
    return false;
}

// The wall a door or a window stands in.
void ISimsObjectModel::SetWallForPortal()
{
    mWall = 0;
    if (mObject && mObject->IsPortal() && mHouse && mHouse->mWalls) {
        cXPortal *portal = mObject->GetPortal();
        ERoom *walls = mHouse->mWalls;
        int segment = portal->GetRequiredSegment();
        CTilePt tile = mObject->GetCTilePt();
        bool inBounds = OutOfBounds(gFixedWorld, tile);
        inBounds = !inBounds;
        if (inBounds && !segment) {
            TileWalls tileWalls = gFixedWorld->GetWall(tile);
            for (int i = tileWalls.First(); i; i = tileWalls.Next(i)) {
                if (portal->GetDef()[0x2e] == tileWalls.GetStyle(i)) {
                    segment = i;
                    break;
                }
            }
        }
        if (inBounds && segment)
            mWall = walls->GetWallFromTileAndSegment(segment, tile);
    }
}

// Wii: EMat4::SwapXY, inlined on PS2.
static inline void SwapXY(EMat4 &mat)
{
    for (int i = 0; i < 4; i++) {
        f32 x = mat.m[i][0];
        mat.m[i][0] = mat.m[i][1];
        mat.m[i][1] = x;
    }
}

void ISimsObjectModel::OrentSubObject()
{
    f32 angle = mObject->GetData(1) * 0.785398163f;
    EMat4 orient;
    f32 x = mHouse->mPos.x;
    f32 y = mHouse->mPos.y;
    CTilePt tile = mObject->GetCTilePt();
    orient.Id();
    orient.RotateZ(angle);
    orient.PostTranslate(EVec3(tile.GetXOutOfLine() + x, tile.GetYOutOfLine() + y, 0.0f));
    SwapXY(orient);
    SetOrient(orient);
    Init();
}

#include "common/EGlobal.h"
#include "common/ERQuickdata.h"
#include "game/simulator/core/ObjectIterator.h"

// Wii's name: a row of the quickdata table that finds a counter's model with a sink in it. The
// fields' names are ours.
struct ECntrMdlLkupNode {
    u32 mCounterModel;  // 0x00  the object's first graphic
    u32 mSinkModel;     // 0x04  the model of the sink on it
    u32 mCutoutModel;   // 0x08  what the counter's own model becomes
    u32 field_0xc;
};

// ISimsObjectModel::SetObjOrient, inlined on PS2 where the counter top calls it.
static inline void SetBaseObjOrient(ISimsObjectModel *model)
{
    cXObject *object = model->mObject;
    f32 x = model->mHouse->mPos.x;
    f32 y = model->mHouse->mPos.y;
    CTilePt tile = object->GetCTilePt();
    f32 rotation = object->GetData(1) * 0.78539819f;
    model->mRotation = rotation;
    model->ApplyMatrix(rotation, EVec3(tile.GetXOutOfLine() + x, tile.GetYOutOfLine() + y, 0.0f), EVec3(1.0f));
}

// Wii builds the iterator in place; through a function the game's registers come out.
static inline ObjectIterator TileObjects(const CTilePt &tile)
{
    return ObjectIterator(tile, ObjectIterator::kAll);
}

static inline const ObjAnimDef &GetObjAnimDef(cXObject *object, int graphic)
{
    return (**(VECTOR<ObjAnimDef> **)&object->GetDef()[0x60])[graphic];
}

// TileObjects is needed: with the iterator built in place its address stays in a register (9
// words).
// Turns the object to its direction, and puts a sink standing on the same tile into the counter:
// the counter takes a model with a hole, and the sink's model becomes a sub-model.
void ISimsCounterTopObject::SetObjOrient()
{
    if (mLevel)
        RemoveSubModelsFromHouse(mLevel);
    mSubModels.SafeDeleteAll();

    cXObject *object = mObject;
    int graphic = object->GetData(0);
    if (graphic >= (*(VECTOR<ObjAnimDef> **)&object->GetDef()[0x60])->size())
        graphic = 0;
    u32 model = GetObjAnimDef(object, graphic).mModelID;
    const VECTOR<ECntrMdlLkupNode> table =
        *(const VECTOR<ECntrMdlLkupNode> *)_globals.mSpriteQuickdata->GetTable("ECntrMdlLkupTable")->rows;
    const ECntrMdlLkupNode *node = 0;
    u32 counterModel = GetObjAnimDef(object, 0).mModelID;
    for (int i = 0; i < table.size(); i++) {
        if (table[i].mCounterModel == counterModel) {
            node = &table[i];
            break;
        }
    }

    CTilePt tile = object->GetCTilePt();
    if (tile.GetXOutOfLine() < 0 || tile.GetXOutOfLine() > gFixedWorld->GetXSize() || tile.GetYOutOfLine() < 0
        || tile.GetYOutOfLine() > gFixedWorld->GetYSize()) {
        SetBaseObjOrient(this);
        return;
    }
    {
        for (ObjectIterator it = TileObjects(tile); !it.finished(); ++it) {
            cXObject *other = *it;
            if (IsSinkId(other)) {
                ISimsObjectModel *sink = new ISimsObjectModel;
                sink->mHouse = mHouse;
                sink->mObject = other;
                sink->mThisSideData = (u32)other;
                sink->mThisSideFn = ThisSide;
                sink->SetSOMModel(node->mSinkModel);
                sink->OrentSubObject();
                mSubModels.AddTail(sink);
                sink->mNoHeightOffset = 1;
                if (mLevel)
                    InsertSubModelsInHouse(mLevel);
                model = node->mCutoutModel;
                break;
            }
        }
    }
    SetSOMModel(model);
    SetBaseObjOrient(this);
    Init();
}

ISimsObjectModel::ISimsObjectModel() : mEvents(eastl::allocator(0))
{
    mObject = 0;
    mHouse = 0;
    mShadow = 0;
    mBulb = 0;
    mShader = 0;
    mAnimState = 0xFFFFFFFF;
    mWall = 0;
    field_0x5e4 = -1;
    mAnimMode = 0;
    field_0x514 = 0.0f;
    field_0x51c = 60.0f;
    mAnimDef.SetAnimationID(0);
    mAnimDef.SetModelID(0);
    mAnimDef.SetSearchShaderID(0);
    mAnimDef.SetShaderID(0);
    mAnimDef.SetEffectAttachmentId(0);
    field_0x4f4_0 = 0;
    mParticlesOff = 0;
    field_0x4f4_4 = 0;
    mOutside = 0;
    mNoHeightOffset = 0;
    mInstanceFlags |= 0x300;
    mFlags = 0;
    field_0x4f8 = 0;
    field_0x4fc = 1;
    field_0x500 = 0;
    field_0x504 = 1;
    field_0x508 = 0;
    field_0x520 = 0;
    field_0x594.x = field_0x594.y = field_0x594.z = 0.0f;
    mAnimTime = 0.0f;
    mNextNote = 0;
    mReplayNotes = 1;
    field_0x5bc = 0;
    mPreloadAnim = 0;
    field_0x5d8 = 0;
    field_0x5dc = 0;
    field_0x5e0 = 0;
    field_0x5b4 = 0;
    mCursorModel = (ERModel *)_modelman.AddRef(0xC1A394FD, 0, 0);
}
