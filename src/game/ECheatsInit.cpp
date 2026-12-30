#include "game/ECheats.h"
#include "common/EGlobal.h"
#include "engine/core/EApp.h"
#include "game/simulator/core/Plan.h"
#include "game/simulator/core2/TreeSim.h"
#include "game/simulator/core2/cXPerson.h"
#include "game/ui/core/OptionsRecon.h"

// Wii: ProfileMenu's switch.
class ProfileMenu {
public:
    static int s_enableProfiling; // 0x4A419C
};

// Wii: static members of TreeSim, whose header does not have them yet.
extern int sTestingTooLongInPrim __asm__("_7TreeSim$sTestingTooLongInPrim"); // 0x49241C
extern f32 sTooLongInPrimTime __asm__("_7TreeSim$sTooLongInPrimTime");       // 0x492420
extern f32 sTooLongInTickTime __asm__("_7TreeSim$sTooLongInTickTime");       // 0x492424
extern int sTraceOnlyOnPrimBreak __asm__("_7TreeSim$sTraceOnlyOnPrimBreak"); // 0x492428

// A macro in the original too: the game aligns the code after each cheat as the start of a loop,
// which an inline function doesn't give. Name ours.
#define ADD_CHEAT(name, type, value, description, a, b)                                                       \
    do {                                                                                                      \
        ECheatLookup *lookup = new ECheatLookup(field_0x100, name, type, value, description, a, b);           \
        if (lookup) {                                                                                         \
            field_0x100++;                                                                                    \
            AddNode(lookup, EChecksum::Compute(lookup->mName));                                               \
        }                                                                                                     \
    } while (0)

