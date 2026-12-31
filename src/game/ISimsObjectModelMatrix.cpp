#define CTILEPT_DECLARE_ONLY
#include "common/EGlobal.h"
#include "common/EVec3Length.h"
#include "engine/resource/ERModel.h"
#include "game/EHouse.h"
#include "game/ISimsObjectModelOrient.h"
#include "game/level/ERLevel.h"
#include "game/simulator/core/CTilePt.h"
#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/cXObject.h"

void PortalRoom(u32 data, bool reset, s16 &id, s16 &sub); // 0x34C910
f32 AltToWorld(const f32 &altitude);                      // 0x262078

// Wii's name: half a unit more on every side of the ground.
static inline void ExpandBoundingBox(EBound3 &bound)
{
    EVec3 corners[2];
    corners[0] = EVec3(bound.mMin.x - 0.5f, bound.mMin.y - 0.5f, bound.mMin.z);
    corners[1] = EVec3(bound.mMax.x + 0.5f, bound.mMax.y + 0.5f, bound.mMax.z);
    bound.Add(corners, 2);
}

static inline void CalcOrientedBoundBox(const ERModel *model, const EMat4 &mat, EBound3 &bound)
{
    bound.Transform(model->mBound, mat);
}

static inline void OrientShadow(ISimsObjectModel *model, const EMat4 &orient)
{
    EMat4 mat(orient);
    mat.PostTranslate(EVec3(0.0f, 0.0f, 0.1f));
    model->mShadow->SetOrient(mat);
}

// Puts the model where its object is: a portal learns the rooms on its two sides, a model that a Sim
// uses or carries follows the Sim's height, one inside another object stands in its slot, and the
// parts, the shadow and the light follow.
void ISimsObjectModel::ApplyMatrix(f32 rotation, const EVec3 &pos, const EVec3 &scale)
{
    if (!mData.mModel)
        return;
    if (mObject->IsPortal()) {
        EMat4 turn;
        turn.Id();
        turn.PostRotateZ(rotation);
        turn.PostTranslate(pos);
        EVec3 one(0.0f, 0.5f, 0.0f);
        EVec3 other(0.0f, -0.5f, 0.0f);
        one = turn * one;
        other = turn * other;
        CTilePt oneTile(one);
        CTilePt otherTile(other);
        FTilePt oneFine(oneTile.ToFTilePt());
        FTilePt otherFine(otherTile.ToFTilePt());
        int oneRoom = GetFixedWorld()->ResolveRoomID(oneFine, 1);
        int otherRoom = GetFixedWorld()->ResolveRoomID(otherFine, 1);
        RegisterThisSideFn(oneRoom, PortalRoom);
        RegisterOtherSideFn(otherRoom, PortalRoom);
    }
    mRotationAngle = rotation;
    mScale = scale;
    EVec3 at(pos);
    EVec2 offset(pos.x - _globals.mHouse->mPos.x, pos.y - _globals.mHouse->mPos.y);
    CTilePt tile(offset.x, offset.y, 1);
    int lastX = GetFixedWorld()->GetXSize() - 1;
    int lastY = GetFixedWorld()->GetYSize() - 1;
    u16 id = 0;
    if (tile.mX >= 1 && tile.mX <= lastX && tile.mY >= 1 && tile.mY <= lastY)
        id = GetFixedWorld()->GetRoom(tile);
    Room *room = GetRoomManager()->GetRoom(id);
    if (room)
        mOutside = room->IsOutside() ? 1 : 0;
    else
        mOutside = 1;
    EMat4 orient;
    orient.Id();
    orient.Scale(mScale);
    orient.PostRotateZ(rotation);
    orient.PostTranslate(at);
    SwapXY(orient);
    if (mObject->GetData(4) & ObjectSlot::GetHeightMask(6)) {
        cXObject *user = GetObjectModule()->GetObjectFromID(mObject->GetData(2));
        if (user) {
            if (user->mESimPerson) {
                SetCursFlags(GetCursFlags() | 0xc0);
                if (!mObject->GetDef()[0x50])
                    SetCursFlags(GetCursFlags() | 0x100);
                cXObject *contained = mObject->GetContainedObject(0);
                while (contained) {
                    ISimInstance *instance = contained->GetISimInstance();
                    if (instance) {
                        instance->SetCursFlags(GetCursFlags() | 0xc0);
                        if (!contained->GetDef()[0x50])
                            instance->SetCursFlags(GetCursFlags() | 0x100);
                        instance->SetObjOrient();
                    }
                    contained = contained->GetContainedObject(0);
                }
            } else if ((user->GetISimInstance()->GetCursFlags() & 0x40)
                       || user->GetISimInstance()->mAnimController.GetNodeCount()) {
                SetCursFlags(GetCursFlags() | 0xc0);
                if (!mObject->GetDef()[0x50])
                    SetCursFlags(GetCursFlags() | 0x100);
            }
        }
        orient.m[3][2] = GetHeightOffset();
    }
    cXObject *container = mObject->GetContainer();
    if (container && !mObject->IsMultiTile()) {
        f32 altitude = 0.0f;
        EVec3 offset(0.0f, 0.0f, 0.0f);
        cXObject *object = mObject;
        while (container) {
            ObjectSlot *slot = container->GetObjectSlotOutOfLine(object->GetContainedSlotNum());
            f32 x = slot->GetXOffset() * 0.0625f;
            f32 y = slot->GetYOffset() * 0.0625f;
            offset[1] += x;
            offset[0] += y;
            EMat4 turn;
            turn.RotateZ(container->GetData(1) * -0.785398163f);
            offset = turn * offset;
            altitude += slot->field_0x20;
            object = container;
            container = container->GetContainer();
        }
        offset.z = AltToWorld(altitude);
        orient.PostTranslate(offset);
    }
    SetOrient(orient);
    const ObjAnimDefList *defs = *(const ObjAnimDefList **)&mObject->GetDef()[0x60];
    if (mData.mModel && defs && defs->field_0x20) {
        EBound3 bound(0.0f);
        CalcOrientedBoundBox(mData.mModel, mMatrix, bound);
        bound.CalcBoundSphere(mData.mBoundSphere);
        ExpandBoundingBox(bound);
        SetBounds(bound);
        mAnimController.Enable(true, orient);
        field_0x4f4_0 = 0;
    }
    f32 roll;
    orient.GetHPR(mRotation, roll, roll);
    mWorldPos = *(const EVec3 *)&orient.m[3][0];
    OrientSubObjects(this);
    if (mShadow && mShadow != this && defs) {
        OrientShadow(this, orient);
    }
    if (mBulb) {
        const ObjBulbDef *bulb = (*(const ObjAnimDefList **)&mObject->GetDef()[0x60])->mBulb;
        if (bulb) {
            EMat4 orient;
            GetOrient(orient);
            switch (bulb->mType) {
            case 0: {
                EIPointLight *light = (EIPointLight *)mBulb;
                light->SetPosition(orient * EVec3(bulb->mPos.x, bulb->mPos.y, bulb->mPos.z));
                light->Init();
                break;
            }
            case 1: {
                EISpotLight *light = (EISpotLight *)mBulb;
                light->mPos.Set(bulb->mPos.x, bulb->mPos.y, bulb->mPos.z);
                light->mPos = orient * light->mPos;
                light->mDir.Set(bulb->mDir.x, bulb->mDir.y, bulb->mDir.z);
                light->mDir = orient.VectorRotate(light->mDir);
                Normalize(light->mDir);
                light->Init();
                break;
            }
            }
        }
    }
    if (mLevel)
        mLevel->NotifyInstanceMoved(this);
}
