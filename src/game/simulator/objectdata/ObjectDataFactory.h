#ifndef GAME_SIMULATOR_OBJECTDATA_OBJECTDATAFACTORY_H
#define GAME_SIMULATOR_OBJECTDATA_OBJECTDATAFACTORY_H

#include "common/types.h"
#include "game/simulator/core/FloatConstants.h"
#include "game/simulator/utility/StringSet.h"

class ITreeTable;
class ObjFnTable;
class StringSet;

// Wii: the smart-data factory's three makers of one kind of data: from the game database, from
// an IFF file and from quick data. Only the source type is written; the values match the
// GetDataSourceType of the data classes themselves (quick data 1, IFF 2). The names come from
// the vtable pairing tier: a one-instruction body cannot confirm them.
template <class T>
class ObjectDataFactoryDatabase {
public:
    T *operator()() const;              // vtable slot 0
    int GetDataSourceType() const;
};

template <class T>
class ObjectDataFactoryIFF {
public:
    T *operator()() const;              // vtable slot 0
    int GetDataSourceType() const;
};

template <class T>
class ObjectDataFactoryQuickData {
public:
    T *operator()() const;              // vtable slot 0
    int GetDataSourceType() const;
};

#endif