// Registers every debug cheat with the field it sets, reads the values the disc's file gives
// them, and lets the command line switch a few on.
void ECheats::Init(const EGlobal &globals)
{
    EmptyLookupList();
    ADD_CHEAT("BOOT2", kCheatText, (void *)&globals.mEORCheats[0x0], "", false, false);
    ADD_CHEAT("VER", kCheatVersion, (void *)&globals.mEORCheats[0x20], "", false, true);
    ADD_CHEAT("VMODE", kCheatText, (void *)&globals.mEORCheats[0x28], "", false, true);
    ADD_CHEAT("TEXT_TEST_STRING", kCheatText, (void *)&globals.mEORCheats[0x3c],
              "", true, true);
    ADD_CHEAT("cheat_version", kCheatVersion, (void *)&globals.mCheatVersion,
              "", true, true);
    ADD_CHEAT("skip_assert_waitforbutton", kCheatBool, (void *)&globals.mSkipAssertWaitForButton,
              "If enabled will skip the WaitForButton code when ASSERTS occur", false, true);
    ADD_CHEAT("skip_startup_movies", kCheatBool, (void *)&globals.mSkipStartupMovies,
              "If enabled the intro and maxis logo movies won't be played", false, true);
    ADD_CHEAT("skip_intro_movie", kCheatBool, (void *)&globals.mSkipIntroMovie,
              "If enabled the intro movie won't be played", false, true);
    ADD_CHEAT("skip_maxis_logo", kCheatBool, (void *)&globals.mSkipMaxisLogo,
              "If enabled the maxis logo won't be played", false, true);
    ADD_CHEAT("skip_start_screen", kCheatBool, (void *)&globals.mSkipStartScreen,
              "If enabled the start screen won't be shown", false, true);
    ADD_CHEAT("skip_lot_intro", kCheatBool, (void *)&globals.mSkipLotIntro,
              "If enabled the lot intro camera and thought balloons won't be played", true, true);
    ADD_CHEAT("dont_check_savegame_version", kCheatBool, (void *)&globals.mDontCheckSavegameVersion,
              "If enabled the savegame version check is ignored", false, true);
    ADD_CHEAT("enable_anim_preload_checks", kCheatBool, (void *)&globals.mEnableAnimPreloadChecks,
              "If this cheat is enabled it will check if animations have been preloaded "
              "before attempting to play it.", false, true);
    ADD_CHEAT("enable_hdd_support", kCheatBool, (void *)&globals.mEnableHddSupport,
              "Enable hdd support", false, true);
    ADD_CHEAT("enable_build_past_fire_code", kCheatBool, (void *)&globals.mEnableBuildPastFireCode,
              "If enabled can build without regard to fire code", false, true);
    ADD_CHEAT("enable_override", kCheatBool, (void *)&globals.mEnableOverride,
              "If enabled will allow the usage of the the resource file (.r files)", false, true);
    ADD_CHEAT("force_sync_head_revision_qdata", kCheatBool, (void *)&globals.mForceSyncHeadRevisionQdata,
              "If set it forces the head revision qdata to be used", false, true);
    ADD_CHEAT("enable_profiling", kCheatBool, &ProfileMenu::s_enableProfiling,
              "Enable in-game profiling (must be compiled in or this will get ignored)", false, true);
    ADD_CHEAT("enable_new_main_menu", kCheatBool, (void *)&globals.mEnableNewMainMenu,
              "Use the new \"random\" TSC6 main menu", false, true);
    ADD_CHEAT("juice_disable", kCheatBool, (void *)&globals.mJuiceDisable,
              "Disables Juice to allow a faster game startup time.  Information will not "
              "be collected by Juice when turned off.", true, true);
    ADD_CHEAT("enable_3d_wall_fade", kCheatBool, (void *)&globals.mEnable3dWallFade,
              "If enabled the 3d wall fade system is used instead of 2d system", false, true);
    ADD_CHEAT("disable_object_highlighting", kCheatBool, (void *)&globals.mDisableObjectHighlighting,
              "If set object highlighting is disabled", false, true);
    ADD_CHEAT("enable_flash_bounding_boxes", kCheatBool, (void *)&globals.mEnableFlashBoundingBoxes,
              "Enable colored bounding boxes used by flash text", false, true);
    ADD_CHEAT("enable_uneven_terrain", kCheatBool, (void *)&globals.mEnableUnevenTerrain,
              "If enabled, don't draw tiles, walk/place on uneven terrain", false, true);
    ADD_CHEAT("enable_ik", kCheatBool, (void *)&globals.mEnableIK,
              "If enabled, it would allow IK to work", false, true);
    ADD_CHEAT("disable_additional_raycasting", kCheatBool, (void *)&globals.mDisableAdditionalRaycasting,
              "If enabled, additional rays will be cast to keep sim's feet along slope of "
              "terrain", false, true);
    ADD_CHEAT("enable_midlot_fade_flags", kCheatBool, (void *)&globals.mEnableMidlotFadeFlags,
              "Enable midlot fade flags.", false, true);
    ADD_CHEAT("disable_pet_wants_balloons", kCheatBool, (void *)&globals.mDisablePetWantsBalloons,
              "If enabled allow pets to have a wants panel in HUD", true, true);
    ADD_CHEAT("enable_modal_dialog_timeout", kCheatBool, (void *)&globals.mEnableModalDialogTimeout,
              "Used to let modal dialogs timeout for autotesting.", false, true);
    ADD_CHEAT("disable_edith_dialogs", kCheatBool, (void *)&globals.mDisableEdithDialogs,
              "If set edith dialogs are disabled", false, true);
    ADD_CHEAT("enable_ignore_crafting_requirements", kCheatBool, &PlanManager::cheatIgnoreRequirements,
              "If enabled crafting items uses no requirements", false, true);
    ADD_CHEAT("enable_ignore_crafting_resources", kCheatBool, &PlanManager::cheatIgnoreResources,
              "If enabled crafting items uses no resources", false, true);
    ADD_CHEAT("enable_show_all_plans", kCheatBool, &PlanManager::cheatShowAllPlans,
              "If enabled all plans are visible", false, true);
    ADD_CHEAT("mux_win32_emulates_xbox_buttons", kCheatBool, (void *)&globals.mMuxWin32EmulatesXboxButtons,
              "Enable for Win32 build to use Xbox button images", false, true);
    ADD_CHEAT("mux_win32_emulates_ngc_buttons", kCheatBool, (void *)&globals.mMuxWin32EmulatesNgcButtons,
              "Enable for Win32 build to use NGC button images", false, true);
    ADD_CHEAT("mux_win32_emulates_ps2asia_buttons", kCheatBool, (void *)&globals.mMuxWin32EmulatesPs2AsiaButtons,
              "Enable for Win32 build to use PS2 Asia button images", false, true);
    ADD_CHEAT("enable_apt_debugger", kCheatBool, (void *)&globals.mEnableAptDebugger,
              "Enable AptDebugger", false, true);
    ADD_CHEAT("enable_player_selectable_pets", kCheatBool, (void *)&globals.mEnablePlayerSelectablePets,
              "If enabled allow pets to be selectable by the player", false, true);
    ADD_CHEAT("default_vibration_off", kCheatBool, (void *)&globals.mDefaultVibrationOff,
              "If enabled will disable vibration by default", false, true);
    ADD_CHEAT("enable_all_interactors", kCheatBool, (void *)&globals.mEnableAllInteractors,
              "If enabled cycle btwn all 3 interactors. Direct, Ray(2d), Sim(beam)", true, true);
    ADD_CHEAT("enable_free_items", kCheatBool, (void *)&globals.mEnableFreeItems,
              "If enabled all items don't cost any money when bought", false, true);
    ADD_CHEAT("show_selector_names", kCheatBool, (void *)&globals.mShowSelectorNames,
              "If true, the build buy dialog shows selector names", false, true);
    ADD_CHEAT("enable_all_objects_moveable", kCheatBool, (void *)&globals.field_0x414,
              "If enabled all objects can be moved", false, true);
    ADD_CHEAT("ignore_damage", kCheatBool, (void *)&globals.mIgnoreDamage,
              "If enabled, damage to objects and Sims is ignored", false, true);
    ADD_CHEAT("disable_passive_influence", kCheatBool, (void *)&globals.mDisablePassiveInfluence,
              "Turns off all passive influence motives including MFJH.", false, true);
    ADD_CHEAT("disable_PI_MFJH", kCheatBool, (void *)&globals.mDisablePIMFJH,
              "Disables Mobile Fonts of Joy and Happiness Passive Influence effect.", false, true);
    ADD_CHEAT("disable_PI_AllButMFJH", kCheatBool, (void *)&globals.mDisablePIAllButMFJH,
              "This turns off passive influence for everything EXCEPT MFJH.", true, true);
    ADD_CHEAT("enable_sound", kCheatBool, (void *)&globals.mEnableSound,
              "If set enables sound. Otherwise sound is turned off", true, true);
    ADD_CHEAT("skip_to_lot", kCheatByte, (void *)&globals.mSkipToLot,
              "if not 255 then skip mainmenu & cas and go straight into lot (1..16) "
              "specified (alw050607 - I don't think this still works", false, true);
    ADD_CHEAT("override_ngh_tutorial_stage", kCheatByte, (void *)&globals.mOverrideNghTutorialStage,
              "Used to override the tutorial stage value in the ngh file", false, true);
    ADD_CHEAT("override_ngh_tutorial_house", kCheatByte, (void *)&globals.mOverrideNghTutorialHouse,
              "Used to override the tutorial house number in the ngh file", false, true);
    ADD_CHEAT("enable_all_lots_on_map", kCheatBool, (void *)&globals.mEnableAllLotsOnMap,
              "Enable all lots for transport on pause menu map", false, true);
    ADD_CHEAT("sequence_lots", kCheatBool, (void *)&globals.mSequenceLots,
              "If enabled will transition lots after spending a random amount of time on "
              "each", false, true);
    ADD_CHEAT("sequence_lots_min_sec", kCheatFloat, (void *)&globals.mSequenceLotsMinSec,
              "minimum time on sequenced lot (in secs.)", false, true);
    ADD_CHEAT("sequence_lots_max_sec", kCheatFloat, (void *)&globals.mSequenceLotsMaxSec,
              "maximum time on sequenced lot (in secs.)", false, true);
    ADD_CHEAT("sequence_lots_ff", kCheatBool, (void *)&globals.mSequenceLotsFF,
              "If enabled will fast forward during in-lot time of sequencing lots", true, true);
    ADD_CHEAT("show_missing_assets", kCheatBool, (void *)&globals.mShowMissingAssets,
              "If enabled, notifications of missing assets will be shown on-screen.", false, true);
    ADD_CHEAT("show_fire_code_values", kCheatBool, (void *)&globals.mShowFireCodeValues,
              "Show the fire code values in the fire code violation dialog", false, true);
    ADD_CHEAT("enable_display_anim_names", kCheatBool, (void *)&globals.mEnableDisplayAnimNames,
              "Used to display the current animations being played. Warning: doesn't work "
              "on ps2 currently", false, true);
    ADD_CHEAT("enable_character_diagnotics", kCheatBool, (void *)&globals.mEnableCharacterDiagnostics,
              "Used to display diagnostic information on the current sim", false, true);
    ADD_CHEAT("display_text_boundaries", kCheatBool, (void *)&globals.mDisplayTextBoundaries,
              "Used to highlight the boundaries on the TV where text can't touch", false, true);
    ADD_CHEAT("display_motive_values", kCheatBool, (void *)&globals.mDisplayMotiveValues,
              "If enabled motive values are displayed as numbers", false, true);
    ADD_CHEAT("enable_flash_debug_messages", kCheatBool, (void *)&globals.mEnableFlashDebugMessages,
              "Enable flash debug messages to output window", false, true);
    ADD_CHEAT("wants_and_fears_log_autocapture", kCheatBool, (void *)&globals.mWantsAndFearsLogAutocapture,
              "Wants and Fears CUI log will automatically capture to a file", false, true);
    ADD_CHEAT("motive_delta_logging", kCheatBool, (void *)&globals.mMotiveDeltaLogging,
              "Turns on Set Motive logging for Selected Sim.", false, true);
    ADD_CHEAT("tree_sim_prim_profiling_on", kCheatBool, &sTestingTooLongInPrim,
              "Remembers and toggles Tree Sim primitive profiling on or off.  Can also be "
              "set from the Edith Testing dialog.", false, true);
    ADD_CHEAT("tree_sim_prim_threshhold", kCheatFloat, &sTooLongInPrimTime,
              "Sets the time in ms before a prim Trace is triggered.  Can also be set "
              "from the Edith Testing dialog.", false, true);
    ADD_CHEAT("tree_sim_tick_threshold", kCheatFloat, &sTooLongInTickTime,
              "Sets the time in ms before a tick Trace is triggered.  Can also be set "
              "from the Edith Testing dialog.", false, true);
    ADD_CHEAT("tree_sim_prim_trace_only", kCheatBool, &sTraceOnlyOnPrimBreak,
              "Edith Only: Signals Edith to trace only, not Treeassert.  Can also be set "
              "from the Edith Testing dialog.", false, true);
    ADD_CHEAT("number_prims_per_tick_before_error", kCheatShort, &TreeSim::sMaxIterations,
              "Number of primitives a single object can execute in a tick before we "
              "consider it an error.  Used to track large loops.", false, true);
    ADD_CHEAT("use_scaled_interaction_choices", kCheatBool, &cXPerson::sUseScalingInteractionRange,
              "Turns on smart range adjustments for sims.  When in good mood, picks from "
              "top 10 choices.  When in bad mood, picks from the top few.", false, true);
    ADD_CHEAT("dump_person_interaction_scores", kCheatBool, &cXPerson::sDumpTFBA,
              "Causes the Simulator to output TFBA scoring and Sim Motives to the output "
              "window.", false, true);
    ADD_CHEAT("dump_person_interaction_count", kCheatByte, &cXPerson::sDumpTFBACount,
              "Dumps the #n top scores for the Sim to the window.", false, true);
    ADD_CHEAT("display_performance_metrics", kCheatBool, (void *)&globals.mDisplayPerformanceMetrics,
              "Used to display the fps and cpu.", true, true);
    ADD_CHEAT("enable_clothing_catalog", kCheatBool, (void *)&globals.mEnableClothingCatalog,
              "If enabled the CAS has all the clothing in the game available", false, true);
    ADD_CHEAT("enable_cas_extra_debug_info", kCheatBool, (void *)&globals.mEnableCasExtraDebugInfo,
              "enable the availability of extra CAS debugging info, including the L1 "
              "debug menu.", false, true);
    ADD_CHEAT("display_game_assets_in_cas", kCheatBool, (void *)&globals.useGameStateTextures,
              "For debugging in-game assets in CAS", false, true);
    ADD_CHEAT("enable_cas_tweak_ui", kCheatBool, (void *)&globals.mEnableCasTweakUI,
              "Accept values from CAS Tweak UI (for lighting and such) Turn off when out "
              "of development phase.", false, true);
    ADD_CHEAT("enable_sim_npc_editing", kCheatBool, (void *)&globals.mEnableSimNpcEditing,
              "If true, NPC configuration options will be available in CAS.", false, true);
    ADD_CHEAT("enable_cas_icon_editing", kCheatBool, (void *)&globals.mEnableCasIconEditing,
              "If true, Icon configuration options will be available in CAS.", false, true);
    ADD_CHEAT("disable_shower_curtain", kCheatBool, (void *)&globals.mDisableShowerCurtain,
              "disables the shower curtain", false, true);
    ADD_CHEAT("force_auto_skin_change", kCheatBool, (void *)&globals.mForceAutoSkinChange,
              "If enabled, the Sim will randomly change skin continuously", false, true);
    ADD_CHEAT("enable_cas", kCheatBool, (void *)&globals.mEnableCas,
              "Enable Create-A-Sim -- old Create-A-Roommate", false, true);
    ADD_CHEAT("disable_slide_show", kCheatBool, (void *)&globals.mDisableSlideShow,
              "Disable the slideshow after CAS", false, true);
    ADD_CHEAT("enable_default_as_male", kCheatBool, (void *)&globals.mEnableDefaultAsMale,
              "If enabled CAS starts of with a male character as default", true, true);

    // Whatever the file says, the sound stays off when it was off.
    bool sound = _globals.mEnableSound;
    ReadCheatsFile();
    WriteCheatsFile();
    _globals.mOptionsRecon->mRumbleOn = !_globals.mDefaultVibrationOff;
    if (_pApp->GetArg("-nomovies") || _pApp->GetArg("-test_NGC")) {
        _globals.mSkipStartupMovies = true;
        _globals.mSkipIntroMovie = true;
        _globals.mSkipMaxisLogo = true;
        _globals.mSkipStartScreen = true;
    }
    if (_pApp->GetArg("-enable_dialog_timeout") || _pApp->GetArg("-test_NGC"))
        _globals.mEnableModalDialogTimeout = true;
    if (!sound)
        _globals.mEnableSound = false;
    field_0x108 = 0;
    EnableCheats();
}

void ECheats::WriteCheatsFile()
{
}
