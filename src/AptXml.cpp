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

#define APTXML_CPP APT_SOURCE_DIR "AptObject/AptXml.cpp"

AptXml::~AptXml()
{
}

void AptXml::CleanNativeFunctions()
{
    APT_RELEASE_NATIVE_METHOD(getBytesTotal, APTXML_CPP, 81)
    APT_RELEASE_NATIVE_METHOD(getBytesLoaded, APTXML_CPP, 82)
    APT_RELEASE_NATIVE_METHOD(load, APTXML_CPP, 84)
    APT_RELEASE_NATIVE_METHOD(parseXml, APTXML_CPP, 85)
}

AptXml::AptXml(AptValue *text) : AptXmlNode((AptVirtualFunctionTable_Indices)0x21, 0)
{
    IAptXml *xml;
    if (text->isString())
        xml = gpAptXmlImpl->createNewAptXml(text->c_string()->GetInternalString()->c_str());
    else
        xml = gpAptXmlImpl->createNewAptXml(0);
    if (xml)
        mNode = xml;
}

void AptXml::PreDestroy()
{
    delete mNode;
    mNode = 0;
}

// The document's root answers first, for which the value has to pass for an XMLNode.
AptValue *AptXml::objectMemberLookup(AptValue *context, const AptNativeString *name) const
{
    context->setVtblIndex((AptVirtualFunctionTable_Indices)0x20);
    AptValue *result = AptXmlNode::objectMemberLookup(context, name);
    context->setVtblIndex((AptVirtualFunctionTable_Indices)0x21);
    if (result && result->getIsDefined())
        return result;
    const AptMemberName *member = context ? XmlMemberIndex::in_word_set(name->c_str(), name->Size()) : 0;
    if (member) {
        AptXml *self = c_xml();
        IAptXml *xml = self->getXml();
        switch (member->mCode) {
        case 100: { // contentType
            AptString *text = AptString::Create();
            text->cpy(StringPool::GetString(0x62)->c_str());
            if (self->mNode) {
                const char *value = xml->contentType();
                if (value)
                    text->cpy(value);
            }
            return text;
        }
        case 103: { // docTypeDecl
            AptString *text = AptString::Create();
            text->cpy(StringPool::GetString(0x62)->c_str());
            if (self->mNode) {
                const char *value = xml->docTypeDecl();
                if (value)
                    text->cpy(value);
            }
            return text;
        }
        case 104:
            APT_NATIVE_METHOD(getBytesTotal, APTXML_CPP, 0xf2)
        case 105:
            APT_NATIVE_METHOD(getBytesLoaded, APTXML_CPP, 0xf6)
        case 106: // ignoreWhite
            return AptBoolean::Create(xml->isIgnoreWhite() != 0);
        case 107:
            APT_NATIVE_METHOD(load, APTXML_CPP, 0xfe)
        case 108: // loaded
            return AptBoolean::Create(xml->isLoaded() != 0);
        case 109:
            APT_NATIVE_METHOD(parseXml, APTXML_CPP, 0x108)
        case 112: // status
            return AptInteger::Create(xml->status());
        }
    }
    return 0;
}

AptValue *AptXml::sMethod_getBytesTotal(AptValue *self, int count)
{
    int bytes = 0;
    if (self->isXml()) {
        IAptXml *xml = self->c_xml()->getXml();
        if (xml)
            bytes = xml->getBytesTotal();
    }
    return AptInteger::Create(bytes);
}

AptValue *AptXml::sMethod_getBytesLoaded(AptValue *self, int count)
{
    int bytes = 0;
    if (self->isXml()) {
        IAptXml *xml = self->c_xml()->getXml();
        if (xml)
            bytes = xml->getBytesLoaded();
    }
    return AptInteger::Create(bytes);
}

AptValue *AptXml::sMethod_load(AptValue *self, int count)
{
    if (count < 1)
        return gpUndefinedValue;
    if (self->isXml()) {
        AptValue *value = gAptActionInterpreter.stackAt(0);
        if (value->isString()) {
            EAStringC text;
            value->toString(text);
            IAptXml *xml = self->c_xml()->getXml();
            if (xml)
                xml->load(text.c_str());
        }
    }
    return gpUndefinedValue;
}

AptValue *AptXml::sMethod_parseXml(AptValue *self, int count)
{
    if (count < 1)
        return gpUndefinedValue;
    if (self->isXml()) {
        AptValue *value = gAptActionInterpreter.stackAt(0);
        if (value->isString()) {
            EAStringC text;
            value->toString(text);
            IAptXml *xml = self->c_xml()->getXml();
            if (xml)
                xml->parseXml(text.c_str());
        }
    }
    return gpUndefinedValue;
}
