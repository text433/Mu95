// BaseCls.h - CNode and CList, the doubly linked list with sentinel nodes; CBNode and CBTree, the
// binary search tree (at the end of the file).
//
// Header-only templates: in the 0.97d binary the methods appear inlined in whoever uses the list
// (e.g. CPhysicsCloth at 0x00407F40, 0x00407FD0, 0x00408600, 0x00409160, 0x00409220).
//
// Layout checked there: 12-byte node (data +0, previous +4, next +8); 12-byte list
// (counter +0, head +4, tail +8). Head and tail are empty nodes allocated in the constructor.
//
// Names and structure: BaseCls.h from 5.2. Only the methods already seen in use in the binary are included; the
// others (AddHead, InsertBefore, RemoveHead, FindNode, CQueue...) come in when a caller
// shows them.
#pragma once

template <class T> class CList;

template <class T>
class CNode
{
protected:
    T m_Data;
    CNode<T>* m_pPrev;
    CNode<T>* m_pNext;

    void SetPrev(CNode<T>* pPrev) { m_pPrev = pPrev; }
    CNode<T>* GetPrev(void) { return (m_pPrev); }
    void SetNext(CNode<T>* pNext) { m_pNext = pNext; }
    CNode<T>* GetNext(void) { return (m_pNext); }

    friend class CList<T>;

public:
    CNode();
    CNode(T Data);
    ~CNode();

    void SetData(T Data) { m_Data = Data; }
    T& GetData(void) { return (m_Data); }
};

template <class T>
CNode<T>::CNode()
{
    m_pPrev = m_pNext = NULL;
}

template <class T>
CNode<T>::CNode(T Data)
{
    m_Data = Data;
    m_pPrev = m_pNext = NULL;
}

template <class T>
CNode<T>::~CNode()
{
}

template <class T>
class CList
{
private:
    long m_lCount;
    CNode<T>* m_pHead;
    CNode<T>* m_pTail;

public:
    CList();
    ~CList();

    LONG GetCount(void) { return (m_lCount); }

    CNode<T>* AddTail(T NewElement);
    void RemoveAll(void);

    BOOL IsEmpty(void) { return (m_pHead->GetNext() == m_pTail); }
    CNode<T>* FindHead(void);
    CNode<T>* GetNext(CNode<T>* pNode);
};

template <class T>
CList<T>::CList()
{
    m_pHead = new CNode<T>;
    m_pTail = new CNode<T>;
    m_pHead->SetNext(m_pTail);
    m_pTail->SetPrev(m_pHead);

    m_lCount = 0;
}

template <class T>
CList<T>::~CList()
{
    RemoveAll();
    delete m_pTail;
    delete m_pHead;
}

template <class T>
CNode<T>* CList<T>::AddTail(T NewElement)
{
    CNode<T>* pOne = new CNode<T>;
    if (pOne == NULL)
    {
        return (NULL);
    }
    pOne->SetData(NewElement);

    pOne->SetPrev(m_pTail->GetPrev());
    (m_pTail->GetPrev())->SetNext(pOne);
    pOne->SetNext(m_pTail);
    m_pTail->SetPrev(pOne);

    m_lCount++;

    return (pOne);
}

template <class T>
void CList<T>::RemoveAll(void)
{
    (m_pTail->GetPrev())->SetNext(NULL);
    CNode<T>* pToSeek, * pToDelete;
    pToDelete = pToSeek = m_pHead->GetNext();
    while (pToSeek)
    {
        pToSeek = pToSeek->GetNext();
        delete pToDelete;
        pToDelete = pToSeek;
    }
    m_pHead->SetNext(m_pTail);
    m_pTail->SetPrev(m_pHead);

    m_lCount = 0;
}

template <class T>
CNode<T>* CList<T>::FindHead(void)
{
    if (IsEmpty())
    {
        return (NULL);
    }
    else
    {
        return (m_pHead->GetNext());
    }
}

template <class T>
CNode<T>* CList<T>::GetNext(CNode<T>* pNode)
{
    if (m_pTail == (pNode->GetNext()))
    {
        return (NULL);
    }
    else
    {
        return (pNode->GetNext());
    }
}

