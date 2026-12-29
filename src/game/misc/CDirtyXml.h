#ifndef GAME_MISC_CDIRTYXML_H
#define GAME_MISC_CDIRTYXML_H

#pragma interface

#include "common/types.h"
#include "AptValueGCAllocator.h"

// The XML documents the Flash player's scripts see. The IApt classes are the player's
// interfaces; the CDirtyXml ones, the game's, are a thin layer over XmlParse.h. Names from the
// Wii's vtables, whose slots are in the same order.
struct AptXmlAttributePair {
    const char *mName;  // 0x0
    const char *mValue; // 0x4

    AptXmlAttributePair() : mName(0), mValue(0) {}
};

// PS2 vtable 0x4B4930. No fields, so the vptr is the first word.
class IAptXmlNode {
public:
    virtual ~IAptXmlNode() {} // 0x19E398
    virtual IAptXmlNode *appendChild(IAptXmlNode *node) = 0;
    virtual AptXmlAttributePair getFirstAttribute() = 0;
    virtual AptXmlAttributePair getNextAttribute() = 0;
    virtual void setAttribute(const char *name, const char *value) = 0;
    virtual IAptXmlNode *getFirstChildNode() = 0;
    virtual IAptXmlNode *getNextChildNode() = 0;
    virtual IAptXmlNode *cloneNode(int deep) = 0;
    virtual IAptXmlNode *firstChild() = 0;
    virtual int hasChildNodes() = 0;
    virtual void insertBefore(IAptXmlNode *node, IAptXmlNode *before) = 0;
    virtual IAptXmlNode *lastChild() = 0;
    virtual IAptXmlNode *nextSibling() = 0;
    virtual const char *nodeName() = 0;
    virtual void setNodeName(const char *name) = 0;
    virtual int nodeType() = 0;
    virtual const char *nodeValue() = 0;
    virtual void setNodeValue(const char *value) = 0;
    virtual IAptXmlNode *parentNode() = 0;
    virtual IAptXmlNode *previousSibling() = 0;
    virtual void removeNode() = 0;
    virtual const char *toString() = 0;
};

class IAptXml : public IAptXmlNode {
public:
    virtual ~IAptXml() {}
    virtual const char *contentType() = 0;
    virtual void setContentType(const char *type) = 0;
    virtual IAptXmlNode *createElement(const char *name) = 0;
    virtual IAptXmlNode *createTextNode(const char *text) = 0;
    virtual const char *docTypeDecl() = 0;
    virtual void setDocTypeDecl(const char *decl) = 0;
    virtual int getBytesTotal() = 0;
    virtual int getBytesLoaded() = 0;
    virtual void setIgnoreWhite(int ignore) = 0;
    virtual int isIgnoreWhite() = 0;
    virtual void load(const char *url) = 0;
    virtual int isLoaded() = 0;
    virtual void parseXml(const char *text) = 0;
    virtual void send(const char *url) = 0;
    virtual void sendAndLoad(const char *url, IAptXml *target) = 0;
    virtual int status() = 0;
};

// One element or text of the document. PS2 vtable 0x4B4168.
class CDirtyXmlNode : public IAptXmlNode {
public:
    const u8 *mText;           // 0x04  where it starts in the document
    int mType;                 // 0x08  1 an element, 3 text
    CDirtyXmlNode *mParent;    // 0x0c
    int mNumChildren;          // 0x10
    int mNextChild;            // 0x14  getNextChildNode's place
    int mNextAttribute;        // 0x18  getNextAttribute's place
    CDirtyXmlNode **mChildren; // 0x1c

    CDirtyXmlNode() {}
    // Inline: CDirtyXml's destructor has this body too. The copy is 0x19D048.
    virtual ~CDirtyXmlNode()
    {
        if (mNumChildren > 0) {
            for (int i = 0; i < mNumChildren; i++)
                delete mChildren[i];
            delete[] mChildren;
        }
    }
    virtual IAptXmlNode *appendChild(IAptXmlNode *node); // 0x19D118
    virtual AptXmlAttributePair getFirstAttribute(); // 0x19D120
    virtual AptXmlAttributePair getNextAttribute(); // 0x19D160
    virtual void setAttribute(const char *name, const char *value); // 0x19D210
    virtual IAptXmlNode *getFirstChildNode(); // 0x19D218
    virtual IAptXmlNode *getNextChildNode(); // 0x19D248
    virtual IAptXmlNode *cloneNode(int deep); // 0x19D280
    virtual IAptXmlNode *firstChild(); // 0x19D288
    virtual int hasChildNodes(); // 0x19D2A8
    virtual void insertBefore(IAptXmlNode *node, IAptXmlNode *before); // 0x19D2B8
    virtual IAptXmlNode *lastChild(); // 0x19D2C0
    virtual IAptXmlNode *nextSibling(); // 0x19D2E8
    virtual const char *nodeName(); // 0x19D328
    virtual void setNodeName(const char *name); // 0x19D380
    virtual int nodeType(); // 0x19D388
    virtual const char *nodeValue(); // 0x19D390
    virtual void setNodeValue(const char *value); // 0x19D3E8
    virtual IAptXmlNode *parentNode(); // 0x19D3F0
    virtual IAptXmlNode *previousSibling(); // 0x19D3F8
    virtual void removeNode(); // 0x19D440
    virtual const char *toString(); // 0x19D448

