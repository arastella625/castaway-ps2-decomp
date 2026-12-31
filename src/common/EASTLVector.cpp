#include "common/EASTLVector.h"
#include "common/types.h"

class CasListener;
class cGZSnd;
class ClothingItem;
class cXObject;
class cXPerson;
class cXPortal;
class EInstance;
class EIWallPart;
class EMidLotInstance;
class ENeighborhoodCustomChar;
class EPropItem;
class ERAmbientSound;
class ERShader;
class FamilyImpl;
class InventoryItem;
class ISimInstance;
class KFTRecord;
class Neighbor;
class ObjectDataBehaviorTree;
class ObjectTypeAttrBlock;
class ObjSelector;
class PaneItem;
class PassiveInfluenceItem;
class PenaltyRect;
class RelArray;
class StackElem;
class StateMachine;
class StateMachineState;
class StateMachineStatus;
class WrapperPaneBase;

VECTOR_INSERT(EPropItem *, InlineAllocate, TrivialCopy)
VECTOR_INSERT(CasListener *, InlineAllocate, TrivialCopy)
VECTOR_INSERT(ISimInstance *, InlineAllocate, TrivialCopy)
VECTOR_INSERT(EInstance *, InlineAllocate, TrivialCopy)
VECTOR_INSERT(EMidLotInstance *, InlineAllocate, TrivialCopy)
VECTOR_INSERT(cXPerson *, InlineAllocate, TrivialCopy)
VECTOR_INSERT(cXPortal *, InlineAllocate, TrivialCopy)
VECTOR_INSERT(RelArray *, InlineAllocate, TrivialCopy)
VECTOR_INSERT(StackElem *, InlineAllocate, TrivialCopy)
VECTOR_INSERT(const ERAmbientSound *, InlineAllocate, TrivialCopy)
VECTOR_INSERT(PenaltyRect *, InlineAllocate, TrivialCopy)
VECTOR_INSERT(cGZSnd *, InlineAllocate, TrivialCopy)
VECTOR_INSERT(InventoryItem *, InlineAllocate, TrivialCopy)
VECTOR_INSERT(ClothingItem *, InlineAllocate, TrivialCopy)
VECTOR_INSERT(ObjectTypeAttrBlock *, InlineAllocate, TrivialCopy)
VECTOR_INSERT(ObjSelector *, InlineAllocate, TrivialCopy)
VECTOR_INSERT(StateMachineStatus *, InlineAllocate, TrivialCopy)
VECTOR_INSERT(ENeighborhoodCustomChar *, InlineAllocate, TrivialCopy)
VECTOR_INSERT(ERShader *, InlineAllocate, TrivialCopy)
VECTOR_INSERT(StateMachine *, AlignedAllocate, TrivialCopy)
VECTOR_INSERT(EIWallPart *, AlignedAllocate, TrivialCopy)
VECTOR_INSERT(PaneItem *, AlignedAllocate, TrivialCopy)
VECTOR_INSERT(WrapperPaneBase *, AlignedAllocate, TrivialCopy)
VECTOR_INSERT(PassiveInfluenceItem *, AlignedAllocate, TrivialCopy)
VECTOR_INSERT(ObjectDataBehaviorTree *, AlignedAllocate, TrivialCopy)
VECTOR_INSERT(FamilyImpl *, AlignedAllocate, TrivialCopy)
VECTOR_INSERT(Neighbor *, AlignedAllocate, TrivialCopy)
VECTOR_INSERT(cXObject *, AlignedAllocate, TrivialCopy)
VECTOR_INSERT(StateMachineState *, AlignedAllocate, TrivialCopy)
VECTOR_RESERVE(StackElem *, InlineAllocate, TrivialCopy)
VECTOR_INSERT(KFTRecord *, InlineAllocate, TrivialCopy)
VECTOR_RESERVE(KFTRecord *, InlineAllocate, TrivialCopy)
VECTOR_RESERVE(ERShader *, InlineAllocate, TrivialCopy)
VECTOR_INSERT(int, InlineAllocate, TrivialCopy)
VECTOR_INSERT(s16, InlineAllocate, TrivialCopy)
VECTOR_INSERT(u32, AlignedAllocate, TrivialCopy)
VECTOR_RESERVE(s16, InlineAllocate, TrivialCopy)
VECTOR_RESERVE(u32, InlineAllocate, TrivialCopy)
VECTOR_ASSIGN(u32, AlignedAllocate, TrivialCopy)

// 121 of 171 words differ in each, one size apart: the game keeps the old end in a second
// register where the new elements reach past it. Tried: the fill by value and by reference,
// through generic_iterator, as a counted loop, and advancing the new end in place or not.
// Also EASTL's own order (both branches against the old mpEnd, one mpEnd += n after them):
// 160 words here, and it unmatches the struct copies in EASTLVectorStructs.cpp.
#ifdef NON_MATCHING
VECTOR_INSERT_N(RelArray *, InlineAllocate, TrivialCopy)
VECTOR_INSERT_N(cXObject *, InlineAllocate, TrivialCopy)
VECTOR_INSERT_N(int, InlineAllocate, TrivialCopy)
VECTOR_INSERT_N(u32, InlineAllocate, TrivialCopy)
#endif
