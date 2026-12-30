#include "common/EASTLVector.h"
#include "game/cas/SimBodyPart.h"
#include "game/Weather.h"
#include "game/interactor/InteractorManager.h"
#include "game/interactor/InteractorVisualizer.h"
#include "game/interactor/WallManipulator.h"
#include "game/interactor/WallPainter.h"
#include "game/level/EResourceManager.h"
#include "game/simulator/core/Family.h"
#include "game/simulator/core/IFFResFile2.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/NghResFile.h"
#include "game/simulator/core/OwnableItem.h"
#include "game/simulator/core/cXObject.h"
#include "game/simulator/core2/PassiveInfluenceTileVector.h"
#include "game/simulator/core2/cXPerson.h"
#include "game/simulator/core2/SpacePartition.h"
#include "engine/resource/ERDataset.h"
#include "engine/resource/ERSocialAnimationSet.h"

// The vectors whose elements are copied one at a time. Each type's size comes from the
// function's own element stride; the types below are known only by name and size.
namespace InteractorModule {
// InvStock, PatternSellCount and FenceSellCount are in Interactor.h.
}
struct TypedMotiveInc {
    int field_0x0, field_0x4, field_0x8, field_0xc;
};
class ConfigReader {
public:
    struct Item {
        int field_0x0, field_0x4;
    };
};

class ERModel;
class ERShader;
class ERTexture;
typedef eastl::pair<u32, ERModel *> ModelPair;
typedef eastl::pair<u32, ERShader *> ShaderPair;
typedef eastl::pair<u32, ERTexture *> TexturePair;
class WeatherManager {
public:
    struct WindyPlantInfo {
        int field_0x0, field_0x4;
    };
};

VECTOR_INSERT(PenaltyRect, AlignedAllocate, ElementCopy)
VECTOR_INSERT(ASTNode, AlignedAllocate, ElementCopy)
VECTOR_INSERT(WeatherManager::WindyPlantInfo, InlineAllocate, ElementCopy)
VECTOR_RESERVE(ModelPair, AlignedAllocate, ElementCopy)
VECTOR_RESERVE(ShaderPair, AlignedAllocate, ElementCopy)
VECTOR_INSERT(ModelPair, AlignedAllocate, ElementCopy)
VECTOR_INSERT(ShaderPair, AlignedAllocate, ElementCopy)
VECTOR_ASSIGN(ModelPair, AlignedAllocate, ElementCopy)
VECTOR_ASSIGN(ShaderPair, AlignedAllocate, ElementCopy)
VECTOR_ASSIGN(TexturePair, AlignedAllocate, ElementCopy)
VECTOR_ASSIGN(InteractorModule::Interactor *, InlineAllocate, TrivialCopy)
VECTOR_ASSIGN(InteractorModule::FenceSellCount, InlineAllocate, ElementCopy)
VECTOR_ASSIGN(RouteGoal, AlignedAllocate, ElementCopy)
VECTOR_INSERT(Sim::ClothingSetIndexInfo, InlineAllocate, ElementCopy)
VECTOR_INSERT(InteractorModule::InvStock, InlineAllocate, ElementCopy)
VECTOR_INSERT(InteractorModule::PatternSellCount, InlineAllocate, ElementCopy)
VECTOR_INSERT(InteractorModule::FenceSellCount, InlineAllocate, ElementCopy)
VECTOR_INSERT(FTilePt, InlineAllocate, ElementCopy)
VECTOR_INSERT(IPoint, InlineAllocate, ElementCopy)
VECTOR_INSERT(Weather::DamageEvent, InlineAllocate, ElementCopy)
VECTOR_INSERT(AnimSetIndex, InlineAllocate, ElementCopy)
VECTOR_INSERT(ConfigReader::Item, InlineAllocate, ElementCopy)
VECTOR_INSERT(TilePt, AlignedAllocate, ElementCopy)
VECTOR_INSERT(InteractorModule::InteractorInputManager::CommandMapping, InlineAllocate, ElementCopy)
VECTOR_INSERT(MotiveInc, InlineAllocate, ElementCopy)
VECTOR_INSERT(ObjectRecord, InlineAllocate, ElementCopy)
VECTOR_INSERT(EResourceManager::ResourceIndexRecord, InlineAllocate, ElementCopy)
VECTOR_INSERT(TypedMotiveInc, AlignedAllocate, ElementCopy)
VECTOR_INSERT(RouteGoal, AlignedAllocate, ElementCopy)
VECTOR_INSERT(ObjectSlot, InlineAllocate, ElementCopy)
VECTOR_INSERT(SpriteSlot, InlineAllocate, ElementCopy)
VECTOR_INSERT(cSimulator::ListenPacket, InlineAllocate, ElementCopy)
VECTOR_INSERT(RoutingSlot, InlineAllocate, ElementCopy)
VECTOR_INSERT(SlotDescriptor, InlineAllocate, ElementCopy)
VECTOR_INSERT_N(SlotDescriptor, InlineAllocate, ElementCopy)
VECTOR_INSERT(FamilyMember, AlignedAllocate, ElementCopy)
VECTOR_INSERT_N(FamilyMember, AlignedAllocate, ElementCopy)
VECTOR_INSERT(IFFResNode, AlignedAllocate, ElementCopy)
VECTOR_ASSIGN(IFFResNode, AlignedAllocate, ElementCopy)
VECTOR_INSERT(IFFResList, InlineAllocate, ElementCopy)
VECTOR_INSERT_N(IFFResList, InlineAllocate, ElementCopy)
VECTOR_INSERT(OwnableItem::OwnerInfo, InlineAllocate, ElementCopy)
VECTOR_INSERT(ERDataset::ResourceInfo, AlignedAllocate, ElementCopy)
VECTOR_INSERT(NghResFile::RegistryNode, InlineAllocate, ElementCopy)

