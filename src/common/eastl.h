#ifndef COMMON_EASTL_H
#define COMMON_EASTL_H

// The parts of EA's standard library that the decompiled code uses. The member names are
// EASTL's; the bodies are written to match the code the game's compiler inlined.
inline void *operator new(unsigned int, void *place)
{
    return place;
}

extern "C" void *memcpy(void *to, const void *from, unsigned int size);

// EASTL's debug array new, 0x3C0748: the name, flags, debug flags, file and line of the caller.
void *operator new[](unsigned int size, const char *name, int flags, unsigned int debugFlags,
                     const char *file, int line);
extern "C" void *memset(void *to, int value, unsigned int size);

namespace eastl {

class allocator {
public:
    allocator(const char *name = 0) {}
    allocator(const allocator &other) {}

    // The game frees through one out-of-line function that takes no size.
    void deallocate(void *block) { delete[] (char *)block; }
    void deallocate(void *block, unsigned int size) { delete[] (char *)block; }
    bool operator==(const allocator &other) const { return true; }
    // Wii: allocate_memory, which calls this with the size, the alignment and an offset.
    void *allocate(unsigned int size, unsigned int alignment, unsigned int offset);
    // EASTL 1.03.00's allocator::allocate(n, flags), inlined where it's used.
    void *allocate(unsigned int size, int flags = 0)
    {
        return ::new ("EASTL", flags, 0, "../../common/EASTL/1.03.00/include/EASTL/allocator.h", 0xd1) char[size];
    }
};

// EASTL 1.03.00's min and max, which return a reference to one of their arguments; PS2 keeps
// the temporaries on the stack (SimInteractor::GetBeamScale).
template <class T>
inline const T &min(const T &a, const T &b)
{
    return (b < a) ? b : a;
}

template <class T>
inline const T &max(const T &a, const T &b)
{
    return (a < b) ? b : a;
}

template <class T, class U>
inline void construct_copy(T *place, const U &value)
{
    new (place) T(value);
}

// EASTL's generic_iterator: a pointer wrapped so the algorithms take it by value.
template <class Iterator>
struct generic_iterator {
    Iterator mIterator;

    generic_iterator(const Iterator &x) : mIterator(x) {}
    Iterator base() const { return mIterator; }
    generic_iterator &operator++()
    {
        ++mIterator;
        return *this;
    }
};

template <class Iterator>
inline bool operator!=(const generic_iterator<Iterator> &a, const generic_iterator<Iterator> &b)
{
    return a.mIterator != b.mIterator;
}

template <class InputIterator, class ForwardIterator>
inline ForwardIterator uninitialized_copy_impl(InputIterator first, InputIterator last, ForwardIterator dest)
{
    ForwardIterator currentDest(dest);
    for (; first != last; ++first, ++currentDest)
        construct_copy(currentDest.base(), *first.base());
    return currentDest;
}

// Wii: uninitialized_copy_ptr<First, Last, Result>, through generic iterators as in EASTL.
template <class First, class Last, class Result>
inline Result uninitialized_copy_ptr(First first, Last last, Result result)
{
    const generic_iterator<Result> i(uninitialized_copy_impl(generic_iterator<First>(first),
                                                             generic_iterator<Last>(last),
                                                             generic_iterator<Result>(result)));
    return i.base();
}

// Out of line in the game (0x19E3C8 for a pane's items).
template <class T, class Count>
T *uninitialized_fill_n_ptr(T *first, Count n, const T &value);

// Shorts copy as raw memory, and the end adds the byte count (EdithVariableSet's copy
// constructor, 0x214EB0, through vector<short>'s).
inline short *uninitialized_copy_ptr(short *first, short *last, short *result)
{
    const unsigned int size = (char *)last - (char *)first;
    return (short *)((char *)memcpy(result, first, size) + size);
}

template <class T>
inline T *copy_backward(T *first, T *last, T *result)
{
    while (last != first)
        *--result = *--last;
    return result;
}

// EASTL 1.03's find (InteractorResourceSet::RemoveShader).
template <class InputIterator, class T>
inline InputIterator find(InputIterator first, InputIterator last, const T &value)
{
    while ((first != last) && !(*first == value))
        ++first;
    return first;
}

template <class InputIterator, class OutputIterator>
inline OutputIterator copy(InputIterator first, InputIterator last, OutputIterator result)
{
    for (; first != last; ++result, ++first)
        *result = *first;
    return result;
}

// Pointers copy as raw memory, through memcpy, even when the length turns out to be zero
// (TreeStack::Reset keeps that call).
template <class T>
inline T **copy(T **first, T **last, T **result)
{
    const unsigned int count = last - first;
    T **const end = (T **)memcpy(result, first, count * sizeof(T *));
    return end + count;
}

// The same for a vector of s16 (ObjectItem's attributes).
inline short *copy(short *first, short *last, short *result)
{
    const unsigned int count = last - first;
    short *const end = (short *)memcpy(result, first, count * sizeof(short));
    return end + count;
}

// And for a vector of u32 (ERAmbientSound::Load's resize).
inline unsigned int *copy(unsigned int *first, unsigned int *last, unsigned int *result)
{
    const unsigned int count = last - first;
    unsigned int *const end = (unsigned int *)memcpy(result, first, count * sizeof(unsigned int));
    return end + count;
}

// And of int (ObjectModule::Init's flags, SAnimator2::DequeueAnimEvent's erase). EASTL's own
// shape: memcpy takes the bytes, the result adds the count, so where the result is unused
// (vector::erase) no shift is left.
inline int *copy(int *first, int *last, int *result)
{
    const unsigned int size = (char *)last - (char *)first;
    return (int *)memcpy(result, first, size) + (last - first);
}

// EASTL's list: push_back (cSoundPlayer's queue, inlined in TryPlaySound), and what PlanManager's
// lists use. The anchor node is the list's first member and the allocator follows it.
struct ListNodeBase {
    ListNodeBase *mpNext; // 0x00
    ListNodeBase *mpPrev; // 0x04