// CQueue, the queue on top of CList. Only the constructor and destructor appear in the binary (m_qSV of
// ShadowVolume): the constructor is 0x0040A4D0 (that of CList<CShadowVolume*>, inlined) and the
// destructor is 0x00409C80 (that of CList, which the linker merged with those of the other pointer
// lists). Insert, Remove, CleanUp and Find come in when a caller shows them.
template <class T>
class CQueue : private CList<T>
{
public:
    CQueue();
    ~CQueue();

    LONG GetCount(void) { return (CList<T>::GetCount()); }
};

template <class T>
CQueue<T>::CQueue() : CList<T>()
{
}

template <class T>
CQueue<T>::~CQueue()
{
}

// =================================================================================================
// CBNode / CBTree - the binary search tree of BaseCls.h from 5.2. In the binary there is only the instance
// CBTree<int, int> (the m_btOpenNodes of PATH, +0x414).
//
// Layout checked (dossiers CBTree, PathDtor, PathFx):
//   CBNode<int, int>, 0x14 bytes (`push 0x14` in the new of 0x0043EEB0), no vtable: +0x00 m_Data,
//   +0x04 m_CompValue, +0x08 m_pLeft, +0x0C m_pRight, +0x10 m_pParent.
//   CBTree<int, int>, 0x10 bytes: +0x00 vptr (vtable 0x0054D824, ONE entry: GetCount
//   0x004222A0), +0x04 m_lCount, +0x08 m_pHead, +0x0C m_Process (never touched in the binary).
//   ~CBTree is NOT virtual (no scalar deleting destructor; the vtable only has GetCount).
//
// Out-of-line methods in the binary (<int, int> instance):
//   0x004222A0  CBTree::GetCount             (virtual; called by CALL [vtable] in FindPath)
//   0x004227B0  CBTree::RemoveNode
//   0x00422C30  CBTree::RemoveFrom           (with RemoveNode(pNode) inlined)
//   0x00422D20  CBTree::UnlinkOneBottomNode
//   0x0043EEB0  CBTree::Add                  (with the CBNode(Data, CompValue) constructor inlined)
//   0x0043EF70  CBTree::RemoveAll            (with RemoveFrom(m_pHead) and the head's RemoveNode
//                                             inlined)
// The constructor and ~CBTree have no body of their own in the binary: they come inlined in the static
// initializer of `path` (0x0043E290) and in ~PATH (0x00422110). Where the binary inlines a method
// (RemoveNode in RemoveFrom, RemoveFrom in RemoveAll, RemoveAll in ~PATH and in FindPath,
// UnlinkOneBottomNode in RemoveNode), the port calls the method: the effect is the same and inlining is not
// pursued (CLAUDE.md). The only place where the binary CALLS UnlinkOneBottomNode out of line
// is ~PATH (0x00422280, in the branch of the head without children); here it comes through RemoveNode - same
// effect.
//
// Only the methods seen in the 0.97d binary are included (FindHead / GetLeft as accessors, which the
// 5.2 GetNewNodeToTest uses in FindPath). CopyFrom, FindNode, Cycle, Optimize, operator = and
// operator + from 5.2 do not appear.
// =================================================================================================

template <class T, class S> class CBTree;

template <class T, class S>
class CBNode
{
protected:
    T m_Data;                                   // +0x00
    S m_CompValue;                              // +0x04
    CBNode<T, S>* m_pLeft;                      // +0x08
    CBNode<T, S>* m_pRight;                     // +0x0C
    CBNode<T, S>* m_pParent;                    // +0x10

    void SetLeft(CBNode<T, S>* pLeft) { m_pLeft = pLeft; pLeft->m_pParent = this; }
    void SetRight(CBNode<T, S>* pRight) { m_pRight = pRight; pRight->m_pParent = this; }
    CBNode<T, S>* GetLeft(void) { return (m_pLeft); }
    CBNode<T, S>* GetRight(void) { return (m_pRight); }
    CBNode<T, S>* GetParent(void) { return (m_pParent); }

    friend class CBTree<T, S>;

public:
    CBNode(T Data, S CompValue);
    ~CBNode();

    T& GetData(void) { return (m_Data); }
    S GetValue(void) { return (m_CompValue); }
};

