#include "common/EGlobal.h"
#include "game/GameData.h"
#include "game/ui/core/UIAUDIO.h"
#include "game/ui/targets/s2c/H2DTarget.h"
#include "game/EMemoryMeterWin.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"

// Wii's names for the meters' owners; only what the fire code calls is declared.
class ERoomWall {
public:
    static float GetWallMeterValue(int &count); // 0x31A158
};

class EIFenceWall {
public:
    static float GetFenceMeterValue(); // 0x347CB0
};

namespace UISimulatorSupport {

inline float FireMarshall::GetObjectFireValue(bool poll)
{
    if (poll)
        GetMemoryMeterWin(&_gd)->PollMemoryLevels();
    float value = GetMemoryMeterWin(&_gd)->mLevel;
    if (value >= 1.0f && _globals.mEnableBuildPastFireCode)
        return 0.97f;
    return value;
}

// The walls and fences at their limits count together, as the mean of the two meters.
inline float CompositeFireValue(bool poll)
{
    float walls = 0.0f;
    float objects = FireMarshall::GetObjectFireValue(poll);
    if (poll) {
        int count;
        walls = ERoomWall::GetWallMeterValue(count);
        walls += EIFenceWall::GetFenceMeterValue();
        walls *= 0.5f;
    }
    if (walls < objects)
        return objects;
    return walls;
}

FireMarshall::FireMarshall()
{
    mWarned80 = false;
    mWarned95 = false;
    mOver95Again = false;
    mLaunch80 = false;
    mLaunch95 = false;
    field_0x10 = false;
    mDialogOpen = false;
    m_SavedWallValue = 0.0f;
    m_SavedFenceValue = 0.0f;
    float value = GetCompositeFireValue(true);
    if (value > 0.8f) {
        mWarned80 = true;
        if (value > 0.95f)
            mWarned95 = true;
    }
}

#ifdef NON_MATCHING
// All 156 words match. rebuild.py keeps it as assembly, because its pointers to member functions
// are constants in .rodata that hold an address, and the rebuild only confirms text and jump
// tables there.
void FireMarshall::SpawnFirecodeDialog(char *text)
{
    mDialog.field_0x4 = 0;
    mDialog.field_0x30 = _globals.GetNewUIString("firecode_header", 0);
    mDialog.field_0x2c = _globals.GetNewUIString(text, 0);
    mDialog.field_0x44 = 0x8E35EC90;
    mDialog.mNumButtons = 1;
    mDialog.field_0x34 = _globals.GetNewUIString("ok", 0);
    mDialog.mSelectionFunctor =
        makeFunctor((CBFunctor1<int> *)0, *this, &FireMarshall::DialogSelectionCallback);
    mDialog.mZeroInputFunctor = makeFunctor((CBFunctor0 *)0, *this, &FireMarshall::DialogClosedCallback);
    mDialog.mClosedFunctor = makeFunctor((CBFunctor0 *)0, *this, &FireMarshall::DialogClosedCallback);
    mDialog.field_0x14 = 0;
    UIAUDIO *audio = UIAUDIO::Instance();
    if (audio)
        audio->PlaySound(0x3804219F);
    mDialogOpen = true;
    mDialog.SpawnDialog();
}
#endif

void FireMarshall::EnforceFireCode()
{
    if (mOver95Again && _gd.mHud && GetCompositeFireValue(true) > 0.95f)
        _gd.mHud->pad_0x94 = 1;
}

void FireMarshall::LaunchWarnings()
{
    if (field_0x10 || mLaunch80 || mLaunch95) {
        if (field_0x10) {
            SpawnFirecodeDialog("firecode_text_1");
            field_0x10 = false;
        } else if (mLaunch80) {
            SpawnFirecodeDialog("firecode_text_2");
            mLaunch80 = false;
        } else if (mLaunch95) {
            SpawnFirecodeDialog("firecode_text_3");
            mLaunch95 = false;
        }
    }
}

float FireMarshall::GetCompositeFireValue(bool poll)
{
    float walls = 0.0f;
    float objects = GetObjectFireValue(poll);
    if (poll) {
        int count;
        walls = ERoomWall::GetWallMeterValue(count);
        walls += EIFenceWall::GetFenceMeterValue();
        walls *= 0.5f;
    }
    if (walls < objects)
        return objects;
    return walls;
}

bool FireMarshall::AllowPlacement()
{
    if (CompositeFireValue(true) >= 1.0f) {
        mLaunch95 = true;
        return false;
    }
    return true;
}

void FireMarshall::UpdateFireCode()
{
    float value = CompositeFireValue(true);
    if (value > 0.8f) {
        if (!mWarned80) {
            mWarned80 = true;
            mLaunch80 = true;
        } else if (value > 0.95f) {
            if (mWarned95) {
                mOver95Again = true;
            } else {
                mWarned95 = true;
                mLaunch95 = true;
            }
        }
    }
}

void FireMarshall::DialogSelectionCallback(int)
{
    mDialogOpen = false;
}

void FireMarshall::DialogClosedCallback()
{
    mDialogOpen = false;
}

}
