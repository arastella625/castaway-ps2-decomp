#include "game/misc/CDirtyXml.h"
#include "game/misc/XmlParse.h"
#include "common/StringFunctions.h"

extern u8 _DirtyXml_strRetnBuf0[0x80]; // 0x50FE68
extern u8 _DirtyXml_strRetnBuf1[0x80]; // 0x50FEE8

// A node for the text at a place in the document.
inline CDirtyXmlNode *_ParseNode(CDirtyXmlNode *node, const u8 *xml)
{
    int type = 3;
    if (*xml == '<')
        type = 1;
    if (node == 0)
        node = new CDirtyXmlNode;
    node->mType = type;
    node->mText = xml;
    return node;
}

inline int _ParseNumChildNodes(const u8 *xml)
{
    int count = 0;
    const u8 *child = XmlNextChild(xml);
    if (child) {
        count = 1;
        while ((child = XmlSkip(child)) != 0) {
            if (child[0] == '<' && child[1] == '/')
                break;
            count++;
        }
    } else {
        u8 buffer[2];
        if (XmlContentGetString(xml, buffer, 2, (const u8 *)"") > 0)
            count = 1;
    }
    return count;
}

void _ParseChildNodes(CDirtyXmlNode **children, int count, const u8 *xml)
{
    const u8 *child = XmlNextChild(xml);
    if (child) {
        children[0] = _ParseNode(0, child);
        for (int i = 1; i < count; i++) {
            child = XmlSkip(child);
            children[i] = _ParseNode(0, child);
        }
    } else {
        u8 buffer[2];
        if (XmlContentGetString(xml, buffer, 2, (const u8 *)"") > 0) {
            child = (const u8 *)strchr((const char *)xml, '>');
            child++;
            children[0] = _ParseNode(0, child);
        }
    }
}

inline void _ParseLevel(CDirtyXmlNode *node, const u8 *xml)
{
    int count = _ParseNumChildNodes(xml);
    node->mNumChildren = count;
    if (count > 0) {
        node->mChildren = new CDirtyXmlNode *[count];
        _ParseChildNodes(node->mChildren, node->mNumChildren, xml);
    }
}

void _Parse(CDirtyXmlNode *parent, CDirtyXmlNode *node, const u8 *xml);

inline void _ParseInline(CDirtyXmlNode *parent, CDirtyXmlNode *node, const u8 *xml)
{
    node->mParent = parent;
    _ParseLevel(node, xml);
    for (int i = 0; i < node->mNumChildren; i++)
        _Parse(node, node->mChildren[i], node->mChildren[i]->mText);
}

// CDirtyXml::parseXml inlines the first level of this.
void _Parse(CDirtyXmlNode *parent, CDirtyXmlNode *node, const u8 *xml)
{
    _ParseInline(parent, node, xml);
}

IAptXml *CDirtyXmlImpl::createNewAptXml(const char *text)
{
    CDirtyXml *xml = new CDirtyXml;
    if (text && *text)
        xml->parseXml(text);
    else
        xml->mText = 0;
    return xml;
}

inline AptXmlAttributePair CDirtyXmlNode::getNextAttributeInline()
{
    AptXmlAttributePair pair;
    pair.mName = 0;
    pair.mValue = 0;
    if (XmlGetAttribName(mText, mNextAttribute, _DirtyXml_strRetnBuf0, 0x80) > 0) {
        if (XmlGetAttribValue(mText, mNextAttribute, _DirtyXml_strRetnBuf1, 0x80) > 0) {
            pair.mName = (const char *)_DirtyXml_strRetnBuf0;
            pair.mValue = (const char *)_DirtyXml_strRetnBuf1;
            mNextAttribute++;
        }
    }
    return pair;
}

inline IAptXmlNode *CDirtyXmlNode::getNextChildNodeInline()
{
    IAptXmlNode *child = 0;
    if (mNextChild < mNumChildren)
        child = mChildren[mNextChild++];
    return child;
}

inline IAptXmlNode *CDirtyXmlNode::firstChildInline()
{
    IAptXmlNode *child = 0;
    if (mNumChildren > 0)
        child = mChildren[0];
    return child;
}

inline IAptXmlNode *CDirtyXmlNode::lastChildInline()
{
    IAptXmlNode *child = 0;
    if (mNumChildren > 0)
        child = mChildren[mNumChildren - 1];
    return child;
}

inline IAptXmlNode *CDirtyXmlNode::nextSiblingInline()
{
    IAptXmlNode *sibling = 0;
    if (mParent) {
        for (int i = 0; i < mParent->mNumChildren - 1; i++) {
            if (mParent->mChildren[i] == this)
                sibling = mParent->mChildren[i + 1];
        }
    }
    return sibling;
}

inline IAptXmlNode *CDirtyXmlNode::previousSiblingInline()
{
    IAptXmlNode *sibling = 0;
    if (mParent) {
        for (int i = 1; i < mParent->mNumChildren; i++) {
            if (mParent->mChildren[i] == this)
                sibling = mParent->mChildren[i - 1];
        }
    }
    return sibling;
}

inline const char *CDirtyXmlNode::nodeNameInline()
{
    const char *name = 0;
    if (mType == 1) {
        if (XmlGetNodeName(mText, _DirtyXml_strRetnBuf0, 0x80) > 0)
            name = (const char *)_DirtyXml_strRetnBuf0;
    }
    return name;
}

inline const char *CDirtyXmlNode::nodeValueInline()
{
    const char *value = 0;
    if (mType == 3) {
        if (XmlGetNodeValue(mText, _DirtyXml_strRetnBuf0, 0x80) > 0)
            value = (const char *)_DirtyXml_strRetnBuf0;
    }
    return value;
}

