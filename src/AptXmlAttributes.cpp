#include "AptXml.h"
#include "_Apt.h"
#include "AptString.h"

AptXmlAttributes::~AptXmlAttributes()
{
    mNode = 0;
}

AptXmlAttributes::AptXmlAttributes(AptVirtualFunctionTable_Indices type, IAptXmlNode *node) : AptObject(type, 8)
{
    mNode = node;
}

void AptXmlAttributes::PreDestroy()
{
    mNode = 0;
}

int AptXmlAttributes::objectMemberSet(AptValue *context, const AptNativeString *name, AptValue *value)
{
    if (context->isXmlAttributes()) {
        AptXmlAttributes *self = context->c_xmlattributes();
        if (value->isString()) {
            self->mNode->setAttribute(name->c_str(), value->c_string()->GetInternalString()->c_str());
        }
    }
    return 1;
}