    void insert(ListNodeBase *next)
    {
        // Emits nothing. PlanManager's functions keep every store on its own side of this point
        // and of the end of remove(), which the compiler otherwise moves past them. What did that
        // in the original isn't known; ObjectModule::SetTutorialObject has another case.
        asm volatile("");
        mpNext = next;
        ListNodeBase *node = next->mpPrev;
        mpPrev = node;
        node = next->mpPrev;
        node->mpNext = this;
        next->mpPrev = this;
    }
    // One variable for both neighbours is what matches (PlanManager::Update): a pointer set
    // twice isn't local to the block, so the first scheduling pass leaves the loads in order.
    void remove()
    {
        ListNodeBase *node = mpPrev;
        node->mpNext = mpNext;
        node = mpNext;
        node->mpPrev = mpPrev;
        asm volatile("");
    }
    // Moves the nodes from first up to last in front of this one. The empty asm statements keep the
    // stores in their order, as in insert(); the sort and merge of ScoredInteraction match with these.
    void splice(ListNodeBase *first, ListNodeBase *last)
    {
        last->mpPrev->mpNext = this;
        asm volatile("");
        ListNodeBase *node = first->mpPrev;
        node->mpNext = last;
        node = mpPrev;
        node->mpNext = first;
        ListNodeBase *const temp = mpPrev;
        asm volatile("");
        mpPrev = last->mpPrev;
        asm volatile("");
        node = first->mpPrev;
        last->mpPrev = node;
        first->mpPrev = temp;
    }
};

template <class T>
struct ListNode : public ListNodeBase {
    T mValue; // 0x08
};

// EASTL's list iterator. The user-written copy constructor makes the class BLKmode, so every
// iterator and temporary lives on the stack (PlanManager::GetPlanByGUID).
template <class T, class Pointer, class Reference>
struct ListIterator {
    typedef ListIterator<T, T *, T &> iterator;

    ListNode<T> *mpNode; // 0x00

    ListIterator() : mpNode(0) {}
    ListIterator(const ListNodeBase *node) : mpNode((ListNode<T> *)node) {}
    ListIterator(const iterator &other) : mpNode(other.mpNode) {}

    Reference operator*() const { return mpNode->mValue; }
    ListIterator &operator++()
    {
        mpNode = (ListNode<T> *)mpNode->mpNext;
        return *this;
    }
    ListIterator operator++(int)
    {
        ListIterator temp(*this);
        mpNode = (ListNode<T> *)mpNode->mpNext;
        return temp;
    }
    ListIterator &operator--()
    {
        mpNode = (ListNode<T> *)mpNode->mpPrev;
        return *this;
    }
};

template <class T, class PointerA, class ReferenceA, class PointerB, class ReferenceB>
inline bool operator==(const ListIterator<T, PointerA, ReferenceA> &a,
                       const ListIterator<T, PointerB, ReferenceB> &b)
{
    return a.mpNode == b.mpNode;
}

template <class T, class PointerA, class ReferenceA, class PointerB, class ReferenceB>
inline bool operator!=(const ListIterator<T, PointerA, ReferenceA> &a,
                       const ListIterator<T, PointerB, ReferenceB> &b)
{
    return a.mpNode != b.mpNode;
}

template <class InputIterator>
inline int distance(InputIterator first, InputIterator last)
{
    int n = 0;
    while (first != last) {
        ++first;
        ++n;
    }
    return n;
}

// EASTL's distance hands its arguments on by value, which shows where the iterators' copies are calls
// (cBoxX::Event).
template <class InputIterator>
inline int distance_by_value(InputIterator first, InputIterator last)
{
    return distance(first, last);
}

template <class T, class Allocator>
class list {
public:
    typedef ListIterator<T, T *, T &> iterator;
    typedef ListIterator<T, const T *, const T &> const_iterator;

    ListNodeBase mNode;    // 0x00
    Allocator mAllocator;  // 0x08

    list() {}
    list(const Allocator &allocator) : mNode(), mAllocator(allocator) { DoInit(); }
#ifdef EASTL_COPY_CONSTRUCTORS
    // Behind a macro, because every other file so far has the compiler's own (NamespaceSelector).
    list(const list &other) : mNode(), mAllocator(other.mAllocator)
    {
        DoInit();
        for (const ListNodeBase *node = other.mNode.mpNext; node != &other.mNode; node = node->mpNext)
            push_back(((const ListNode<T> *)node)->mValue);
    }
#endif
    ~list() { DoClear(); }
    list &operator=(const list &other);

