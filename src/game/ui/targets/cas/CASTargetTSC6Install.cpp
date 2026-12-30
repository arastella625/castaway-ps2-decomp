#include "game/ui/targets/cas/CASTargetTSC6.h"

#include "game/ui/core/UIAUDIO.h"

// Wii: InstallGetVariableCommand, InstallSetVariableCommand and InstallGetLocalizableCommand,
// UIObjectBase members that PS2 inlines.
static inline int InstallGetVariable(CASTargetTSC6 *target, const char *name)
{
    if (target->mEnabled)
        return target->mGetVariableTable->InstallCommand(name, target->mGetVariableFunctor);
    return 0;
}

static inline int InstallSetVariable(CASTargetTSC6 *target, const char *name)
{
    if (target->mEnabled)
        return target->mSetVariableTable->InstallCommand(name, target->mSetVariableFunctor);
    return 0;
}

static inline int InstallGetLocalizable(CASTargetTSC6 *target, const char *name)
{
    if (target->mEnabled)
        return target->mGetLocalizableTable->InstallCommand(name, target->mGetLocalizableFunctor);
    return 0;
}

// Tells the UI tables which of the Flash screens' names this target answers.
void CASTargetTSC6::InstallCMUFlashCommands()
{
    InstallGetVariable(this, "CMU_exists");
    InstallGetVariable(this, "CAS_exists");
    InstallGetVariable(this, "CGR_exists");
    InstallGetVariable(this, "CMU_init_choices");
    InstallGetVariable(this, "CGR_deleteEnabled");
    InstallGetVariable(this, "CMU_iniMorph_00");
    InstallGetVariable(this, "CMU_iniMorph_01");
    InstallGetVariable(this, "CMU_iniMorph_02");
    InstallGetVariable(this, "CMU_iniMorph_03");
    InstallGetVariable(this, "CMU_iniMorph_04");
    InstallGetVariable(this, "CMU_hideOnInit");
    InstallGetVariable(this, "CMU_genderMale");
    InstallGetVariable(this, "CAS_GetDyeCount");
    InstallGetVariable(this, "CAS_AllowInput");
    InstallSetVariable(this, "CGR_Hit");
    InstallSetVariable(this, "CGR_Delete");
    InstallSetVariable(this, "CMU_SQUARE_BUTTON");
    InstallSetVariable(this, "CMU_Choice");
    InstallSetVariable(this, "CMU_Highlight");
    InstallSetVariable(this, "CMU_ArrowOption");
    InstallSetVariable(this, "CMU_RefreshCallback");
    InstallSetVariable(this, "CMU_HideCallback");
    InstallSetVariable(this, "CAS_nav");
    InstallSetVariable(this, "CMU_morphVal_00");
    InstallSetVariable(this, "CMU_morphVal_01");
    InstallSetVariable(this, "CMU_morphVal_02");
    InstallSetVariable(this, "CMU_morphVal_03");
    InstallSetVariable(this, "CMU_morphVal_04");
    InstallSetVariable(this, "CMU_sexSet");
    InstallSetVariable(this, "CMU_Randomize");
    InstallSetVariable(this, "CHT_Accept");
    InstallGetLocalizable(this, "CMU_title");
    InstallGetLocalizable(this, "CMU_button_00");
    InstallGetLocalizable(this, "CMU_button_01");
    InstallGetLocalizable(this, "CMU_button_02");
    InstallGetLocalizable(this, "CMU_button_03");
    InstallGetLocalizable(this, "CMU_button_04");
    InstallGetLocalizable(this, "CMU_button_05");
    InstallGetLocalizable(this, "CMU_button_06");
    InstallGetLocalizable(this, "CMU_button_07");
    InstallGetLocalizable(this, "CMU_arrNum_00");
    InstallGetLocalizable(this, "CMU_arrNum_01");
    InstallGetLocalizable(this, "CMU_arrNum_02");
    InstallGetLocalizable(this, "CMU_arrNum_03");
    InstallGetLocalizable(this, "CMU_arrNum_04");
    InstallAudio("CAS_SndShow", 0x6BBC4ACB);
    InstallAudio("CAS_SndHide", 0xF5AD110C);
    InstallAudio("CAS_SndBrowse", 0xD2EA5CE5);
    InstallAudio("CAS_SndHit", 0x1D172BEE);
    InstallAudio("CAS_SndCancel", 0x2AAFF358);
    InstallAudio("CAS_SndError", 0x3804219F);
}
