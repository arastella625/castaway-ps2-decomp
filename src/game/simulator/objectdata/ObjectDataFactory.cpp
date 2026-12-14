#include "game/simulator/objectdata/ObjectDataFactory.h"
#include "game/simulator/core2/ObjFnTable.h"
#include "game/simulator/objectdata/TreeTableQuickData.h"

// Database 4, IFF 2, quick data 1, for each of the four kinds in the game's order.

int ObjectDataFactoryDatabase<ITreeTable>::GetDataSourceType() const
{
    return 4;
}

int ObjectDataFactoryIFF<ITreeTable>::GetDataSourceType() const
{
    return 2;
}

int ObjectDataFactoryQuickData<ITreeTable>::GetDataSourceType() const
{
    return 1;
}

int ObjectDataFactoryDatabase<ObjFnTable>::GetDataSourceType() const
{
    return 4;
}

int ObjectDataFactoryIFF<ObjFnTable>::GetDataSourceType() const
{
    return 2;
}

int ObjectDataFactoryQuickData<ObjFnTable>::GetDataSourceType() const
{
    return 1;
}

int ObjectDataFactoryDatabase<FloatConstants>::GetDataSourceType() const
{
    return 4;
}

int ObjectDataFactoryIFF<FloatConstants>::GetDataSourceType() const
{
    return 2;
}

int ObjectDataFactoryQuickData<FloatConstants>::GetDataSourceType() const
{
    return 1;
}

int ObjectDataFactoryDatabase<StringSet>::GetDataSourceType() const
{
    return 4;
}

int ObjectDataFactoryIFF<StringSet>::GetDataSourceType() const
{
    return 2;
}

int ObjectDataFactoryQuickData<StringSet>::GetDataSourceType() const
{
    return 1;
}

// The makers themselves, vtable slot 0, in the game's order (Wii objectdatafactory.cpp). Only
// quick data is built on PS2: the IFF and database makers return 0.

StringSet *ObjectDataFactoryQuickData<StringSet>::operator()() const
{
    return QuickStringSet::CreateInstance();
}

StringSet *ObjectDataFactoryIFF<StringSet>::operator()() const
{
    return 0;
}

StringSet *ObjectDataFactoryDatabase<StringSet>::operator()() const
{
    return 0;
}

ObjFnTable *ObjectDataFactoryQuickData<ObjFnTable>::operator()() const
{
    return ObjFnTableQuickData::CreateInstance();
}

ObjFnTable *ObjectDataFactoryIFF<ObjFnTable>::operator()() const
{
    return 0;
}

ObjFnTable *ObjectDataFactoryDatabase<ObjFnTable>::operator()() const
{
    return 0;
}

FloatConstants *ObjectDataFactoryQuickData<FloatConstants>::operator()() const
{
    return FloatConstantsQuickData::CreateInstance();
}

FloatConstants *ObjectDataFactoryIFF<FloatConstants>::operator()() const
{
    return 0;
}

FloatConstants *ObjectDataFactoryDatabase<FloatConstants>::operator()() const
{
    return 0;
}

// TreeTableQuickData is not yet declared as an ITreeTable here, so the pointer is cast; the
// game does not test new's result before the constructor (the Wii does).
ITreeTable *ObjectDataFactoryQuickData<ITreeTable>::operator()() const
{
    return (ITreeTable *)new TreeTableQuickData;
}

ITreeTable *ObjectDataFactoryIFF<ITreeTable>::operator()() const
{
    return 0;
}

ITreeTable *ObjectDataFactoryDatabase<ITreeTable>::operator()() const
{
    return 0;
}
