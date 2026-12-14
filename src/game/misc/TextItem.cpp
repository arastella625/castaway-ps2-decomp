#include "game/misc/TextItem.h"

void TextItem::Startup()
{
    TextBaseItem::Startup();
    SetStyle(Wrapper::GetDefaultTextStyle());
    SetFontSize(Wrapper::GetDefaultTextFontSize());
}

void MenuItem::Startup()
{
    TextBaseItem::Startup();
    SetStyle(Wrapper::GetDefaultMenuStyle());
    SetFontSize(Wrapper::GetDefaultMenuFontSize());
}

void ButtonItem::Startup()
{
    TextBaseItem::Startup();
    SetStyle(Wrapper::GetDefaultButtonStyle());
    SetFontSize(Wrapper::GetDefaultButtonFontSize());
}