    ListNode<T> *DoAllocateNode()
    {
        return (ListNode<T> *)mAllocator.allocate(sizeof(ListNode<T>), 4, 0);
    }
    // The value's destructor first (NamespaceSelector's caches are counted references).
    void DoFreeNode(ListNode<T> *node)
    {
        node->mValue.~T();
        mAllocator.deallocate(node);
    }
    ListNode<T> *DoCreateNode(const T &value)
    {
        ListNode<T> *const node = DoAllocateNode();
        ::new (&node->mValue) T(value);
        return node;
    }
    void DoInsertValue(ListNodeBase *next, const T &value)
    {
        ListNode<T> *const node = DoCreateNode(value);
        ((ListNodeBase *)node)->insert(next);
    }
    void DoErase(ListNodeBase *node)
    {
        node->remove();
        DoFreeNode((ListNode<T> *)node);
    }
    void push_back(const T &value) { DoInsertValue(&mNode, value); }
    void pop_front() { DoErase((ListNodeBase *)mNode.mpNext); }
    iterator begin() { return iterator(mNode.mpNext); }
    iterator end() { return iterator(&mNode); }
    const_iterator begin() const { return const_iterator(mNode.mpNext); }
    const_iterator end() const { return const_iterator(&mNode); }
    iterator erase(iterator position)
    {
        ++position;
        DoErase((ListNodeBase *)position.mpNode->mpPrev);
        return position;
    }
    void remove(const T &value); // out of line in the game (0x124AB0 and 0x124B40)
    void splice(iterator position, list &other)
    {
        if (!other.empty())
            ((ListNodeBase *)position.mpNode)->splice((ListNodeBase *)other.mNode.mpNext, &other.mNode);
    }
    void splice(iterator position, list &, iterator first, iterator last)
    {
        if (first != last)
            ((ListNodeBase *)position.mpNode)->splice(first.mpNode, last.mpNode);
    }
    // Out of line in the game. The file that sorts defines them as specializations.
    void merge(list &other);
    void sort();
    // EASTL keeps no count: size() walks the list, through const_iterators. Those have no copy
    // constructor of their own (the one above is a conversion for them), so they stay in
    // registers, and the end the loop compares with is a variable (PlanManager::DoStream).
    unsigned int size() const
    {
        return distance(begin(), end());
    }
    bool empty() const { return mNode.mpNext == &mNode; }
    void DoInit()
    {
        mNode.mpNext = &mNode;
        mNode.mpPrev = &mNode;
    }
    void DoClear()
    {
        ListNode<T> *node = (ListNode<T> *)mNode.mpNext;
        while (node != (ListNode<T> *)&mNode) {
            ListNode<T> *const temp = node;
            node = (ListNode<T> *)node->mpNext;
            DoFreeNode(temp);
        }
    }
    void clear()
    {
        DoClear();
        DoInit();
    }
};

// EASTL's pool of same-sized blocks: one pointer to the first free block, each of which points
// to the next. The container that uses it holds the memory.
struct fixed_pool_base {
    struct Link {
        Link *mpNext;
    };

    Link *mpHead; // 0x00

    // Threads the free list through the memory. Out of line, 0x46B2B8.
    void init(void *memory, unsigned int memorySize, unsigned int nodeSize, unsigned int alignment,
              unsigned int alignmentOffset);
};

// Wii: fixed_node_pool<size, count, alignment, offset, overflow>; every copy in the game has
// offset 0 and no overflow (the plan lists' <12,400,4,0,0>, the plan map's <24,400,4,0,0>).
template <int nodeSize, int nodeCount, int nodeAlignment, int nodeAlignmentOffset = 0,
          int bEnableOverflow = 0>
struct fixed_node_pool : public fixed_pool_base {
    fixed_node_pool(void *memory)
    {
        mpHead = 0;
        init(memory, nodeSize * nodeCount, nodeSize, nodeAlignment, 0);
    }
    // EASTL's copy starts again from the other pool's first block.
    fixed_node_pool(const fixed_node_pool &other)
    {
        mpHead = 0;
        init(other.mpHead, nodeSize * nodeCount, nodeSize, nodeAlignment, 0);
    }

    // Out of line: 0x1E58D8 for PlanManager's lists.
    void *allocate(unsigned int size, unsigned int alignment, unsigned int offset);
    void *allocate(unsigned int)
    {
        Link *link = mpHead;
        if (link) {
            mpHead = link->mpNext;
            return link;
        }
        return 0;
    }
    void deallocate(void *block)
    {
        ((Link *)block)->mpNext = mpHead;
        mpHead = (Link *)block;
    }
};

// A list with its nodes inside it. The memory has one node more than asked for, EASTL's room
// for aligning the first (PlanManager's lists are 0x12D8 bytes apart).
template <class T, int nodeCount>
class fixed_list : public list<T, fixed_node_pool<sizeof(ListNode<T>), nodeCount, 4> > {
public:
    typedef fixed_node_pool<sizeof(ListNode<T>), nodeCount, 4> Pool;

    char mBuffer[(nodeCount + 1) * sizeof(ListNode<T>)]; // 0x0c

    fixed_list() : list<T, Pool>(Pool(mBuffer)) {}
};

// Declared only: the game's instantiations stay external (sort<int *, bool (*)(int, int)>
// is 0x244238, called by cXObject::TryFind5WorstMotives).
template <class RandomAccessIterator, class Compare>
void sort(RandomAccessIterator first, RandomAccessIterator last, Compare compare);

// ESimsDataManager's instantiation for u32 * is 0x3402F8.
template <class RandomAccessIterator, class Compare>
void quick_sort(RandomAccessIterator first, RandomAccessIterator last, Compare compare);

template <class T>
inline void swap(T &a, T &b)
{
    T temp(a);
    a = b;
    b = temp;
}

template <class T, class Allocator>
class vector {
public:
    T *mpBegin;           // 0x00
    T *mpEnd;             // 0x04
    T *mpCapacity;        // 0x08
    Allocator mAllocator; // 0x0c

    vector() : mpBegin(0), mpEnd(0), mpCapacity(0) {}
    vector(const Allocator &allocator) : mpBegin(0), mpEnd(0), mpCapacity(0), mAllocator(allocator) {}
    // Wii: VectorBase(n, allocator), then uninitialized_fill_n_ptr with a new element.
    vector(unsigned int n, const Allocator &allocator) : mAllocator(allocator)
    {
        mpBegin = DoAllocate(n);
        mpEnd = mpBegin;
        mpCapacity = mpBegin + n;
        uninitialized_fill_n_ptr(mpBegin, n, T());
        mpEnd = mpBegin + n;
    }
    // Wii: VectorBase(n, allocator), then uninitialized_copy_ptr.
    vector(const vector &other) : mAllocator(other.mAllocator)
    {
        const unsigned int n = other.size();
        mpBegin = DoAllocate(n);
        mpEnd = mpBegin;
        mpCapacity = mpBegin + n;
        mpEnd = uninitialized_copy_ptr(other.mpBegin, other.mpEnd, mpBegin);
    }
    T *DoAllocate(unsigned int n)
    {
        if (n)
            return (T *)mAllocator.allocate(n * sizeof(T), __alignof__(T), 0);
        return 0;
    }
    ~vector()
    {
        DoDestroyValues(mpBegin, mpEnd);
        if (mpBegin)
            mAllocator.deallocate(mpBegin);
    }

