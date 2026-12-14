#include "game/simulator/objectdata/ObjectDataFactory.h"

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
