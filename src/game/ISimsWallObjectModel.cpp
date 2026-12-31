#define CTILEPT_DECLARE_ONLY
#include "game/EHouse.h"
#include "game/EIObjTileBoundRect.h"
#include "game/ISimsObjectModelOrient.h"
#include "game/simulator/core/CTilePt.h"
#include "game/simulator/core/cXMTObject.h"

// Wii: EVec3's operator EVec2 &.
static inline const EVec2 &OnGround(const EVec3 &v) { return *(const EVec2 *)&v; }

// The model stands in the middle of the object's tiles, moved to the side of the tile that the
// object faces, where the wall is.
void ISimsWallObjectModel::SetObjOrient()
{
    cXObject *object = mObject;
    EMat4 orient;
    f32 houseX = mHouse->mPos.x;
    f32 houseY = mHouse->mPos.y;
    int direction = object->GetData(1);
    f32 rotation = direction * 0.785398163f;
    EVec2 pos(0.0f);
    if (object->IsMultiTile()) {
        cXMTObject *part = object->GetMTObject();
        cXMTObject *first = part->mFirstPart;
        if (!first)
            first = part;
        direction = object->GetData(1);
        rotation = direction * 0.785398163f;
        if (!part->IsDynamic()) {
            EIObjTileBoundRect rect;
            rect.Set(object->GetCTilePt());
            for (; first; first = first->mNextPart)
                rect.AddTilePt(first->GetCTilePt());
            rect.GetCenter(pos);
        } else {
            pos.Set(object->GetCTilePt().GetXf(), object->GetCTilePt().GetYf());
        }
    } else {
        CTilePt tile = object->GetCTilePt();
        pos = OnGround(tile.GetEVec3());
    }
    orient.Id();
    orient.RotateZ(rotation);
    f32 x = 0.0f;
    f32 y = 0.0f;
    switch (direction) {
    case 0:
        y += 0.45f;
        break;
    case 2:
        x -= 0.45f;
        break;
    case 4:
        y -= 0.45f;
        break;
    case 6:
        x += 0.45f;
        break;
    }
    orient.PostTranslate(pos.x + houseX + x, pos.y + houseY + y, 0.0f);
    SwapXY(orient);
    SetOrient(orient);
    OrientSubObjects(this);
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
}
