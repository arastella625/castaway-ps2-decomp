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

template <class T>
inline T *copy_backward(T *first, T *last, T *result)
{
    while (last != first)
        *--result = *--last;
    return result;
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

// EASTL's list, only push_back so far (cSoundPlayer's queue, inlined in TryPlaySound). The
// anchor node is the list's first member and the allocator follows it.
struct ListNodeBase {
    ListNodeBase *mpNext; // 0x00
    ListNodeBase *mpPrev; // 0x04

    void insert(ListNodeBase *next)
    {
        mpNext = next;
        mpPrev = next->mpPrev;
        next->mpPrev->mpNext = this;
        next->mpPrev = this;
    }
};

template <class T>
struct ListNode : public ListNodeBase {
    T mValue; // 0x08
};

template <class T, class Allocator>
class list {
public:
    ListNodeBase mNode;    // 0x00
    Allocator mAllocator;  // 0x08

    ListNode<T> *DoAllocateNode()
    {
        return (ListNode<T> *)mAllocator.allocate(sizeof(ListNode<T>), 4, 0);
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
    void push_back(const T &value) { DoInsertValue(&mNode, value); }
};

// Declared only: the game's instantiations stay external (sort<int *, bool (*)(int, int)>
// is 0x244238, called by cXObject::TryFind5WorstMotives).
template <class RandomAccessIterator, class Compare>
void sort(RandomAccessIterator first, RandomAccessIterator last, Compare compare);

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
            return (T *)mAllocator.allocate(n * sizeof(T), 4, 0);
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

    void reserve(unsigned int count);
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

    void push(const T &value) { c.push_back(value); }
    void pop() { c.pop_back(); }
    T &top() { return c.mpEnd[-1]; }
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
    return position;
}

// EASTL 1.03's basic_string, so far only its layout and assignment from a C string
// (ObjectDataObjDefinition's resource name). The length loop is inlined; assign(first, last)
// stays out of line (0x25D9E0 for basic_string<char>).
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
    basic_string &assign(const T *first, const T *last);
    basic_string &operator=(const T *p) { return assign(p, p + CharStrlen(p)); }
};

template <class T1, class T2>
struct pair {
    T1 first;
    T2 second;
};

template <class T>
struct less {
};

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

    rbtree_iterator();
    rbtree_iterator(const node_type *node);
    // EASTL's conversion from the non-const iterator, which is the copy constructor here. Being
    // user-written makes the class BLKmode, so g++ gives each temporary its own 16-byte slot
    // (EResourceManager::addRef's frame).
    rbtree_iterator(const iterator &other);
    Pointer operator->() const;
    Reference operator*() const;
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

// EASTL's map, so far only its layout and destructor (SmartDataFactory's map, 0x1C bytes).
// The compare object comes first and takes a word, which puts the anchor's parent (the root)
// at +0xC. The destructor frees the tree through DoNukeSubtree, which stays out of line
// (0x25DC98 for SmartDataFactory's map).
template <class Key, class T, class Compare, class Allocator>
class map {
public:
    typedef rbtree_node<pair<const Key, T> > node_type;

    Compare mCompare;         // 0x00
    rbtree_node_base mAnchor; // 0x04  parent is the root
    unsigned int mnSize;      // 0x14
    Allocator mAllocator;     // 0x18

    typedef pair<const Key, T> value_type;
    typedef rbtree_iterator<value_type, value_type *, value_type &> iterator;

    ~map() { DoNukeSubtree((node_type *)mAnchor.mpNodeParent); }
    void DoNukeSubtree(node_type *node);
    iterator end() { return iterator((node_type *)&mAnchor); }
    iterator find(const Key &key); // defined per instance (EResourceManager.cpp)
};

}  // namespace eastl

#endif
