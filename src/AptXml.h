#ifndef APTXML_H
#define APTXML_H

#pragma interface

#include "AptObject.h"
#include "game/misc/CDirtyXml.h"

// Wii: AptXmlNode (type 0x20), a script's XMLNode: a wrapper around one of the game's nodes.
// The node belongs to its document.
class AptXmlNode : public AptObject {
public:
    IAptXmlNode *mNode; // 0x24
    int field_0x28;     // 0x28: only ever set to 0

    AptXmlNode(AptVirtualFunctionTable_Indices type, IAptXmlNode *node); // 0x3B1D40
    virtual ~AptXmlNode(); // 0x3B1DC8

    virtual AptValue *objectMemberLookup(AptValue *context, const AptNativeString *name) const; // 0x3B2188
    virtual int objectMemberSet(AptValue *context, const AptNativeString *name, AptValue *value); // 0x3B1FB0
    virtual void PreDestroy(); // 0x3B1DC0

    static void CleanNativeFunctions(); // 0x3B1E40

    static AptValue *sMethod_appendChild(AptValue *self, int count);   // 0x3B2D80
    static AptValue *sMethod_cloneNode(AptValue *self, int count);     // 0x3B2D90
    static AptValue *sMethod_hasChildNodes(AptValue *self, int count); // 0x3B2DA0
    static AptValue *sMethod_insertBefore(AptValue *self, int count);  // 0x3B2F70
    static AptValue *sMethod_removeNode(AptValue *self, int count);    // 0x3B2F80
    static AptValue *sMethod_toString(AptValue *self, int count);      // 0x3B2F90

    static AptValue *psMethod_appendChild;   // 0x49F604
    static AptValue *psMethod_cloneNode;     // 0x49F608
    static AptValue *psMethod_hasChildNodes; // 0x49F60C
    static AptValue *psMethod_insertBefore;  // 0x49F610
    static AptValue *psMethod_removeNode;    // 0x49F614
    static AptValue *psMethod_toString;      // 0x49F618
};

// Wii: AptXml (type 0x21), a script's XML: a document, which it owns, and that document's root.
class AptXml : public AptXmlNode {
public:
    AptXml(AptValue *text); // 0x3B1030
    virtual ~AptXml();      // 0x3B0EC8

    virtual AptValue *objectMemberLookup(AptValue *context, const AptNativeString *name) const; // 0x3B1168
    virtual void PreDestroy(); // 0x3B1120

    static void CleanNativeFunctions(); // 0x3B0F28

    static AptValue *sMethod_getBytesTotal(AptValue *self, int count);  // 0x3B1928
    static AptValue *sMethod_getBytesLoaded(AptValue *self, int count); // 0x3B1A28
    static AptValue *sMethod_load(AptValue *self, int count);           // 0x3B1B28
    static AptValue *sMethod_parseXml(AptValue *self, int count);       // 0x3B1C28

    static AptValue *psMethod_getBytesTotal;  // 0x49F5F4
    static AptValue *psMethod_getBytesLoaded; // 0x49F5F8
    static AptValue *psMethod_load;           // 0x49F5FC
    static AptValue *psMethod_parseXml;       // 0x49F600

    IAptXml *getXml() const { return (IAptXml *)mNode; }
};

// Wii: AptXmlAttributes (type 0x22), what an XMLNode's attributes member returns. Setting a
// member sets the node's attribute; reading one finds the copy the lookup put in the hash.
class AptXmlAttributes : public AptObject {
public:
    IAptXmlNode *mNode; // 0x24

    AptXmlAttributes(AptVirtualFunctionTable_Indices type, IAptXmlNode *node); // 0x3BB160
    virtual ~AptXmlAttributes(); // 0x3BB0F0

    virtual int objectMemberSet(AptValue *context, const AptNativeString *name, AptValue *value); // 0x3BB1E0
    virtual void PreDestroy(); // 0x3BB1D8
};

#endif
