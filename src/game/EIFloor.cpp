#include "game/EIFloor.h"
#include "engine/graphics/E3DWindow.h"
#include "engine/graphics/EGraphics.h"
#include "engine/manager/EShaderManager.h"
#include "game/EHouse.h"
#include "game/level/ELevelDrawData.h"
#include "game/level/EResource.h"

const char *EIFloor::GetInstName(EInstance::InstType &type)
{
    type = EInstance::INST_TYPE_FLOOR;
    return "I'm an EIFloor obj";
}

void EIFloor::SafeDelete()
{
    delete this;
}

const ETypeInfo *EIFloor::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *EIFloor::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 EIFloor::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 EIFloor::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}

EIFloor::~EIFloor()
{
    Cleanup();
}

void EIFloor::Update()
{
}

int EIFloor::GetNumRoomID()
{
    return mNumRooms;
}

void EIFloor::DrawShadow(ELevelDrawData &data)
{
    EFloorTileGroup *group = mGroups;
    ERC *erc = data.mRC;
    while (group) {
        erc->DisplayList(group->mDL);
        group = group->mNext;
    }
}

int EIFloor::VisibilityTest(E3DWindow &window)
{
    return window.Test(mFloorBounds);
}

void EIFloor::Cleanup()
{
    if (GetLevel())
        GetLevel()->RemoveInstance(this);
    EFloorTileGroup *group = mGroups;
    while (group) {
        EFloorTileGroup *next = group->mNext;
        delete group;
        group = next;
    }
    mGroups = 0;
    field_0x10c = 0;
    field_0x110 = 0;
}

EFloorTileGroup::~EFloorTileGroup()
{
    _pGfx->Destroy(mDL);
    mShader->DelRef();
}

// The first of the level's four shaders (g_levelShaders), held once more for the ceilings.
void EIFloor::LoadCeilingShader()
{
    if (!m_sCeilingShader)
        m_sCeilingShader = (ERShader *)_shaderman.AddRef(0xCA32F60F, 0, 0);
}

void EIFloor::UnloadCeilingShader()
{
    RESOURCE_DELREF(m_sCeilingShader);
}
