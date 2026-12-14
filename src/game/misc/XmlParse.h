#ifndef GAME_MISC_XMLPARSE_H
#define GAME_MISC_XMLPARSE_H

#include "common/types.h"

// The small XML reader under CDirtyXml. It is C on both builds (the Wii's names have no
// mangling); the two helpers with mangled names are declared in XmlParse.cpp. Nothing is
// allocated: every function walks the text. "index" counts an element's attributes from 0.
extern "C" {
const u8 *XmlNextChild(const u8 *xml);                                           // 0x19D900
const u8 *XmlSkip(const u8 *xml);                                                // 0x19AE38
int XmlGetNodeName(const u8 *xml, u8 *buffer, int size);                         // 0x19D980
int XmlGetNodeValue(const u8 *xml, u8 *buffer, int size);                        // 0x19DA00
int XmlGetAttribName(const u8 *xml, int index, u8 *buffer, int size);            // 0x19DA60
int XmlGetAttribValue(const u8 *xml, int index, u8 *buffer, int size);           // 0x19B000
int XmlContentGetString(const u8 *xml, u8 *buffer, int size, const u8 *missing); // 0x19B190
}

#endif
