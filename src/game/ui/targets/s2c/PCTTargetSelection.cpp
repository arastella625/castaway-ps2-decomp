#include "game/ui/targets/s2c/PCTTarget.h"

// Its own file: the rebuild places one jump table per object.

// Shows the selected thing: the icons of its motive ratings, and its model or its picture.
bool PCTTarget::on_selection_changed()
{
    calc_motive_ratings();
    for (u32 i = 0; i < 4; i++) {
        if (mMotiveValues[i]) {
            u32 shader = UISimulatorSupport::MotiveShaderIDs[mMotiveKinds[i]];
            Install2DObject(mMotiveNames.GetString(i), shader, 0);
        }
    }
    cCellInfo *cell = GetSelectedCell();
    mShow2D = false;
    mShow3D = false;
    if (update_object_shader() && cell) {
        switch (cell->mType) {
        case PCT_NONE:
            break;
        case PCT_OBJECT:
        case PCT_HUT:
            mShow3D = true;
            break;
        case PCT_FENCE:
        case PCT_WALLPAPER:
        case PCT_FLOOR:
            mShow2D = true;
            break;
        }
    }
    mCanAfford = can_afford_selection();
    set_control_visible("CAT_ObjDisp2D", mShow2D);
    if (!mShow2D && m2D->ContainsEntry("CAT_ObjDisp2D"))
        UnInstall2DObject("CAT_ObjDisp2D");
    set_control_visible("CAT_ObjDisp3D", mShow3D);
    if (!mShow3D && m3D->ContainsEntry("CAT_ObjDisp3D"))
        UnInstall3DObject("CAT_ObjDisp3D");
    return true;
}
