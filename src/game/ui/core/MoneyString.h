#ifndef GAME_UI_CORE_MONEYSTRING_H
#define GAME_UI_CORE_MONEYSTRING_H

#include "common/types.h"
#include "game/simulator/utility/StringBuffer2.h"

// Wii: MoneyStringType, how GetMoneyString formats: 0 plain, 1 and 2 as UIObjectBase's
// makeMoneyString and makePetPointString choose. The names are ours.
enum MoneyStringType { MONEY_STRING_0 = 0, MONEY_STRING_1 = 1, MONEY_STRING_2 = 2 };

// Wii: GetMoneyString__FiR17StackString2<256>15MoneyStringType (game/unity).
void GetMoneyString(int amount, StackString2<256> &out, MoneyStringType type); // 0x33EE38
// Wii's names, in the same file.
bool SubstituteString(const u16 *text, const u16 *mark, const u16 *value, StackString2<256> &out); // 0x33E870
void GetTimeString(int hours, int minutes, const u16 *unused, StackString2<256> &out);             // 0x33EAB8

#endif