    // The bodies that are more than a return, which CDirtyXml's overrides inline.
    AptXmlAttributePair getNextAttributeInline();
    IAptXmlNode *getNextChildNodeInline();
    IAptXmlNode *firstChildInline();
    IAptXmlNode *lastChildInline();
    IAptXmlNode *nextSiblingInline();
    const char *nodeNameInline();
    const char *nodeValueInline();
    IAptXmlNode *previousSiblingInline();
};

// The document: its own root node, and the player's IAptXml at +0x20. PS2 vtables 0x4B40A8 and
// 0x4B3F68 (the second, with -0x20 in each slot).
class CDirtyXml : public CDirtyXmlNode, public IAptXml {
public:
    CDirtyXml() {}
    virtual ~CDirtyXml(); // 0x19D788
    virtual IAptXmlNode *appendChild(IAptXmlNode *node); // 0x19D450
    virtual AptXmlAttributePair getFirstAttribute(); // 0x19D458
    virtual AptXmlAttributePair getNextAttribute(); // 0x19D498
    virtual void setAttribute(const char *name, const char *value); // 0x19D548
    virtual IAptXmlNode *getFirstChildNode(); // 0x19D550
    virtual IAptXmlNode *getNextChildNode(); // 0x19D580
    virtual IAptXmlNode *cloneNode(int deep); // 0x19D5B8
    virtual IAptXmlNode *firstChild(); // 0x19D5C0
    virtual int hasChildNodes(); // 0x19D5E0
    virtual void insertBefore(IAptXmlNode *node, IAptXmlNode *before); // 0x19D5F0
    virtual IAptXmlNode *lastChild(); // 0x19D5F8
    virtual IAptXmlNode *nextSibling(); // 0x19D620
    virtual const char *nodeName(); // 0x19D660
    virtual void setNodeName(const char *name); // 0x19D6B8
    virtual int nodeType(); // 0x19D6C0
    virtual const char *nodeValue(); // 0x19D6C8
    virtual void setNodeValue(const char *value); // 0x19D720
    virtual IAptXmlNode *parentNode(); // 0x19D728
    virtual IAptXmlNode *previousSibling(); // 0x19D730
    virtual void removeNode(); // 0x19D778
    virtual const char *toString(); // 0x19D780
    virtual const char *contentType(); // 0x19D888
    virtual void setContentType(const char *type); // 0x19D890
    virtual IAptXmlNode *createElement(const char *name); // 0x19D898
    virtual IAptXmlNode *createTextNode(const char *text); // 0x19D8A0
    virtual const char *docTypeDecl(); // 0x19D8A8
    virtual void setDocTypeDecl(const char *decl); // 0x19D8B0
    virtual int getBytesTotal(); // 0x19D8B8
    virtual int getBytesLoaded(); // 0x19D8C0
    virtual void setIgnoreWhite(int ignore); // 0x19D8C8
    virtual int isIgnoreWhite(); // 0x19D8D0
    virtual void load(const char *url); // 0x19D8D8
    virtual int isLoaded(); // 0x19D8E0
    virtual void parseXml(const char *text); // 0x19A940
    virtual void send(const char *url); // 0x19D8E8
    virtual void sendAndLoad(const char *url, IAptXml *target); // 0x19D8F0
    virtual int status(); // 0x19D8F8
};

// Wii: IAptXmlImpl, the game's XML parser behind Apt's XML object.
class IAptXmlImpl {
public:
    static void *operator new(unsigned int size) { return gpNonGCPoolManager->Allocate(size); }

    virtual IAptXml *createNewAptXml(const char *text) = 0;
};

// Makes the player's documents. PS2 vtable 0x4B4228.
class CDirtyXmlImpl : public IAptXmlImpl {
public:
    virtual IAptXml *createNewAptXml(const char *text); // 0x19CFC0
};

#endif