    unsigned int size() const { return mpEnd - mpBegin; }
    // Out of line: 0x1E5F68 for vector<XRoute> (cXPerson::GetCurrentRoute).
    bool empty() const;
    T &operator[](unsigned int index) { return mpBegin[index]; }
    const T &operator[](unsigned int index) const { return mpBegin[index]; }
    T *begin() { return mpBegin; }
    T *end() { return mpEnd; }
    const T *begin() const { return mpBegin; }
    const T *end() const { return mpEnd; }
    T &back() { return *(mpEnd - 1); }

    void reserve(unsigned int count);
    // EASTL 1.03's insert(position, value): at the end with room it constructs in place,
    // otherwise DoInsertValue (InteractorResourceSet::GetShader, through compact_map).
    T *insert(T *position, const T &value)
    {
        const int n = position - mpBegin;
        if ((mpEnd == mpCapacity) || (position != mpEnd)) {
            DoInsertValue(position, value);
        } else {
            new (mpEnd++) T(value);
        }
        return mpBegin + n;
    }
    // Out of line: 0x1D1B80 for vector<RouteGoal>.
    vector &operator=(const vector &other);
    void DoInsertValue(T *position, const T &value);

    void pop_back()
    {
        --mpEnd;
        mpEnd->~T();
    }

    void push_back(const T &value)
    {
        if (mpEnd < mpCapacity)
            new (mpEnd++) T(value);
        else
            DoInsertValue(mpEnd, value);
    }

    // This loop stays in the game's code even for a type with nothing to destroy, because
    // this compiler never removes an empty loop.
    void DoDestroyValues(T *first, T *last)
    {
        for (; first < last; ++first)
            first->~T();
    }

    T *erase(T *first, T *last)
    {
        T *const position = eastl::copy(last, mpEnd, first);
        DoDestroyValues(position, mpEnd);
        mpEnd -= last - first;
        return first;
    }

    // One element: the rest move down through memcpy with a byte count, skipped when it was the
    // last (GenericSimCall 0xB, InventoryItems::RemoveItem). Naming position + 1 once is what
    // matches: written twice, GCC folds the byte count into mpEnd - 4 - position.
    T *erase(T *position)
    {
        T *const next = position + 1;
        if (next < mpEnd)
            memcpy(position, next, (char *)mpEnd - (char *)next);
        --mpEnd;
        return position;
    }

    void clear() { erase(mpBegin, mpEnd); }

    // EASTL 1.03's swap. The allocators always compare equal, so the copying branch is dead,
    // but this compiler still reserves its temporary's stack slot: the frame of a function
    // that swaps with an empty vector has 0x30 bytes of locals (ERDataset::Deallocate).
    void swap(vector &other)
    {
        if (mAllocator == other.mAllocator) {
            eastl::swap(mpBegin, other.mpBegin);
            eastl::swap(mpEnd, other.mpEnd);
            eastl::swap(mpCapacity, other.mpCapacity);
        } else {
            const vector temp(*this);
            *this = other;
            other = temp;
        }
    }

    // Out of line: 0x25ACE0 for vector<ConsoleAutoRefCount<TreeTableAdQuickData> >.
    void DoInsertValues(T *position, unsigned int n, const T &value);
    // Grows with default values or erases the tail (TreeTableEntryQuickData's constructor).
    void resize(unsigned int n)
    {
        if (n > size())
            DoInsertValues(mpEnd, n - size(), T());
        else
            erase(mpBegin + n, mpEnd);
    }
};

// EASTL's stack: a container adaptor whose only member is the container (StateMachine's
// status stack, Wii stack<StateMachineStatus *, vector<StateMachineStatus *>>).
template <class T, class Container>
class stack {
public:
    Container c; // 0x00

    stack() {}
    // The container made with a temporary allocator, whose room shows in the caller's frame
    // (StateMachine's constructor).
    template <class Allocator>
    explicit stack(const Allocator &allocator) : c(allocator) {}

    void push(const T &value) { c.push_back(value); }
    void pop() { c.pop_back(); }
    T &top() { return c.mpEnd[-1]; }
    bool empty() const; // 0x2564C8 for int, InventoryItems::MergeInventories
};

// EASTL 1.03's vector::erase(position) for a class type: the rest move down one at a time
// through the generic copy loop. vector::erase above is the pointer and short version, which
// copies with memcpy; a vector of a class type specializes erase to call this
// (FamilyImpl::RemoveMember, IFFSlotDescList::RemoveSlot).
template <class T, class Allocator>
inline T *erase_by_copy(vector<T, Allocator> &v, T *position)
{
    T *const next = position + 1;
    if (next < v.mpEnd)
        eastl::copy(next, v.mpEnd, position);
    --v.mpEnd;
    v.mpEnd->~T();
    return position;
}

// EASTL 1.03's basic_string, so far only its layout and assignment from a C string
// (ObjectDataObjDefinition's resource name). The length loop is inlined; assign(first, last)
// stays out of line (0x25D9E0 for basic_string<char>).
// EASTL's gEmptyString, what every empty string points at.
extern char gEmptyString[]; // 0x4A49C0

template <class T, class Allocator>
class basic_string {
public:
    T *mpBegin;           // 0x00
    T *mpEnd;             // 0x04
    T *mpCapacity;        // 0x08
    Allocator mAllocator; // 0x0c