// Inlined in CBTree::Add (0x0043EEB0): writes +0x10, +0x0C, +0x08 = NULL and then +0x00 and +0x04
// (the 5.2 `m_pLeft = m_pRight = m_pParent = NULL` comes out right to left).
template <class T, class S>
CBNode<T, S>::CBNode(T Data, S CompValue)
{
    typedef CBNode<T, S> ThisNode;
    C_ASSERT(FIELD_OFFSET(ThisNode, m_Data) == 0x00);
    C_ASSERT(FIELD_OFFSET(ThisNode, m_CompValue) == 0x04);
    C_ASSERT(FIELD_OFFSET(ThisNode, m_pLeft) == 0x08);
    C_ASSERT(FIELD_OFFSET(ThisNode, m_pRight) == 0x0C);
    C_ASSERT(FIELD_OFFSET(ThisNode, m_pParent) == 0x10);

    m_pLeft = m_pRight = m_pParent = NULL;
    m_Data = Data;
    m_CompValue = CompValue;
}

template <class T, class S>
CBNode<T, S>::~CBNode()
{
}

template <class T, class S>
class CBTree
{
protected:
    long m_lCount;                              // +0x04 (after the vptr)
    CBNode<T, S>* m_pHead;                      // +0x08

    void RemoveFrom(CBNode<T, S>* pNode);
    void (*m_Process)(T Data, S CompValue, DWORD dwParam);     // +0x0C  never touched in the binary

public:
    CBTree();
    ~CBTree();

    CBNode<T, S>* Add(T NewElement, S CompValue);
    T RemoveNode(CBNode<T, S>*& pNode);
    void RemoveAll(void);

    // @ 0x004222A0 - the ONLY virtual method (vtable 0x0054D824, one entry); that is why the object
    // starts with the vptr. MOV EAX,[ECX+4] / RET.
    virtual LONG GetCount(void) { return (m_lCount); }

    CBNode<T, S>* FindHead(void) { return (m_pHead); }
    CBNode<T, S>* GetLeft(CBNode<T, S>* pNode) { return (pNode->GetLeft()); }

protected:
    void UnlinkOneBottomNode(CBNode<T, S>*& pNode);
};

// Inlined in the static initializer of `path` (0x0043E290): vptr 0x0054D824 (the compiler
// writes it), m_lCount = 0, m_pHead = NULL, in that order. m_Process is not touched.
template <class T, class S>
CBTree<T, S>::CBTree()
{
    typedef CBTree<T, S> ThisTree;
    C_ASSERT(FIELD_OFFSET(ThisTree, m_lCount) == 0x04);
    C_ASSERT(FIELD_OFFSET(ThisTree, m_pHead) == 0x08);
    C_ASSERT(FIELD_OFFSET(ThisTree, m_Process) == 0x0C);

    m_lCount = 0;
    m_pHead = NULL;
}

// Inlined in ~PATH (0x00422110), after its body; before that, the compiler rewrites the vptr
// (`MOV [ESI],0x0054D824`). Not virtual.
template <class T, class S>
CBTree<T, S>::~CBTree()
{
    RemoveAll();
}

// @ 0x0043EEB0 - inserts (NewElement, CompValue): smaller to the left, signed comparison (JGE).
//
// ORIGINAL BEHAVIOR, preserved: m_lCount goes up BEFORE the new in both branches, and the new node
// is not tested against NULL before SetLeft / SetRight (in VC6 a failed new returned NULL
// and SetLeft wrote to [NULL + 0x10]). In VS2022 new throws std::bad_alloc instead of returning
// NULL: the failure becomes an exception at the same point. The final `else` of 5.2 (pNode != NULL after the loop)
// is unreachable and VC6 removed it; it is left out.
template <class T, class S>
CBNode<T, S>* CBTree<T, S>::Add(T NewElement, S CompValue)
{
    if (m_pHead == NULL)
    {
        m_lCount++;
        m_pHead = new CBNode<T, S>(NewElement, CompValue);

        return (m_pHead);
    }

    CBNode<T, S>* pNode = m_pHead;
    CBNode<T, S>* pPrev = m_pHead;
    while (pNode != NULL)
    {
        if (CompValue < pNode->GetValue())
        {
            pPrev = pNode;
            pNode = pNode->GetLeft();
        }
        else
        {
            pPrev = pNode;
            pNode = pNode->GetRight();
        }
    }

    m_lCount++;
    CBNode<T, S>* pOne = new CBNode<T, S>(NewElement, CompValue);

    if (CompValue < pPrev->GetValue())
    {
        pPrev->SetLeft(pOne);
    }
    else
    {
        pPrev->SetRight(pOne);
    }

    return (pOne);
}

