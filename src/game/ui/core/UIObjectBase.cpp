// UIObjectBase's static helpers. The class is declared in game/statemachine/UIObjectBase.h with
// its virtuals; Wii compiles these in game/ui/core, so they live here.
#include "game/statemachine/UIObjectBase.h"
#include "common/EGlobal.h"
#include "common/StringFunctions.h"
#include "common/eastl.h"
#include "game/AptViewer.h"
#include "game/simulator/utility/StringBuffer2.h"
#include "game/ui/core/UIAUDIO.h"
#include "game/ui/core/UIQDTarget.h"

// Wii: MoneyStringType, how GetMoneyString formats: 0 plain, 1 and 2 as the callers below
// choose. The names are ours.
enum MoneyStringType { MONEY_STRING_0 = 0, MONEY_STRING_1 = 1, MONEY_STRING_2 = 2 };

// Wii: GetMoneyString__FiR17StackString2<256>15MoneyStringType (game/unity).
void GetMoneyString(int amount, StackString2<256> &out, MoneyStringType type); // 0x33EE38
// Wii: UTF8ToUCS2__FPciPUs (game/unity), the text widened into out.
void UTF8ToUCS2(char *text, int length, u16 *out); // 0x3444A8

void UIObjectBase::popAptButtonFilter(u32 id)
{
    _globals.mAptViewer->PopAptButtonFilter(id);
}

void UIObjectBase::removeCmdFromAptButtonFilter(u32 id, int cmd)
{
    _globals.mAptViewer->RemoveCmdFromAptButtonFilter(id, (ECTRL_CMD)cmd);
}

// A filter that lets every command through: Wii adds commands 1 to 0x47, PS2 1 to 0x3A. PS2
// inlines pushAptButtonFilter and addCmdToAptButtonFilter here.
u32 UIObjectBase::pushAptButtonFilterALL(const char *name)
{
    u32 id = _globals.mAptViewer->PushAptButtonFilter(name);
    if (id == 0)
        return 0;
    for (u32 cmd = 1; cmd < 0x3b; cmd++)
        _globals.mAptViewer->AddCmdToAptButtonFilter(id, (ECTRL_CMD)cmd);
    return id;
}

int UIObjectBase::makeNumberString(int number, u16 *out)
{
    if (out == 0)
        return 0;
    char text[32];
    memset(text, 0, sizeof(text));
    int length = Sprintf(text, "%d", number);
    UTF8ToUCS2(text, length, out);
    out[length] = 0;
    return 1;
}

int UIObjectBase::makeMoneyString(int amount, u16 *out, bool a)
{
    if (out == 0)
        return 0;
    StackString2<256> text;
    GetMoneyString(amount, text, a ? MONEY_STRING_1 : MONEY_STRING_0);
    ewcscpy(out, text.c_str());
    return 1;
}

int UIObjectBase::makePetPointString(int amount, u16 *out, bool a)
{
    if (out == 0)
        return 0;
    StackString2<256> text;
    GetMoneyString(amount, text, a ? MONEY_STRING_2 : MONEY_STRING_0);
    ewcscpy(out, text.c_str());
    return 1;
}

void UIObjectBase::doUIQDStringSubstitution(u16 *text)
{
    UIQDTarget::UIQDSubstitutionStrings(text);
}

void UIObjectBase::AptViewer_CallFunction(const char *a, char *b, const char *c, int d, const char *const *e)
{
    _globals.mAptViewer->NewCallFunction2(a, b, c, d, e);
}

u32 UIObjectBase::get_blank_shader_id()
{
    return 0x9f93ff74;
}

int UIObjectBase::play_error_sound()
{
    UIAUDIO::Instance()->PlaySound(0x3804219f);
    return 1;
}