    static unsigned int CharStrlen(const T *p)
    {
        const T *current = p;
        while (*current)
            ++current;
        return current - p;
    }
    // EASTL 1.03: the three pointers cleared, then AllocateSelf (ObjectDataObjDefinition's
    // constructor, whose frame has room for the temporary allocator).
    basic_string(const Allocator &allocator = Allocator())
        : mpBegin(0), mpEnd(0), mpCapacity(0), mAllocator(allocator)
    {
        AllocateSelf();
    }
    void AllocateSelf()
    {
        mpBegin = (T *)gEmptyString;
        mpEnd = mpBegin;
        mpCapacity = mpBegin + 1;
    }
    basic_string &assign(const T *first, const T *last); // 0x25D9E0 for char
    basic_string &append(const T *first, const T *last); // 0x25A718 for char
    basic_string &operator=(const T *p) { return assign(p, p + CharStrlen(p)); }
    // Wii: DeallocateSelf: the empty string's one-byte sentinel is never freed
    // (~ObjectDataObjDefinition, round 10).
    ~basic_string()
    {
        if ((mpCapacity - mpBegin) > 1 && mpBegin)
            delete[] mpBegin;
    }
};

template <class T1, class T2>
struct pair {
    T1 first;
    T2 second;

    // EASTL 1.03's: both members value-initialised, so a pointer and a bool start as zero
    // (InteractorResourceSet::GetShader stores both before the insert's result).
    pair() : first(), second() {}
    pair(const T1 &a, const T2 &b) : first(a), second(b) {}
};

template <class T1, class T2>
inline pair<T1, T2> make_pair(const T1 &a, const T2 &b)
{
    return pair<T1, T2>(a, b);
}

// PS2: not having it changes how a map's empty compare object is zeroed (PlanManager's
// constructor).
template <class Argument1, class Argument2, class Result>
struct binary_function {
};

template <class T>
struct less : public binary_function<T, T, bool> {
    bool operator()(const T &a, const T &b) const { return a < b; }
};

// What EASTL's has_unique_keys is: the Wii's names mangle it as integral_constant<bool, true>.
template <class T, T v>
struct integral_constant {
};
typedef integral_constant<bool, true> true_type;
typedef integral_constant<bool, false> false_type;

// EASTL 1.03's red-black tree node: right, left, parent, colour.
struct rbtree_node_base {
    rbtree_node_base *mpNodeRight;  // 0x00
    rbtree_node_base *mpNodeLeft;   // 0x04
    rbtree_node_base *mpNodeParent; // 0x08
    char mColor;                    // 0x0c
};

template <class Value>
struct rbtree_node : public rbtree_node_base {
    Value mValue; // 0x10
};

// EASTL's tree iterator. Only the declarations are here: the one instance so far, the id map's
// in EResourceManager.cpp, defines its members as specializations there, so the out-of-line
// copies the game calls are ordinary functions.
template <class T, class Pointer, class Reference>
struct rbtree_iterator {
    typedef rbtree_node<T> node_type;
    typedef rbtree_iterator<T, T *, T &> iterator;

    node_type *mpNode; // 0x0

    typedef Reference reference;

    rbtree_iterator(); // 0x25DD10 for SmartDataFactory's map
    rbtree_iterator(const node_type *node);
    // EASTL's conversion from the non-const iterator, which is the copy constructor here. Being
    // user-written makes the class BLKmode, so g++ gives each temporary its own 16-byte slot
    // (EResourceManager::addRef's frame).
    rbtree_iterator(const iterator &other);
    Pointer operator->() const;
    Reference operator*() const; // 0x1E5780 for PlanManager's map
    rbtree_iterator &operator++();
    rbtree_iterator operator++(int);
};

// EASTLTreeIterator.cpp defines the out-of-line copies instead.
#ifndef EASTL_TREE_ITERATOR_OUT_OF_LINE
template <class T, class Pointer, class Reference>
inline rbtree_iterator<T, Pointer, Reference>::rbtree_iterator(const iterator &other)
    : mpNode(other.mpNode)
{
}
#endif

template <class T, class PointerA, class ReferenceA, class PointerB, class ReferenceB>
inline bool operator==(const rbtree_iterator<T, PointerA, ReferenceA> &a,
                       const rbtree_iterator<T, PointerB, ReferenceB> &b)
{
    return a.mpNode == b.mpNode;
}

template <class T, class PointerA, class ReferenceA, class PointerB, class ReferenceB>
inline bool operator!=(const rbtree_iterator<T, PointerA, ReferenceA> &a,
                       const rbtree_iterator<T, PointerB, ReferenceB> &b)
{
    return a.mpNode != b.mpNode;
}

enum RBTreeSide {
    kRBTreeSideLeft = 0,
    kRBTreeSideRight = 1
};

rbtree_node_base *RBTreeIncrement(const rbtree_node_base *node); // 0x46BDF8
rbtree_node_base *RBTreeDecrement(const rbtree_node_base *node); // 0x46BE68
void RBTreeInsert(rbtree_node_base *node, rbtree_node_base *parent, rbtree_node_base *anchor,
                  RBTreeSide side); // 0x46B658
void RBTreeErase(rbtree_node_base *node, rbtree_node_base *anchor); // 0x46B8B8

template <class Pair>
struct use_first {
};

template <class T>
struct greater : public binary_function<T, T, bool> {
    bool operator()(const T &a, const T &b) const { return a > b; }
};

template <class T>
inline bool rbtree_compare(const less<T> &, const T &a, const T &b)
{
    return a < b;
}

template <class T>
inline bool rbtree_compare(const greater<T> &, const T &a, const T &b)
{
    return a > b;
}

// EASTL's, the ends of a subtree.
inline rbtree_node_base *RBTreeGetMaxChild(rbtree_node_base *node)
{
    while (node->mpNodeRight)
        node = node->mpNodeRight;
    return node;
}
inline rbtree_node_base *RBTreeGetMinChild(rbtree_node_base *node)
{
    while (node->mpNodeLeft)
        node = node->mpNodeLeft;
    return node;
}

// EASTL's red-black tree, the base of map and multimap. Its out-of-line members are explicit
// specializations, EASTLTree.h's for most instances and the owner's file's for the rest.
template <class Key, class Value, class Compare, class Allocator, class ExtractKey, bool isMap,
          bool hasUniqueKeys>
class rbtree {
public:
    typedef rbtree_node<Value> node_type;
    typedef Value value_type;
    typedef rbtree_iterator<Value, Value *, Value &> iterator;
    typedef rbtree_iterator<Value, const Value *, const Value &> const_iterator;

