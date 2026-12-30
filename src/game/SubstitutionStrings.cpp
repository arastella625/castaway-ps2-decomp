#include "common/EGlobal.h"
#include "game/simulator/utility/BString2.h"

// The tokens that stand for a value or a button in the game's texts, in angle brackets there.
// Names are Wii's, which kept them from the GameCube: on PS2 its A, B, X and Y are the cross,
// the circle, the triangle and the square, and L, R and Z are L1, R1 and "L2R2". The last is
// only on PS2 (name ours).
extern BString2 _sHoursLookup;               // 0x5253B8
extern BString2 _sHours24Lookup;             // 0x5253C0
extern BString2 _sMinLookup;                 // 0x5253C8
extern BString2 _sAM_PMLookup;               // 0x5253D0
extern BString2 _sNum;                       // 0x5253D8
extern BString2 _sAmount;                    // 0x5253E0
extern BString2 _sName;                      // 0x5253E8
extern BString2 _sLiquidate;                 // 0x5253F0
extern BString2 _sDlrSgn;                    // 0x5253F8
extern BString2 _s1000s;                     // 0x525400
extern BString2 _s100s;                      // 0x525408
extern BString2 _sColon;                     // 0x525410
extern BString2 _sComma;                     // 0x525418
extern BString2 _sLbrack;                    // 0x525420
extern BString2 _sRbrack;                    // 0x525428
extern BString2 _sButtonSymbol;              // 0x525430
extern BString2 _sNewLine;                   // 0x525438
extern BString2 _sAButtNGC;                  // 0x525440
extern BString2 _sBButtNGC;                  // 0x525448
extern BString2 _sXButtNGC;                  // 0x525450
extern BString2 _sYButtNGC;                  // 0x525458
extern BString2 _sLButtNGC;                  // 0x525460
extern BString2 _sRButtNGC;                  // 0x525468
extern BString2 _sZButtNGC;                  // 0x525470
extern BString2 _sLanalogButtNGC;            // 0x525478
extern BString2 _sRanalogButtNGC;            // 0x525480
extern BString2 _sSelectButtNGC;             // 0x525488
extern BString2 _sStartButtNGC;              // 0x525490
extern BString2 _sWallButtonButtNGC;         // 0x525498
extern BString2 _sCenterCursorButtonButtNGC; // 0x5254A0
extern BString2 _sDpadButtNGC;               // 0x5254A8
extern BString2 _sHungerButtNGC;             // 0x5254B0
extern BString2 _sComfortButtNGC;            // 0x5254B8
extern BString2 _sHygieneButtNGC;            // 0x5254C0
extern BString2 _sBladderButtNGC;            // 0x5254C8
extern BString2 _sEnergyButtNGC;             // 0x5254D0
extern BString2 _sFunButtNGC;                // 0x5254D8
extern BString2 _sSocialButtNGC;             // 0x5254E0
extern BString2 _sRoomButtNGC;               // 0x5254E8
extern BString2 _sGButtNGC;                  // 0x5254F0
extern BString2 _sDButtNGC;                  // 0x5254F8
extern BString2 _sIButtNGC;                  // 0x525500
extern BString2 _ssxButtNGC;                 // 0x525508
extern BString2 _sdxButtNGC;                 // 0x525510
extern BString2 _sDpadUpButtNGC;             // 0x525518
extern BString2 _sDpadDownButtNGC;           // 0x525520
extern BString2 _sDpadLeftButtNGC;           // 0x525528
extern BString2 _sDpadRightButtNGC;          // 0x525530
extern BString2 _sThe1TextNGC;               // 0x525538
extern BString2 _sThe2TextNGC;               // 0x525540
extern BString2 _sThe3TextNGC;               // 0x525548
extern BString2 _sButton1NGC;                // 0x525550
extern BString2 _sButton2NGC;                // 0x525558
extern BString2 _sButton3NGC;                // 0x525560
extern BString2 _sR2ButtNGC;                 // 0x525568