VECTOR_RESERVE(InteractorModule::InvStock, InlineAllocate, ElementCopy)
VECTOR_RESERVE(InteractorModule::FenceSellCount, InlineAllocate, ElementCopy)
VECTOR_RESERVE(InteractorModule::PatternSellCount, InlineAllocate, ElementCopy)
VECTOR_RESERVE(InteractorModule::InteractorManager::ActiveInteractor, InlineAllocate, ElementCopy)
VECTOR_RESERVE(InteractorModule::InteractorManager::PendingInteractor, InlineAllocate, ElementCopy)
VECTOR_RESERVE(InteractorModule::InteractorInfo, InlineAllocate, ElementCopy)

VECTOR_INSERT_N(InteractorModule::InteractorManager::ActiveInteractor, InlineAllocate, ElementCopy)
VECTOR_INSERT_N(InteractorModule::InteractorManager::PendingInteractor, InlineAllocate, ElementCopy)
VECTOR_INSERT_N(FTilePt, InlineAllocate, ElementCopy)

VECTOR_ASSIGN(EOrderTableData, AlignedAllocate, ElementCopy)

// 12-byte elements. The divide-by-12 constant the game loads before the old block is freed
// comes from EASTL's DoFree(mpBegin, mpCapacity - mpBegin): its unused size argument is
// computed ahead of the pointer test, and the old size reuses the constant after the call.
VECTOR_RESERVE(InteractorModule::InteractorInputManager::CommandMapping, InlineAllocate, ElementCopy)
VECTOR_RESERVE(MotiveInc, InlineAllocate, ElementCopy)
VECTOR_RESERVE(EResourceManager::ResourceIndexRecord, InlineAllocate, ElementCopy)
VECTOR_RESERVE(ERDataset::ResourceInfo, AlignedAllocate, ElementCopy)
#ifdef NON_MATCHING

// 33 of 367 words differ (355 in line): the game keeps the address of the copied value's name in
// a register, and this works it out twice.
VECTOR_INSERT_N(IFFResNode, AlignedAllocate, ElementCopy)

// 18 of 247 words differ: the game copies the value's extents through a pointer.
VECTOR_INSERT_N(InteractorModule::InteractorInfo, InlineAllocate, ElementCopy)
#endif