    // EASTL: pair<iterator, bool>.
    struct insert_result {
        iterator first;
        bool second;

        insert_result(const iterator &i, bool inserted) : first(i), second(inserted) {}
    };

    Compare mCompare;         // 0x00
    rbtree_node_base mAnchor; // 0x04
    unsigned int mnSize;      // 0x14
    Allocator mAllocator;     // 0x18

    rbtree() {}
    rbtree(const Compare &, const Allocator &allocator)
        : mCompare(), mAnchor(), mnSize(0), mAllocator(allocator)
    {
        DoReset();
    }
#ifdef EASTL_COPY_CONSTRUCTORS
    rbtree(const rbtree &other)
        : mCompare(other.mCompare), mAnchor(), mnSize(0), mAllocator(other.mAllocator)
    {
        DoReset();
        if (other.mAnchor.mpNodeParent) {
            mAnchor.mpNodeParent = DoCopySubtree((const node_type *)other.mAnchor.mpNodeParent,
                                                 (node_type *)&mAnchor);
            mAnchor.mpNodeRight = RBTreeGetMaxChild(mAnchor.mpNodeParent);
            mAnchor.mpNodeLeft = RBTreeGetMinChild(mAnchor.mpNodeParent);
            mnSize = other.mnSize;
        }
    }
#endif
    ~rbtree() { DoNukeSubtree((node_type *)mAnchor.mpNodeParent); }
    rbtree &operator=(const rbtree &other)
    {
        if (this != &other) {
            clear();
            mCompare = other.mCompare;
            if (other.mAnchor.mpNodeParent) {
                mAnchor.mpNodeParent = DoCopySubtree((const node_type *)other.mAnchor.mpNodeParent,
                                                     (node_type *)&mAnchor);
                mAnchor.mpNodeRight = RBTreeGetMaxChild(mAnchor.mpNodeParent);
                mAnchor.mpNodeLeft = RBTreeGetMinChild(mAnchor.mpNodeParent);
                mnSize = other.mnSize;
            }
        }
        return *this;
    }
    node_type *DoCopySubtree(const node_type *source, node_type *parent);
    void swap(rbtree &other); // the RoomManager's: 0x1D4E98
    void DoReset()
    {
        mAnchor.mpNodeRight = &mAnchor;
        mAnchor.mpNodeLeft = &mAnchor;
        mAnchor.mpNodeParent = 0;
        mAnchor.mColor = 0;
        mnSize = 0;
    }
    void clear()
    {
        DoNukeSubtree((node_type *)mAnchor.mpNodeParent);
        DoReset();
    }
    unsigned int size() const { return mnSize; }
    iterator begin() { return iterator((node_type *)mAnchor.mpNodeLeft); }
    iterator end() { return iterator((node_type *)&mAnchor); }
    const_iterator end() const { return const_iterator((const node_type *)&mAnchor); }
    iterator erase(iterator position)
    {
        iterator erased(position);
        --mnSize;
        ++position;
        RBTreeErase(erased.mpNode, &mAnchor);
        mAllocator.deallocate(erased.mpNode);
        return position;
    }

    iterator erase(iterator first, iterator last);

    // EASTL picks the kind of insert by an empty object, which is passed as a zero.
    insert_result insert(const Value &value) { return DoInsertValue(value, true_type()); }
    // unique keys
    insert_result DoInsertValue(const Value &value, true_type);
    iterator DoInsertValue(iterator position, const Value &value, true_type);
    // keys that may repeat
    iterator DoInsertValue(const Value &value, false_type);
    iterator DoInsertValueImpl(node_type *parent, const Value &value, bool forceToLeft);

    iterator insert(iterator position, const Value &value);
    iterator find(const Key &key);
    const_iterator find(const Key &key) const
    {
        return const_iterator(const_cast<rbtree *>(this)->find(key));
    }
    iterator lower_bound(const Key &key);
    iterator upper_bound(const Key &key);
    void DoNukeSubtree(node_type *node);

    node_type *DoCreateNode(const Value &value)
    {
        node_type *const node = (node_type *)mAllocator.allocate(sizeof(node_type));
        ::new (&node->mValue) Value(value);
        return node;
    }

    bool Less(const Key &a, const Key &b) { return rbtree_compare(mCompare, a, b); }

    inline iterator insert_impl(node_type *parent, const Value &value, bool forceToLeft)
    {
        RBTreeSide side;
        if (forceToLeft || parent == (node_type *)&mAnchor || Less(value.first, parent->mValue.first))
            side = kRBTreeSideLeft;
        else
            side = kRBTreeSideRight;
        node_type *const node = DoCreateNode(value);
        RBTreeInsert(node, parent, &mAnchor, side);
        mnSize++;
        return iterator(node);
    }

