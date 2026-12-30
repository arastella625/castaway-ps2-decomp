#include "common/EGlobal.h"
#include "game/NewUIStrings.h"
#include "game/simulator/utility/BString2.h"
#include "game/ui/core/MoneyString.h"

// Wii's names: the marks that the string tables' texts hold in square brackets.
extern BString2 _sHoursLookup;   // 0x5253B8
extern BString2 _sHours24Lookup; // 0x5253C0
extern BString2 _sMinLookup;     // 0x5253C8
extern BString2 _sAM_PMLookup;   // 0x5253D0
extern BString2 _s1000s;         // 0x525400
extern BString2 _s100s;          // 0x525408
extern BString2 _sColon;         // 0x525410
extern BString2 _sLbrack;        // 0x525420
extern BString2 _sRbrack;        // 0x525428
extern u16 _floatstrbuff[];      // 0x5294C8  Wii's name

// Copies text to out with the first [mark] replaced by value. Without one, out is the text and the
// answer is false.
bool SubstituteString(const u16 *text, const u16 *mark, const u16 *value, StackString2<256> &out)
{
    StackString2<256> source(text);
    int length = source.length();
    int markLength = ewcslen(mark);
    out.erase();
    u16 left = source.find(_sLbrack.c_str(), 0);
    u16 right = source.find(_sRbrack.c_str(), 0);
    if (left == 0xffff || right == 0xffff) {
        out.erase();
        out.append(source.c_str(), -1);
        return false;
    }
    if (right <= left) {
        out.erase();
        out.append(source.c_str(), -1);
        return false;
    }
    bool done = false;
    u16 inside = right - left - 1;
    do {
        if (inside != 0 && inside == markLength && ewcsncmp(source.AddrAt(left + 1), mark, inside) == 0) {
            if (left != 0)
                out.append(source.c_str(), left);
            out.append(value, -1);
            if (right + 1 < length)
                out.append(source.AddrAt(right + 1), -1);
            done = true;
        } else {
            int next = right + 1;
            left = source.find(_sLbrack.c_str(), next);
            right = source.find(_sRbrack.c_str(), next);
            if (left == 0xffff || right == 0xffff) {
                out.erase();
                out.append(source.c_str(), -1);
                return false;
            }
            if (right <= left) {
                out.erase();
                out.append(source.c_str(), -1);
                return false;
            }
            inside = right - left - 1;
        }
    } while (!done);
    return true;
}

// The third argument is unused on both builds.
void GetTimeString(int hours, int minutes, const u16 *unused, StackString2<256> &out)
{
    StackString2<256> format;
    format = StackString2<256>(_globals.GetNewUIStringInline("time format", 0));
    bool is24Hour = true;
    bool isPM = false;
    if (format.find(_sAM_PMLookup.c_str(), 0) != -1) {
        if (hours >= 12)
            isPM = true;
        hours %= 12;
        if (hours == 0)
            hours = 12;
        is24Hour = false;
    }
    out.erase();
    _floatstrbuff[0] = 0;
    IntToWString(minutes, _floatstrbuff, 0x20, 2);
    SubstituteString(format.c_str(), _sMinLookup.c_str(), _floatstrbuff, out);
    _floatstrbuff[0] = 0;
    if (!is24Hour) {
        IntToWString(hours, _floatstrbuff, 0x20, 0);
        SubstituteString(out.c_str(), _sHoursLookup.c_str(), _floatstrbuff, out);
    } else {
        IntToWString(hours, _floatstrbuff, 0x20, 2);
        SubstituteString(out.c_str(), _sHours24Lookup.c_str(), _floatstrbuff, out);
    }
    _floatstrbuff[0] = 0;
    SubstituteString(out.c_str(), _sColon.c_str(), _globals.GetNewUIStringInline("time seperator", 0), out);
    if (!is24Hour) {
        if (isPM)
            SubstituteString(out.c_str(), _sAM_PMLookup.c_str(), (const u16 *)L"pm", out);
        else
            SubstituteString(out.c_str(), _sAM_PMLookup.c_str(), (const u16 *)L"am", out);
    }
}

#ifdef NON_MATCHING
// 0x33EE38: 178 of 210 words match aligned, and the logic is complete. The six string lookups are
// merged into two copies on both sides, but the game keeps the fifth and the sixth where ours keeps
// the first and the sixth, so only branch targets and the blocks' places differ. Tried: the last case
// without its break, `default` alone, ?: instead of if/else, the result in an ELocString first, and
// the null test as an early return.
// The amount is shown between -999,999 and 999,999, in two parts around the thousands' mark.
void GetMoneyString(int amount, StackString2<256> &out, MoneyStringType type)
{
    bool negative = false;
    if (amount < 0) {
        amount = abs(amount);
        negative = true;
    }
    amount = amount < 0 ? 0 : amount > 999999 ? 999999 : amount;
    const u16 *format;
    switch (type) {
    case MONEY_STRING_1:
    default:
        if (amount < 1000)
            format = _globals.GetNewUIStringInline("money_less_than_1000", 0);
        else
            format = _globals.GetNewUIStringInline("money_greater_than_999", 0);
        break;
    case MONEY_STRING_0:
        if (amount < 1000)
            format = _globals.GetNewUIStringInline("money_less_than_1000_no_symbol", 0);
        else
            format = _globals.GetNewUIStringInline("money_greater_than_999_no_symbol", 0);
        break;
    case MONEY_STRING_2:
        if (amount < 1000)
            format = _globals.GetNewUIStringInline("money_less_than_1000_as_petpoints", 0);
        else
            format = _globals.GetNewUIStringInline("money_greater_than_999_as_petpoints", 0);
        break;
    }
    if (format) {
        int thousands = amount / 1000;
        int rest = amount % 1000;
        _floatstrbuff[0] = 0;
        IntToWString(thousands, _floatstrbuff, 0x20, 0);
        StackString2<256> text;
        text.erase();
        if (negative) {
            u16 minus[0x20];
            CopyCharStrToWString("-", minus, 0x20);
            text.append(minus, -1);
        }
        text.append(format, -1);
        SubstituteString(text.c_str(), _s1000s.c_str(), _floatstrbuff, out);
        _floatstrbuff[0] = 0;
        if (thousands != 0 || rest >= 100)
            IntToWString(rest, _floatstrbuff, 0x20, 3);
        else if (rest >= 10)
            IntToWString(rest, _floatstrbuff, 0x20, 2);
        else
            IntToWString(rest, _floatstrbuff, 0x20, 1);
        SubstituteString(out.c_str(), _s100s.c_str(), _floatstrbuff, out);
        _floatstrbuff[0] = 0;
    }
}
#endif