// @ 0x004227B0 - removes the node from the tree and returns its m_Data.
//
// With ONE child: the child takes its place, delete and THEN m_lCount-- (the reference is not zeroed).
// With no children: UnlinkOneBottomNode (m_lCount-- BEFORE the delete, reference zeroed). With TWO
// children: nothing is deleted here - the recursion removes the largest of the left subtree and its data is
// copied into the node, re-read through the reference. Binary order = 5.2 order.
template <class T, class S>
T CBTree<T, S>::RemoveNode(CBNode<T, S>*& pNode)
{
    T ResultData = pNode->GetData();

    CBNode<T, S>* pOld = NULL;

    CBNode<T, S>* pSeek = pNode->GetLeft();
    if (pSeek)
    {
        if (!pNode->GetRight())
        {
            if (pNode == m_pHead)
            {
                m_pHead = pSeek;
                m_pHead->m_pParent = NULL;
            }
            else
            {
                if (pNode == pNode->GetParent()->m_pRight)
                {
                    pNode->GetParent()->SetRight(pSeek);
                }
                else
                {
                    pNode->GetParent()->SetLeft(pSeek);
                }
            }
            delete pNode;
            m_lCount--;
            return (ResultData);
        }

        pOld = pSeek;
        while (pSeek)
        {
            pOld = pSeek;
            pSeek = pSeek->GetRight();
        }

        T Data = pOld->m_Data;
        S CompValue = pOld->m_CompValue;
        RemoveNode(pOld);

        pNode->m_Data = Data;
        pNode->m_CompValue = CompValue;

        return (ResultData);
    }
    else
    {
        pSeek = pNode->GetRight();
        if (pSeek)
        {
            if (pNode == m_pHead)
            {
                m_pHead = pSeek;
                m_pHead->m_pParent = NULL;
            }
            else
            {
                if (pNode == pNode->GetParent()->m_pRight)
                {
                    pNode->GetParent()->SetRight(pSeek);
                }
                else
                {
                    pNode->GetParent()->SetLeft(pSeek);
                }
            }
            delete pNode;
            m_lCount--;
            return (ResultData);
        }
    }
    UnlinkOneBottomNode(pNode);     // inlined in the binary (0x00422860)
    return (ResultData);
}

// @ 0x00422D20 - detaches the leaf from its parent (no parent: m_pHead = NULL), counts, deletes and zeroes the
// reference. m_lCount-- BEFORE the delete.
template <class T, class S>
void CBTree<T, S>::UnlinkOneBottomNode(CBNode<T, S>*& pNode)
{
    if (pNode->GetParent())
    {
        if (pNode->GetParent()->GetLeft() == pNode)
        {
            pNode->GetParent()->m_pLeft = NULL;
        }
        else
        {
            pNode->GetParent()->m_pRight = NULL;
        }
    }
    else
    {
        m_pHead = NULL;
    }

    m_lCount--;
    delete pNode;
    pNode = NULL;
}

// @ 0x0043EF70 - empties the tree: RemoveFrom(m_pHead), m_pHead = NULL, m_lCount = 0.
//
// The binary inlines the head's RemoveFrom and its RemoveNode; hence the redundant writes in the
// .asm (m_lCount-- followed by m_lCount = 0, m_pHead = NULL twice) and, in the two-children branch
// (unreachable after the recursion), the head that is left without a delete (leak in the original) - the
// same that this 5.2 form does.
template <class T, class S>
void CBTree<T, S>::RemoveAll(void)
{
    if (m_pHead != NULL)
    {
        RemoveFrom(m_pHead);
        m_pHead = NULL;
    }
    m_lCount = 0;
}

// @ 0x00422C30 - deletes the subtree in post-order (in the binary with RemoveNode(pNode) inlined; the
// reference is the parameter itself). After the recursion the node normally has no children anymore.
template <class T, class S>
void CBTree<T, S>::RemoveFrom(CBNode<T, S>* pNode)
{
    if (pNode->GetLeft() != NULL)
    {
        RemoveFrom(pNode->GetLeft());
    }

    if (pNode->GetRight() != NULL)
    {
        RemoveFrom(pNode->GetRight());
    }

    RemoveNode(pNode);
}

C_ASSERT(sizeof(CBNode<int, int>) == 0x14);
C_ASSERT(sizeof(CBTree<int, int>) == 0x10);