    inline insert_result insert_unique(const Value &value)
    {
        node_type *current = (node_type *)mAnchor.mpNodeParent;
        node_type *lowerBound = (node_type *)&mAnchor;
        bool valueLessThanNode = true;
        while (current) {
            valueLessThanNode = Less(value.first, current->mValue.first);
            lowerBound = current;
            if (valueLessThanNode)
                current = (node_type *)current->mpNodeLeft;
            else
                current = (node_type *)current->mpNodeRight;
        }
        node_type *const parent = lowerBound;
        if (valueLessThanNode) {
            if (lowerBound != (node_type *)mAnchor.mpNodeLeft) {
                lowerBound = (node_type *)RBTreeDecrement(lowerBound);
            } else {
                const iterator result(DoInsertValueImpl(lowerBound, value, false));
                return insert_result(result, true);
            }
        }
        if (Less(lowerBound->mValue.first, value.first)) {
            const iterator result(DoInsertValueImpl(parent, value, false));
            return insert_result(result, true);
        }
        return insert_result(iterator(lowerBound), false);
    }

    inline iterator insert_hint(iterator &position, const Value &value)
    {
        if (position.mpNode != mAnchor.mpNodeRight && position.mpNode != &mAnchor) {
            iterator next(position);
            next.mpNode = (node_type *)RBTreeIncrement(next.mpNode);
            if (Less(position.mpNode->mValue.first, value.first)) {
                if (Less(value.first, next.mpNode->mValue.first)) {
                    if (position.mpNode->mpNodeRight)
                        return DoInsertValueImpl(next.mpNode, value, true);
                    return DoInsertValueImpl(position.mpNode, value, false);
                }
            }
            return DoInsertValue(value, true_type()).first;
        }
        if (mnSize && Less(((node_type *)mAnchor.mpNodeRight)->mValue.first, value.first))
            return DoInsertValueImpl((node_type *)mAnchor.mpNodeRight, value, false);
        return DoInsertValue(value, true_type()).first;
    }

    inline iterator find_impl(const Key &key)
    {
        node_type *current = (node_type *)mAnchor.mpNodeParent;
        node_type *rangeEnd = (node_type *)&mAnchor;
        while (current) {
            if (!Less(current->mValue.first, key)) {
                rangeEnd = current;
                current = (node_type *)current->mpNodeLeft;
            } else {
                current = (node_type *)current->mpNodeRight;
            }
        }
        if (rangeEnd != (node_type *)&mAnchor && !Less(key, rangeEnd->mValue.first))
            return iterator(rangeEnd);
        return iterator((node_type *)&mAnchor);
    }

    inline iterator lower_bound_impl(const Key &key)
    {
        node_type *current = (node_type *)mAnchor.mpNodeParent;
        node_type *rangeEnd = (node_type *)&mAnchor;
        while (current) {
            if (!Less(current->mValue.first, key)) {
                rangeEnd = current;
                current = (node_type *)current->mpNodeLeft;
            } else {
                current = (node_type *)current->mpNodeRight;
            }
        }
        return iterator(rangeEnd);
    }

    inline iterator upper_bound_impl(const Key &key)
    {
        node_type *current = (node_type *)mAnchor.mpNodeParent;
        node_type *rangeEnd = (node_type *)&mAnchor;
        while (current) {
            if (Less(key, current->mValue.first)) {
                rangeEnd = current;
                current = (node_type *)current->mpNodeLeft;
            } else {
                current = (node_type *)current->mpNodeRight;
            }
        }
        return iterator(rangeEnd);
    }

    // Wii: DoFreeNode.
    inline void free_node(node_type *node)
    {
        node->~node_type();
        mAllocator.deallocate(node);
    }

    inline void nuke_impl(node_type *node)
    {
        while (node) {
            DoNukeSubtree((node_type *)node->mpNodeRight);
            node_type *const left = (node_type *)node->mpNodeLeft;
            free_node(node);
            node = left;
        }
    }

