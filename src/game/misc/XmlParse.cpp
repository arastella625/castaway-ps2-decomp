#include "game/misc/XmlParse.h"

extern const u8 _Xml_BtmDecode[256]; // 0x4B4830  a hex digit's value

// One entity after its '&': #x41, #65, amp, apos, quot, lt or gt. Anything else writes '~' and
// consumes nothing.
const u8 *_XmlContentChar(const u8 *xml, u8 *out)
{
    *out = '~';
    if (*xml == '#') {
        int value;
        if (xml[1] == 'x') {
            for (xml += 2, value = 0; *xml >= '0'; xml++)
                value = (value << 4) | _Xml_BtmDecode[*xml];
            *out = value;
        } else {
            for (xml += 1, value = 0; *xml >= '0' && *xml <= '9'; xml++)
                value = value * 10 + (*xml & 15);
            *out = value;
        }
    } else if (xml[0] == 'a' && xml[1] == 'm' && xml[2] == 'p') {
        *out = '&';
        xml += 3;
    } else if (xml[0] == 'a' && xml[1] == 'p' && xml[2] == 'o' && xml[3] == 's') {
        *out = '\'';
        xml += 4;
    } else if (xml[0] == 'q' && xml[1] == 'u' && xml[2] == 'o' && xml[3] == 't') {
        *out = '"';
        xml += 4;
    } else if (xml[0] == 'l' && xml[1] == 't') {
        *out = '<';
        xml += 2;
    } else if (xml[0] == 'g' && xml[1] == 't') {
        *out = '>';
        xml += 2;
    }
    if (*xml == ';')
        xml++;
    return xml;
}

// The start of an element's text, after its '>'. 0 for an empty element (<a/>).
inline const u8 *_XmlContentFind(const u8 *xml)
{
    if (xml == 0 || *xml != '<')
        return 0;
    while (*xml != 0 && *xml != '>')
        xml++;
    if (*xml != 0)
        xml = (xml[-1] != '/') ? xml + 1 : 0;
    return xml;
}

// The name of the index'th attribute in the element's tag.
const u8 *_XmlAttribFindByIndex(const u8 *xml, int index)
{
    const u8 *attrib = 0;
    if (xml != 0 && *xml == '<') {
        while (*xml != 0 && *xml > ' ')
            xml++;
        for (int i = 0; i <= index; i++) {
            while (*xml != 0 && *xml <= ' ')
                xml++;
            attrib = xml;
            while (*xml != 0 && *xml != '>' && *xml != '=')
                xml++;
            if (*xml != '=') {
                attrib = 0;
                break;
            }
            xml++;
            while (*xml != 0 && *xml <= ' ')
                xml++;
            if (*xml == '"' || *xml == '\'') {
                u8 quote = *xml++;
                while (*xml != 0 && *xml != quote)
                    xml++;
                if (*xml == quote)
                    xml++;
            } else {
                // BUG: an unquoted value is not skipped: this is the white-space loop again.
                while (*xml != 0 && *xml <= ' ')
                    xml++;
            }
        }
    }
    return attrib;
}

// Past one element with all of its children, to the next tag.
const u8 *XmlSkip(const u8 *xml)
{
    if (xml == 0 || *xml != '<')
        return 0;
    int depth;
    if (xml[1] == '?') {
        for (xml += 2; *xml != 0 && *xml != '?' && xml[1] != '>'; xml++)
            ;
        if (*xml != 0)
            xml += 2;
    } else if (xml[0] == '<' && xml[1] == '!') {
        depth = 1;
        for (xml += 1; *xml != 0 && depth > 0; xml++) {
            if (*xml == '>')
                depth--;
            if (*xml == '<')
                depth++;
        }
    } else {
        depth = 1;
        xml++;
        while (depth > 0 && *xml != 0) {
            if (*xml == '<') {
                depth += (xml[1] != '/') ? 1 : -1;
                for (xml += 1; *xml != 0 && *xml != '>'; xml++)
                    ;
                if (xml[-1] == '/')
                    xml--;
                else if (*xml == '>')
                    xml++;
            } else if (*xml == '/' && xml[1] == '>') {
                depth--;
                xml += 2;
            } else {
                xml++;
            }
        }
    }
    while (*xml != 0 && *xml <= ' ')
        xml++;
    if (*xml == 0)
        return 0;
    return xml;
}

