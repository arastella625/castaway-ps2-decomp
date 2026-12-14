#include "game/simulator/objectdata/SmartDataFactory.h"
#include "game/simulator/objectdata/ObjectDataIDInline.h"

int SmartDataFactory::AddRef()
{
    return ++field_0x20;
}

int SmartDataFactory::QueryInterface(u32 id, void **out)
{
    if (out == 0)
        return 0;
    switch (id) {
    case 0xbc37d68:
        AddRef();
        *out = this;
        return 1;
    case 1:
        AddRef();
        *out = this;
        return 1;
    }
    return 0;
}

int SmartDataFactory::Release()
{
    if (--field_0x20 != 0)
        return field_0x20;
    delete this;
    return 0;
}

int SmartDataFactory::GetDataByResFile(u32 kind, u32 resFile, void *result)
{
    return GetData(kind, ObjectDataID(resFile, 0), result);
}

SmartDataFactory::~SmartDataFactory()
{
}
