#define EASTRINGC_DEFER_INLINES
#include "AptMembersIndex.h"
#include "AptActionInterpreter.h"
#include "AptXml.h"
#include "_Apt.h"
#include "AptArray.h"
#include "AptString.h"
#undef EASTRINGC_DEFER_INLINES
#include "EAStringC.h"
#include "AptInteger.h"
#include "AptBoolean.h"
#include "Apt.h"
#include "AptNativeFunction.h"

#define APTXMLNODE_CPP APT_SOURCE_DIR "AptObject/AptXmlNode.cpp"

AptXmlNode::AptXmlNode(AptVirtualFunctionTable_Indices type, IAptXmlNode *node) : AptObject(type, 8)
{
    mNode = node;
    field_0x28 = 0;
}

void AptXmlNode::PreDestroy()
{
    mNode = 0;
}

AptXmlNode::~AptXmlNode()
{
    mNode = 0;
    field_0x28 = 0;
}

void AptXmlNode::CleanNativeFunctions()
{
    APT_RELEASE_NATIVE_METHOD(appendChild, APTXMLNODE_CPP, 118)
    APT_RELEASE_NATIVE_METHOD(cloneNode, APTXMLNODE_CPP, 119)
    APT_RELEASE_NATIVE_METHOD(hasChildNodes, APTXMLNODE_CPP, 120)
    APT_RELEASE_NATIVE_METHOD(insertBefore, APTXMLNODE_CPP, 121)
    APT_RELEASE_NATIVE_METHOD(removeNode, APTXMLNODE_CPP, 122)
    APT_RELEASE_NATIVE_METHOD(toString, APTXMLNODE_CPP, 123)
}

int AptXmlNode::objectMemberSet(AptValue *context, const AptNativeString *name, AptValue *value)
{
    if (context->isXmlNode()) {
        AptXmlNode *self = context->c_xmlnode();
        if (name->EqualNoCase("NodeName")) {
            if (value->isString()) {
                EAStringC text;
                value->toString(text);
                if (self->mNode)
                    self->mNode->setNodeName(text.c_str());
            }
        } else if (name->EqualNoCase("NodeValue")) {
            if (value->isString()) {
                EAStringC text;
                value->toString(text);
                if (self->mNode)
                    self->mNode->setNodeValue(text.c_str());
            }
        }
    }
    return 1;
}

