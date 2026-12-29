#include "common/EGlobal.h"
#include "common/ERQuickdata.h"
#include "engine/manager/EFontManager.h"
#include "engine/manager/EShaderManager.h"
#include "engine/utility/EVibrate.h"
#include "game/CameraDirector.h"
#include "game/ESims3DHead.h"
#include "game/ESpriteRender.h"
#include "game/GameData.h"
#include "game/ISimsObjectModel.h"
#include "game/cas/CasSimDescription.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/NeighborhoodCustomChar.h"
#include "game/simulator/utility/StringBuffer2.h"

// Wii: EFamilyConstructData, the family Create-a-Family makes. Field names ours.
struct EFamilyConstructData {
    ENeighborhoodCustomChar mMembers[6]; // 0x000
    StackString2<256> *mName;            // 0x180

    EFamilyConstructData() : mName(0) {}
};

// The picture-in-picture's size and constructor; its header keeps the class shorter.
class EPictureInPicture *ConstructPictureInPicture(void *memory) __asm__("__17EPictureInPicture");

// What the game needs whatever screen comes first: the build tools' tables, the shared shaders and
// font, the camera, the rumble, the simulator's globals and an empty family.
void EGlobal::SetDefaults()
{
    mCam = 0;
    *(EGameStateId *)&mGameStateId = EGameStateId(0);
    field_0x15c = 0.5f;
    mPlayerPerson = 0;
    field_0x160 = 0.5f;
    mFloorSet = 0;
    mWallSet = 0;
    *(void **)field_0x18c = 0;
    mHouse = 0;
    ERQuickdata *&buildTables = *(ERQuickdata **)field_0x1a0;
    if (!buildTables) {
        buildTables = _quickdataman.AddRef(0x19A16F2D, 0, 0);
        mWallSet = (VECTOR<WallTile *> *)buildTables->GetTable("WallSet")->rows;
        mFloorSet = (VECTOR<FloorTile *> *)buildTables->GetTable("FloorSet")->rows;
        *(void **)field_0x18c = buildTables->GetTable("FenceSet")->rows;
    }
    if (!mSpriteQuickdata)
        mSpriteQuickdata = _quickdataman.AddRef(0x0C33DB41, 0, 0);
    if (!*(ERQuickdata **)&field_0x1a0[4])
        *(ERQuickdata **)&field_0x1a0[4] = _quickdataman.AddRef(0x0C33DB41, 0, 0);
    if (!mLevelQuickdata)
        mLevelQuickdata = _quickdataman.AddRef(0xCD23D3F3, 0, 0);
    if (!*(ERShader **)field_0x1b4)
        *(ERShader **)field_0x1b4 = (ERShader *)_shaderman.AddRef(0xEA090184, 0, 0);
    if (!*(ERFont **)field_0x1bc)
        *(ERFont **)field_0x1bc = (ERFont *)_fontman.AddRef(0x67F664FB, 0, 0);
    if (!ISimsObjectModel::m_pWhiteShader)
        ISimsObjectModel::m_pWhiteShader = (ERShader *)_shaderman.AddRef(0x39B9B2BF, 0, 0);
    if (!mSpriteRenderMan)
        mSpriteRenderMan = new ESpriteRenderMan;
    if (!mPictureInPicture)
        mPictureInPicture = ConstructPictureInPicture(MainHeap()->MallocAlignedWrapper(0x4b0, 16, 0, 0));
    if (!mCameraDirector)
        mCameraDirector = new CameraDirector;
    mVibrate = new EVibrate;
    mVibrate->Enable();
    mVibrate->TurnOn(0);
    mVibrate->TurnOn(1);
    mHutTransparency = 0;
    ESims3DHead::InitShaders();
    field_0x47c = 0;
    field_0x480 = 0;
    globs->Startup();
    Globs::pEORGlobals = &_globals;
    SetupSubstitutionStrings();
    InitPlayerCheats();
    if (!_gd.mCustomChars) {
        _gd.mCustomChars = (ENeighborhoodCustomChar *)new EFamilyConstructData;
        ((EFamilyConstructData *)_gd.mCustomChars)->mName = new StackString2<256>;
        if (mEnableDefaultAsMale)
            _gd.mCustomChars->SetCustomSimDescription(new CasSimDescription(true));
    }
}