    inline iterator insert_multi(const Value &value)
    {
        node_type *current = (node_type *)mAnchor.mpNodeParent;
        node_type *rangeEnd = (node_type *)&mAnchor;
        while (current) {
            rangeEnd = current;
            if (Less(value.first, current->mValue.first))
                current = (node_type *)current->mpNodeLeft;
            else
                current = (node_type *)current->mpNodeRight;
        }
        return insert_impl(rangeEnd, value, false);
    }
};

// EASTL's map, a tree of pairs with unique keys (SmartDataFactory's, 0x1C bytes). The compare
// object comes first and takes a word, which puts the anchor's parent (the root) at +0xC.
template <class Key, class T, class Compare, class Allocator>
class map : public rbtree<Key, pair<const Key, T>, Compare, Allocator, use_first<pair<const Key, T> >,
                          true, true> {
public:
    typedef rbtree<Key, pair<const Key, T>, Compare, Allocator, use_first<pair<const Key, T> >, true, true>
        base_type;
    typedef rbtree_node<pair<const Key, T> > node_type;
    typedef pair<const Key, T> value_type;
    typedef rbtree_iterator<value_type, value_type *, value_type &> iterator;
    typedef rbtree_iterator<value_type, const value_type *, const value_type &> const_iterator;

    map() {}
    explicit map(const Allocator &allocator) : base_type(Compare(), allocator) {}
    map(const Compare &compare, const Allocator &allocator) : base_type(compare, allocator) {}
    ~map() {}
    T &operator[](const Key &key)
    {
        iterator i(lower_bound(key));
        if (i == end() || mCompare(key, (*i).first))
            i = insert(i, value_type(key, T()));
        return (*i).second;
    }
    // Through the base's, which copies the positions again (FileList::ReleaseRef,
    // cHitMan::Shutdown).
    iterator erase(iterator position) { return base_type::erase(position); }
    iterator erase(iterator first, iterator last) { return base_type::erase(first, last); }
    // By key (cHitMan::DuckMapSetSndobPri).
    unsigned int erase(const Key &key)
    {
        iterator it(find(key));
        if (it != end()) {
            base_type::erase(it);
            return 1;
        }
        return 0;
    }
};

// EASTL's multimap, a tree whose keys may repeat.
template <class Key, class T, class Compare, class Allocator>
class multimap : public rbtree<Key, pair<const Key, T>, Compare, Allocator,
                               use_first<pair<const Key, T> >, true, false> {
public:
    typedef rbtree<Key, pair<const Key, T>, Compare, Allocator, use_first<pair<const Key, T> >,
                   true, false> base_type;
    typedef pair<const Key, T> value_type;
    typedef typename base_type::iterator iterator;

    multimap(const Allocator &allocator = Allocator()) : base_type(Compare(), allocator) {}
    iterator insert(const value_type &value) { return this->DoInsertValue(value, false_type()); }
    iterator erase(iterator position) { return base_type::erase(position); }
    iterator erase(iterator first, iterator last) { return base_type::erase(first, last); }
    pair<iterator, iterator> equal_range(const Key &key)
    {
        return pair<iterator, iterator>(this->lower_bound(key), this->upper_bound(key));
    }
    // Every pair with the key (cBoxX::Event).
    unsigned int erase(const Key &key)
    {
        const pair<iterator, iterator> range(equal_range(key));
        const unsigned int count = distance_by_value(range.first, range.second);
        base_type::erase(range.first, range.second);
        return count;
    }
};

// The map with its nodes inside it, the same way.
template <class Key, class T, int nodeCount>
class fixed_map
    : public map<Key, T, less<Key>,
                 fixed_node_pool<sizeof(rbtree_node<pair<const Key, T> >), nodeCount, 4> > {
public:
    typedef fixed_node_pool<sizeof(rbtree_node<pair<const Key, T> >), nodeCount, 4> Pool;
    typedef map<Key, T, less<Key>, Pool> Base;

    char mBuffer[(nodeCount + 1) * sizeof(rbtree_node<pair<const Key, T> >)]; // 0x1c

    fixed_map() : Base(less<Key>(), Pool(mBuffer)) {}
};

// The lowest bit set in a byte, or 8 when none is (EdithVariableSet::Reset, 0x2190E0).
inline unsigned int first_bit_in_byte(unsigned int b)
{
    if (b & 0x01)
        return 0;
    if (b & 0x02)
        return 1;
    if (b & 0x04)
        return 2;
    if (b & 0x08)
        return 3;
    if (b & 0x10)
        return 4;
    if (b & 0x20)
        return 5;
    if (b & 0x40)
        return 6;
    if (b & 0x80)
        return 7;
    return 8;
}

// The lowest bit set in a word, or ~0 when none is. The word moves down one bit a step, not a
// byte, but the low byte's test still finds the right bit (Wii: first_bit_in_word<unsigned int>).
inline unsigned int first_bit_in_word(unsigned int x)
{
    for (unsigned int n = 0; x; ++n) {
        const unsigned int b = x & 0xff;
        x >>= 1;
        if (b)
            return n + first_bit_in_byte(b);
    }
    return ~0U;
}

// EASTL 1.03's bitset, the parts simstd::byte_key_map uses (EdithVariableSet): N bits in
// 32-bit words, bit 0 the lowest bit of word 0. The constructor clears the words in a loop
// (EdithVariableSet's constructor, 0x2541C0).
template <unsigned int N>
class bitset {
public:
    enum { kWordCount = (N + 31) / 32 };

    unsigned int mWord[kWordCount]; // 0x00

    bitset() { reset(); }
    // Wii: BitsetBase<3>::DoGetWord. EASTL's BitsetBase<1> has one word whatever i is
    // (EdithVariableSet::GetCategoryVariableMap, 0x219860, for bitset<18>).
    unsigned int &DoGetWord(unsigned int i) { return kWordCount == 1 ? mWord[0] : mWord[i >> 5]; }
    void reset()
    {
        for (unsigned int i = 0; i < kWordCount; ++i)
            mWord[i] = 0;
    }

    // Wii: BitsetBase<3>::DoFindFirst. The first bit set, or ~0.
    unsigned int find_first() const
    {
        for (unsigned int i = 0; i < kWordCount; ++i) {
            const unsigned int word = mWord[i];
            if (word) {
                const unsigned int bit = first_bit_in_word(word);
                if (bit != ~0U)
                    return (i << 5) + bit;
            }
        }
        return ~0U;
    }

    // Wii: BitsetBase<3>::DoFindNext. The first bit set after last, or ~0. The loop reads the
    // word after the last one before it stops.
    unsigned int find_next(unsigned int last) const
    {
        ++last;
        unsigned int i = last >> 5;
        unsigned int word = mWord[i] & (~0U << (last & 31));
        for (; i < kWordCount; word = mWord[++i]) {
            if (word) {
                const unsigned int bit = first_bit_in_word(word);
                if (bit != ~0U)
                    return (i << 5) + bit;
            }
        }
        return ~0U;
    }

    // Wii: BitsetBase<3>::count, here the parallel bit count.
    unsigned int count() const
    {
        unsigned int n = 0;
        for (unsigned int i = 0; i < kWordCount; ++i) {
            unsigned int w = mWord[i];
            w = w - ((w >> 1) & 0x55555555);
            w = (w & 0x33333333) + ((w >> 2) & 0x33333333);
            w = (w + (w >> 4)) & 0x0F0F0F0F;
            n += (w * 0x01010101) >> 24;
        }
        return n;
    }

    // Wii: bitset<72>::reference(const bitset &, unsigned long) and its operator bool. The empty
    // destructor is EASTL's and matters: it keeps the temporary in memory, so the bit test reloads
    // its two words (EdithVariableSet::Contains, 0x2193B8).
    class reference {
    public:
        unsigned int *mpWord;   // 0x00
        unsigned int mBitIndex; // 0x04

        reference(const bitset &x, unsigned int i)
        {
            mpWord = &((bitset &)x).DoGetWord(i);
            mBitIndex = i & 31;
        }
        ~reference() {}
        operator bool() const { return (*mpWord & (1U << (mBitIndex & 31))) != 0; }
    };
};

}  // namespace eastl

#endif