// The length with the terminator, or -1 with no such attribute.
int XmlGetAttribValue(const u8 *xml, int index, u8 *buffer, int size)
{
    const u8 *attrib = _XmlAttribFindByIndex(xml, index);
    if (attrib == 0)
        return -1;
    int i;
    for (i = 0; attrib[i] != 0 && attrib[i] != '='; i++)
        ;
    if (attrib[i] != '=')
        return -1;
    i++;
    int last = size - 1;
    while (attrib[i] == ' ' || attrib[i] == '\t')
        i++;
    u8 quote;
    if (attrib[i] == '"' || attrib[i] == '\'')
        quote = attrib[i++];
    else
        quote = 0;
    attrib += i;
    for (i = 0; *attrib != 0 && *attrib != quote && *attrib != '>' && i < last; i++) {
        if (*attrib == '&')
            attrib = _XmlContentChar(attrib + 1, buffer++);
        else
            *buffer++ = *attrib++;
    }
    *buffer = 0;
    return i + 1;
}

// An element's text, without the white space at either end, or the default for an element
// that has none. The length, or -1 for a bad buffer or no text and no default.
int XmlContentGetString(const u8 *xml, u8 *buffer, int size, const u8 *missing)
{
    int length;
    if (buffer == 0 || size < 1)
        return -1;
    const u8 *text = _XmlContentFind(xml);
    if (text != 0) {
        while (*text != 0 && *text <= ' ')
            text++;
        for (length = 1; length < size && *text != 0 && *text != '<'; length++) {
            if (*text == '&')
                text = _XmlContentChar(text + 1, buffer++);
            else
                *buffer++ = *text++;
        }
        while (length > 1 && buffer[-1] <= ' ') {
            length--;
            buffer--;
        }
        *buffer = 0;
    } else if (missing != 0) {
        for (length = 1; length < size && *missing != 0; length++)
            *buffer++ = *missing++;
        *buffer = 0;
    } else {
        length = 0;
    }
    return length - 1;
}

// The first tag inside an element, or 0 if its own end comes first.
const u8 *XmlNextChild(const u8 *xml)
{
    xml++;
    while (*xml != 0 && *xml != '/' && *xml != '<')
        xml++;
    if (*xml == '/')
        return 0;
    if (*xml == '<' && xml[1] == '/')
        return 0;
    return xml;
}

int XmlGetNodeName(const u8 *xml, u8 *buffer, int size)
{
    if (*xml != '<')
        return -1;
    xml++;
    size--;
    int i;
    for (i = 0; xml[i] != 0 && xml[i] != '>' && xml[i] != '/' && xml[i] != ' ' && i < size; i++)
        buffer[i] = xml[i];
    buffer[i] = 0;
    return i + 1;
}

int XmlGetNodeValue(const u8 *xml, u8 *buffer, int size)
{
    int i;
    size--;
    for (i = 0; xml[i] != 0 && xml[i] != '<' && i < size; i++)
        buffer[i] = xml[i];
    buffer[i] = 0;
    return i + 1;
}

int XmlGetAttribName(const u8 *xml, int index, u8 *buffer, int size)
{
    const u8 *attrib = _XmlAttribFindByIndex(xml, index);
    if (attrib == 0)
        return -1;
    size--;
    int i;
    for (i = 0; attrib[i] != 0 && attrib[i] != '=' && i < size; i++)
        buffer[i] = attrib[i];
    buffer[i] = 0;
    return i + 1;
}