// A node: everything that would change the document does nothing.
IAptXmlNode *CDirtyXmlNode::appendChild(IAptXmlNode *node)
{
}

AptXmlAttributePair CDirtyXmlNode::getFirstAttribute()
{
    mNextAttribute = 0;
    return getNextAttribute();
}

AptXmlAttributePair CDirtyXmlNode::getNextAttribute()
{
    return getNextAttributeInline();
}

void CDirtyXmlNode::setAttribute(const char *name, const char *value)
{
}

IAptXmlNode *CDirtyXmlNode::getFirstChildNode()
{
    mNextChild = 0;
    return getNextChildNode();
}

IAptXmlNode *CDirtyXmlNode::getNextChildNode()
{
    return getNextChildNodeInline();
}

IAptXmlNode *CDirtyXmlNode::cloneNode(int deep)
{
}

IAptXmlNode *CDirtyXmlNode::firstChild()
{
    return firstChildInline();
}

int CDirtyXmlNode::hasChildNodes()
{
    return mNumChildren > 0;
}

void CDirtyXmlNode::insertBefore(IAptXmlNode *node, IAptXmlNode *before)
{
}

IAptXmlNode *CDirtyXmlNode::lastChild()
{
    return lastChildInline();
}

IAptXmlNode *CDirtyXmlNode::nextSibling()
{
    return nextSiblingInline();
}

const char *CDirtyXmlNode::nodeName()
{
    return nodeNameInline();
}

void CDirtyXmlNode::setNodeName(const char *name)
{
}

int CDirtyXmlNode::nodeType()
{
    return mType;
}

const char *CDirtyXmlNode::nodeValue()
{
    return nodeValueInline();
}

void CDirtyXmlNode::setNodeValue(const char *value)
{
}

IAptXmlNode *CDirtyXmlNode::parentNode()
{
    return mParent;
}

IAptXmlNode *CDirtyXmlNode::previousSibling()
{
    return previousSiblingInline();
}

void CDirtyXmlNode::removeNode()
{
}

const char *CDirtyXmlNode::toString()
{
    return 0;
}

// The document: the node's bodies again, for IAptXml's slots.
CDirtyXml::~CDirtyXml()
{
    delete[] (u8 *)mText;
}

IAptXmlNode *CDirtyXml::appendChild(IAptXmlNode *node)
{
}

AptXmlAttributePair CDirtyXml::getFirstAttribute()
{
    mNextAttribute = 0;
    return getNextAttribute();
}

AptXmlAttributePair CDirtyXml::getNextAttribute()
{
    return getNextAttributeInline();
}

void CDirtyXml::setAttribute(const char *name, const char *value)
{
}

IAptXmlNode *CDirtyXml::getFirstChildNode()
{
    mNextChild = 0;
    return getNextChildNode();
}

IAptXmlNode *CDirtyXml::getNextChildNode()
{
    return getNextChildNodeInline();
}

IAptXmlNode *CDirtyXml::cloneNode(int deep)
{
}

IAptXmlNode *CDirtyXml::firstChild()
{
    return firstChildInline();
}

int CDirtyXml::hasChildNodes()
{
    return mNumChildren > 0;
}

void CDirtyXml::insertBefore(IAptXmlNode *node, IAptXmlNode *before)
{
}

IAptXmlNode *CDirtyXml::lastChild()
{
    return lastChildInline();
}

IAptXmlNode *CDirtyXml::nextSibling()
{
    return nextSiblingInline();
}

const char *CDirtyXml::nodeName()
{
    return nodeNameInline();
}

void CDirtyXml::setNodeName(const char *name)
{
}

int CDirtyXml::nodeType()
{
    return mType;
}

const char *CDirtyXml::nodeValue()
{
    return nodeValueInline();
}

void CDirtyXml::setNodeValue(const char *value)
{
}

IAptXmlNode *CDirtyXml::parentNode()
{
    return mParent;
}

IAptXmlNode *CDirtyXml::previousSibling()
{
    return previousSiblingInline();
}

void CDirtyXml::removeNode()
{
}

const char *CDirtyXml::toString()
{
    return 0;
}

const char *CDirtyXml::contentType()
{
    return 0;
}

void CDirtyXml::setContentType(const char *type)
{
}

IAptXmlNode *CDirtyXml::createElement(const char *name)
{
    return 0;
}

IAptXmlNode *CDirtyXml::createTextNode(const char *text)
{
    return 0;
}

const char *CDirtyXml::docTypeDecl()
{
    return 0;
}

void CDirtyXml::setDocTypeDecl(const char *decl)
{
}

int CDirtyXml::getBytesTotal()
{
    return 0;
}

int CDirtyXml::getBytesLoaded()
{
    return 0;
}

void CDirtyXml::setIgnoreWhite(int ignore)
{
}

int CDirtyXml::isIgnoreWhite()
{
    return 1;
}

void CDirtyXml::load(const char *url)
{
}

int CDirtyXml::isLoaded()
{
    return 1;
}

void CDirtyXml::parseXml(const char *text)
{
    mText = new u8[strlen(text) + 1];
    strcpy((char *)mText, text);
    mChildren = new CDirtyXmlNode *[1];
    mChildren[0] = _ParseNode(0, mText);
    mNumChildren = 1;
    _ParseInline(this, mChildren[0], mText);
}

void CDirtyXml::send(const char *url)
{
}

void CDirtyXml::sendAndLoad(const char *url, IAptXml *target)
{
}

int CDirtyXml::status()
{
    return 1;
}