// 16-bit text, which a literal cannot be on this compiler.
static const u16 kHoursLookup[] = { 'h', 'o', 'u', 'r', 0 };
static const u16 kHours24Lookup[] = { 'h', 'o', 'u', 'r', 's', '2', '4', 0 };
static const u16 kMinLookup[] = { 'm', 'i', 'n', 0 };
static const u16 kAM_PMLookup[] = { 'a', 'm', '-', 'p', 'm', 0 };
static const u16 kNum[] = { 'n', 'u', 'm', 0 };
static const u16 kAmount[] = { 'a', 'm', 'o', 'u', 'n', 't', 0 };
static const u16 kName[] = { 'n', 'a', 'm', 'e', 0 };
static const u16 kLiquidate[] = { 'l', 'i', 'q', 'u', 'i', 'd', 'a', 't', 'e', 0 };
static const u16 kDlrSgn[] = { '$', 0 };
static const u16 k1000s[] = { '1', '0', '0', '0', 's', 0 };
static const u16 k100s[] = { '1', '0', '0', 's', 0 };
static const u16 kColon[] = { ':', 0 };
static const u16 kComma[] = { ',', 0 };
static const u16 kLbrack[] = { '<', 0 };
static const u16 kRbrack[] = { '>', 0 };
static const u16 kButtonSymbol[] = { 'b', 0 };
static const u16 kNewLine[] = { '\\', 'n', 0 };
static const u16 kAButtNGC[] = { 'X', 0 };
static const u16 kBButtNGC[] = { 'O', 0 };
static const u16 kXButtNGC[] = { 'T', 'r', 'i', 0 };
static const u16 kYButtNGC[] = { 'S', 'q', 'r', 0 };
static const u16 kLButtNGC[] = { 'L', '1', 0 };
static const u16 kRButtNGC[] = { 'R', '1', 0 };
static const u16 kZButtNGC[] = { 'L', '2', 'R', '2', 0 };
static const u16 kLanalogButtNGC[] = { 'L', 'a', 'n', 'a', 'l', 'o', 'g', 0 };
static const u16 kRanalogButtNGC[] = { 'R', 'a', 'n', 'a', 'l', 'o', 'g', 0 };
static const u16 kSelectButtNGC[] = { 'S', 'e', 'l', 'e', 'c', 't', 0 };
static const u16 kStartButtNGC[] = { 'S', 't', 'a', 'r', 't', 0 };
static const u16 kWallButtonButtNGC[] = { 'W', 'a', 'l', 'l', 'B', 'u', 't', 't', 'o', 'n', 0 };
static const u16 kCenterCursorButtonButtNGC[] = { 'C', 'e', 'n', 't', 'e', 'r', 'C', 'u', 'r', 's', 'o', 'r', 'B', 'u', 't', 't', 'o', 'n', 0 };
static const u16 kDpadButtNGC[] = { 'D', 'p', 'a', 'd', 0 };
static const u16 kHungerButtNGC[] = { 'H', 'u', 'n', 'g', 'e', 'r', 0 };
static const u16 kComfortButtNGC[] = { 'C', 'o', 'm', 'f', 'o', 'r', 't', 0 };
static const u16 kHygieneButtNGC[] = { 'H', 'y', 'g', 'i', 'e', 'n', 'e', 0 };
static const u16 kBladderButtNGC[] = { 'B', 'l', 'a', 'd', 'd', 'e', 'r', 0 };
static const u16 kEnergyButtNGC[] = { 'E', 'n', 'e', 'r', 'g', 'y', 0 };
static const u16 kFunButtNGC[] = { 'F', 'u', 'n', 0 };
static const u16 kSocialButtNGC[] = { 'S', 'o', 'c', 'i', 'a', 'l', 0 };
static const u16 kRoomButtNGC[] = { 'R', 'o', 'o', 'm', 0 };
static const u16 kGButtNGC[] = { 'G', 0 };
static const u16 kDButtNGC[] = { 'D', 0 };
static const u16 kIButtNGC[] = { 'I', 0 };
static const u16 ksxButtNGC[] = { 's', 'x', 0 };
static const u16 kdxButtNGC[] = { 'd', 'x', 0 };
static const u16 kDpadUpButtNGC[] = { 'D', 'p', 'a', 'd', '_', 'U', 'P', 0 };
static const u16 kDpadDownButtNGC[] = { 'D', 'p', 'a', 'd', '_', 'D', 'O', 'W', 'N', 0 };
static const u16 kDpadLeftButtNGC[] = { 'D', 'p', 'a', 'd', '_', 'L', 'E', 'F', 'T', 0 };
static const u16 kDpadRightButtNGC[] = { 'D', 'p', 'a', 'd', '_', 'R', 'I', 'G', 'H', 'T', 0 };
static const u16 kThe1TextNGC[] = { 'T', 'h', 'e', '1', 0 };
static const u16 kThe2TextNGC[] = { 'T', 'h', 'e', '2', 0 };
static const u16 kThe3TextNGC[] = { 'T', 'h', 'e', '3', 0 };
static const u16 kButton1NGC[] = { 'B', 'u', 't', 't', 'o', 'n', '1', 0 };
static const u16 kButton2NGC[] = { 'B', 'u', 't', 't', 'o', 'n', '2', 0 };
static const u16 kButton3NGC[] = { 'B', 'u', 't', 't', 'o', 'n', '3', 0 };
static const u16 kR2ButtNGC[] = { 'R', '2', 0 };