#ifdef NON_MATCHING
// 24 of 766 words differ. Before Apt had its own build setting: the game's attributes loop also keeps
// &gpValuesToRelease and AptString::Create's ~4 in saved registers (s7, s6), and that moves
// self from s3 to s2 throughout; everything else is the same. Tried: for, do-while and
// break loops, a local for the node, for the pair's two strings and for the next pair, the
// key made first, and the assignment through mString.
AptValue *AptXmlNode::objectMemberLookup(AptValue *context, const AptNativeString *name) const
{
    const AptMemberName *member = context ? XmlMemberIndex::in_word_set(name->c_str(), name->Size()) : 0;
    AptXmlNode *self = c_xmlnode();
    if (member) {
        switch (member->mCode) {
        case 1:
            APT_NATIVE_METHOD(appendChild, APTXMLNODE_CPP, 0xce)
        case 2: { // attributes
            AptXmlAttributes *attributes = new AptXmlAttributes((AptVirtualFunctionTable_Indices)0x22, self->mNode);
            if (self->mNode) {
                AptXmlAttributePair pair = self->mNode->getFirstAttribute();
                while (pair.mName && pair.mValue) {
                    AptString *value = AptString::Create();
                    value->cpy(pair.mValue);
                    EAStringC key(pair.mName);
                    attributes->Set(&key, value);
                    pair = self->mNode->getNextAttribute();
                }
            }
            if (attributes)
                return attributes;
            return gpUndefinedValue;
        }
        case 3: // childNodes
            if (self->mNode) {
                AptArray *children = new AptArray;
                if (children) {
                    int count = 0;
                    IAptXmlNode *child = self->mNode->getFirstChildNode();
                    while (child) {
                        children->set(count, new AptXmlNode((AptVirtualFunctionTable_Indices)0x20, child));
                    count++;
                        child = self->mNode->getNextChildNode();
                    }
                    return children;
                }
                break;
            }
            return gpUndefinedValue;
        case 4:
            APT_NATIVE_METHOD(cloneNode, APTXMLNODE_CPP, 0x10b)
        case 5: // firstChild
            if (self->mNode) {
                IAptXmlNode *node = self->mNode->firstChild();
                if (node) {
                    AptXmlNode *result = new AptXmlNode((AptVirtualFunctionTable_Indices)0x20, node);
                    if (result->getIsDefined())
                        return result;
                    break;
                }
                return gpUndefinedValue;
            }
            return gpUndefinedValue;
        case 6:
            APT_NATIVE_METHOD(hasChildNodes, APTXMLNODE_CPP, 0x125)
        case 7:
            APT_NATIVE_METHOD(insertBefore, APTXMLNODE_CPP, 0x129)
        case 8: // lastChild
            if (self->mNode) {
                IAptXmlNode *node = self->mNode->lastChild();
                if (node) {
                    AptXmlNode *result = new AptXmlNode((AptVirtualFunctionTable_Indices)0x20, node);
                    if (result->getIsDefined())
                        return result;
                    break;
                }
                return gpUndefinedValue;
            }
            return gpUndefinedValue;
        case 9: // nextSibling
            if (self->mNode) {
                IAptXmlNode *node = self->mNode->nextSibling();
                if (node) {
                    AptXmlNode *result = new AptXmlNode((AptVirtualFunctionTable_Indices)0x20, node);
                    if (result->getIsDefined())
                        return result;
                    break;
                }
                return gpUndefinedValue;
            }
            return gpUndefinedValue;
        case 10: { // nodeName
            AptString *text = AptString::Create();
            text->cpy(StringPool::GetString(0x62)->c_str());
            if (self->mNode) {
                const char *value = self->mNode->nodeName();
                if (value)
                    text->cpy(value);
            }
            return text;
        }
        case 11: // nodeType
            if (self->mNode)
                return AptInteger::Create(self->mNode->nodeType());
            return gpUndefinedValue;
        case 12: { // nodeValue
            AptString *text = AptString::Create();
            text->cpy(StringPool::GetString(0x62)->c_str());
            if (self->mNode) {
                const char *value = self->mNode->nodeValue();
                if (value)
                    text->cpy(value);
            }
            return text;
        }
        case 13: { // parentNode
            AptValue *result = gpUndefinedValue;
            if (self->mNode) {
                IAptXmlNode *node = self->mNode->parentNode();
                if (node) {
                    result = new AptXmlNode((AptVirtualFunctionTable_Indices)0x20, node);
                    if (result->getIsDefined())
                        return result;
                }
            }
            return result;
        }
        case 14: // previousSibling
            if (self->mNode) {
                IAptXmlNode *node = self->mNode->previousSibling();
                if (node) {
                    AptXmlNode *result = new AptXmlNode((AptVirtualFunctionTable_Indices)0x20, node);
                    if (result->getIsDefined())
                        return result;
                    break;
                }
                return gpUndefinedValue;
            }
            return gpUndefinedValue;
        case 15:
            APT_NATIVE_METHOD(removeNode, APTXMLNODE_CPP, 0x1ae)
        case 16:
            APT_NATIVE_METHOD(toString, APTXMLNODE_CPP, 0x1b2)
        }
    }
    return 0;
}
#endif

// The methods that would change the tree do nothing.
AptValue *AptXmlNode::sMethod_appendChild(AptValue *self, int count)
{
    return gpUndefinedValue;
}

AptValue *AptXmlNode::sMethod_cloneNode(AptValue *self, int count)
{
    return gpUndefinedValue;
}

AptValue *AptXmlNode::sMethod_hasChildNodes(AptValue *self, int count)
{
    if (!self->isXmlNode())
        return AptBoolean::Create(false);
    IAptXmlNode *node = self->c_xmlnode()->mNode;
    if (node)
        return AptBoolean::Create(node->hasChildNodes() != 0);
    return AptBoolean::Create(false);
}

AptValue *AptXmlNode::sMethod_insertBefore(AptValue *self, int count)
{
    return gpUndefinedValue;
}

AptValue *AptXmlNode::sMethod_removeNode(AptValue *self, int count)
{
    return gpUndefinedValue;
}

AptValue *AptXmlNode::sMethod_toString(AptValue *value, int count)
{
    if (!value->isXmlNode())
        return gpUndefinedValue;
    AptXmlNode *self = value->c_xmlnode();
    AptString *text = AptString::Create();
    text->cpy(StringPool::GetString(0x62)->c_str());
    if (self->mNode) {
        const char *xml = self->mNode->toString();
        if (xml)
            text->cpy(xml);
    }
    return text;
}