void EGlobal::SetupSubstitutionStrings()
{
    _sHoursLookup = kHoursLookup;
    _sHours24Lookup = kHours24Lookup;
    _sMinLookup = kMinLookup;
    _sAM_PMLookup = kAM_PMLookup;
    _sNum = kNum;
    _sAmount = kAmount;
    _sName = kName;
    _sLiquidate = kLiquidate;
    _sDlrSgn = kDlrSgn;
    _s1000s = k1000s;
    _s100s = k100s;
    _sColon = kColon;
    _sComma = kComma;
    _sLbrack = kLbrack;
    _sRbrack = kRbrack;
    _sButtonSymbol = kButtonSymbol;
    _sNewLine = kNewLine;
    _sAButtNGC = kAButtNGC;
    _sBButtNGC = kBButtNGC;
    _sXButtNGC = kXButtNGC;
    _sYButtNGC = kYButtNGC;
    _sLButtNGC = kLButtNGC;
    _sRButtNGC = kRButtNGC;
    _sZButtNGC = kZButtNGC;
    _sLanalogButtNGC = kLanalogButtNGC;
    _sRanalogButtNGC = kRanalogButtNGC;
    _sSelectButtNGC = kSelectButtNGC;
    _sStartButtNGC = kStartButtNGC;
    _sWallButtonButtNGC = kWallButtonButtNGC;
    _sCenterCursorButtonButtNGC = kCenterCursorButtonButtNGC;
    _sDpadButtNGC = kDpadButtNGC;
    _sHungerButtNGC = kHungerButtNGC;
    _sComfortButtNGC = kComfortButtNGC;
    _sHygieneButtNGC = kHygieneButtNGC;
    _sBladderButtNGC = kBladderButtNGC;
    _sEnergyButtNGC = kEnergyButtNGC;
    _sFunButtNGC = kFunButtNGC;
    _sSocialButtNGC = kSocialButtNGC;
    _sRoomButtNGC = kRoomButtNGC;
    _sGButtNGC = kGButtNGC;
    _sDButtNGC = kDButtNGC;
    _sIButtNGC = kIButtNGC;
    _ssxButtNGC = ksxButtNGC;
    _sdxButtNGC = kdxButtNGC;
    _sDpadUpButtNGC = kDpadUpButtNGC;
    _sDpadDownButtNGC = kDpadDownButtNGC;
    _sDpadLeftButtNGC = kDpadLeftButtNGC;
    _sDpadRightButtNGC = kDpadRightButtNGC;
    _sThe1TextNGC = kThe1TextNGC;
    _sThe2TextNGC = kThe2TextNGC;
    _sThe3TextNGC = kThe3TextNGC;
    _sButton1NGC = kButton1NGC;
    _sButton2NGC = kButton2NGC;
    _sButton3NGC = kButton3NGC;
    _sR2ButtNGC = kR2ButtNGC;
}
