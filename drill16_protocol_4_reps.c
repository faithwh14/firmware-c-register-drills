/******************************************************************************
 *  drill16_protocol_4_reps.c
 *  Drill 16 — protocol pattern, 3 reps at home (R12 trace is done at work)
 *
 *    REP 1 : Two instances, one code          (This -> BASE_CR -> Private)
 *    REP 3 : Two protocols, one private, list (+ signature check)
 *    REP 5 : Binding rep                      (Install -> Locate -> Supported)
 *
 *  Change REP to choose which rep compiles. Only one main() is ever built.
 ******************************************************************************/
#define REP 1

#include <stdio.h>
#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

/* ============================================================
 * [1] PRELUDE — types + markers
 * ============================================================ */
typedef uint8_t     UINT8;
typedef uint16_t    UINT16;
typedef uint32_t    UINT32;
typedef uint64_t    UINT64;
typedef uintptr_t   UINTN;
typedef bool        BOOLEAN;
typedef void        VOID;

#define IN
#define OUT
#define OPTIONAL

#define TRUE    1
#define FALSE   0

#define DEBUG_ERROR(...)    do { printf("DEBUG ERROR: "); printf(__VA_ARGS__); printf("\n"); } while (0)

#define CHECK(name, expected, actual)                                              \
    do {                                                                           \
        if ((expected) == (actual)) {                                              \
            printf("PASS %s\n", (name));                                           \
        } else {                                                                   \
            printf("FAIL %s exp=0x%llX got=0x%llX\n", (name),                      \
                   (unsigned long long)(expected), (unsigned long long)(actual));  \
        }                                                                          \
    } while (0)

/* ============================================================
 * [2] EFI_STATUS
 * ============================================================ */
typedef enum {
    EFI_SUCCESS             = 0,
    EFI_INVALID_PARAMETER   = 2,
    EFI_NOT_FOUND           = 14
} EFI_STATUS;

#define EFI_ERROR(x)        ((x) != EFI_SUCCESS)

/* ============================================================
 * [3] BASE_CR / CR
 *   Private = (byte address of Record) - offsetof(TYPE, Field)
 * ============================================================ */
#define BASE_CR(Record, Type, Field)    ((Type *)((UINT8 *)(Record) - offsetof(Type, Field)))


/* ############################################################################
 *  REP 1 — TWO INSTANCES, ONE CODE                         (your code, fixed)
 * ##########################################################################*/
#if REP == 1

/* [4] PROTOCOL */
typedef struct _MY_NIC_PROTOCOL MY_NIC_PROTOCOL;

typedef EFI_STATUS (*MY_NIC_GET_MAC_LOW)(IN MY_NIC_PROTOCOL *This, OUT UINT32  *MacLow);
typedef EFI_STATUS (*MY_NIC_IS_LINK_UP) (IN MY_NIC_PROTOCOL *This, OUT BOOLEAN *Up);
typedef EFI_STATUS (*MY_NIC_IS_FULL)    (IN MY_NIC_PROTOCOL *This, OUT BOOLEAN *Full);

struct _MY_NIC_PROTOCOL {
    MY_NIC_GET_MAC_LOW  GetMacLow;
    MY_NIC_IS_LINK_UP   IsLinkUp;
    MY_NIC_IS_FULL      IsFull;
};

/* [5] PRIVATE DATA */
typedef struct _MY_PRIVATE_DATA {
    UINT32              MacLow;
    UINT8               Flags;
    MY_NIC_PROTOCOL     Proto;
} MY_PRIVATE_DATA;

/* [6] TestBit */
#define NIC_FLAG_LINK_UP_BIT    0
#define NIC_FLAG_FULL_DUP_BIT   1

BOOLEAN TestBit(IN UINT8 Value, IN UINT8 Bit) {
    return ((Value >> Bit) & 1u);
}

/* [7] THE 3 FUNCTIONS */
MY_PRIVATE_DATA *NicFromProto(IN MY_NIC_PROTOCOL *This) {
    return BASE_CR(This, MY_PRIVATE_DATA, Proto);
}

EFI_STATUS NicGetMacLow(IN MY_NIC_PROTOCOL *This, OUT UINT32 *Out) {
    if (This == NULL || Out == NULL) {
        return EFI_INVALID_PARAMETER;
    }
    MY_PRIVATE_DATA *Private = NicFromProto(This);
    *Out = Private->MacLow;
    return EFI_SUCCESS;
}

EFI_STATUS NicIsLinkUp(IN MY_NIC_PROTOCOL *This, OUT BOOLEAN *IsLinkUp) {
    if (This == NULL || IsLinkUp == NULL) {
        return EFI_INVALID_PARAMETER;
    }
    MY_PRIVATE_DATA *Private = NicFromProto(This);
    *IsLinkUp = TestBit(Private->Flags, NIC_FLAG_LINK_UP_BIT);
    return EFI_SUCCESS;
}

EFI_STATUS NicIsFull(IN MY_NIC_PROTOCOL *This, OUT BOOLEAN *IsFull) {
    if (This == NULL || IsFull == NULL) {
        return EFI_INVALID_PARAMETER;
    }
    MY_PRIVATE_DATA *Private = NicFromProto(This);
    *IsFull = TestBit(Private->Flags, NIC_FLAG_FULL_DUP_BIT);
    return EFI_SUCCESS;
}

/* [8] INSTANCES — same 3 functions */
MY_PRIVATE_DATA NIC0 = {0x11223344, 0x03, {NicGetMacLow, NicIsLinkUp, NicIsFull}};
MY_PRIVATE_DATA NIC1 = {0xAABBCCDD, 0x80, {NicGetMacLow, NicIsLinkUp, NicIsFull}};

void PrintProtoInfo(IN MY_NIC_PROTOCOL *Proto) {
    EFI_STATUS  Status;
    UINT32      MacLow;
    BOOLEAN     LinkUp;
    BOOLEAN     Full;

    Status = Proto->GetMacLow(Proto, &MacLow);
    if (EFI_ERROR(Status)) { DEBUG_ERROR("GetMacLow failed, status=%d", Status); return; }
    Status = Proto->IsLinkUp(Proto, &LinkUp);
    if (EFI_ERROR(Status)) { DEBUG_ERROR("IsLinkUp failed, status=%d", Status);  return; }
    Status = Proto->IsFull(Proto, &Full);
    if (EFI_ERROR(Status)) { DEBUG_ERROR("IsFull failed, status=%d", Status);    return; }

    printf("MacLow=0x%08X  LinkUp=%s  Full=%s\n",
           MacLow, LinkUp ? "UP" : "DOWN", Full ? "FULL" : "NOT FULL");
}

int main(void)
{
    /* [9] CONSUMER — sees only P0, P1 */
    MY_NIC_PROTOCOL *P0 = &NIC0.Proto;
    MY_NIC_PROTOCOL *P1 = &NIC1.Proto;

    PrintProtoInfo(P0);
    PrintProtoInfo(P1);

    /* [10] PREDICT — your predictions kept as written; run and read any FAIL */
    EFI_STATUS  Status;
    BOOLEAN     b;
    UINT32      x;

    Status = P0->IsFull(P0, &b);
    CHECK("[1] P0->IsFull(P0) b", TRUE, b);

    Status = P1->IsLinkUp(P1, &b);
    CHECK("[2] P1->IsLinkUp(P1) b", TRUE, b);              /* your prediction */

    Status = P0->GetMacLow(P1, &x);
    CHECK("[3] P0->GetMacLow(P1) x", 0x11223344, x);       /* your prediction — the trap */

    Status = P0->IsLinkUp(NULL, &b);
    CHECK("[4] P0->IsLinkUp(NULL) status", EFI_INVALID_PARAMETER, Status);

    return 0;
}
#endif /* REP == 1 */


/* ############################################################################
 *  REP 3 — TWO PROTOCOLS, ONE PRIVATE, IN A LIST  (+ signature)
 *  Spec comments only — you write every line.
 * ##########################################################################*/
#if REP == 3

/* ============================================================
 * [11] CR(Record, Type, Field, TestSignature)
 *   BASE_CR first, then compare ->Signature with TestSignature
 *   match -> pointer, mismatch -> NULL
 *   (4th parameter must NOT be named Signature — why?)
 * ============================================================ */
#define BASE_CR(Record, Type, Field)    ((Type*)((UINT8*)(Record) - offsetof(Type, Field)))

#define CR(Record, Type, Field, TestSignature)                      \
    ((BASE_CR(Record, Type, Field)->Signature == (TestSignature))   \
    ? BASE_CR(Record, Type, Field): NULL)

/* ============================================================
 * [12] SIGNATURE_32(A, B, C, D)
 *   A -> bits 7:0,  B -> 15:8,  C -> 23:16,  D -> 31:24
 *   #define NIC_SIG  SIGNATURE_32('N','I','C','P')
 * ============================================================ */
#define SIGNATURE_32(A, B, C, D)    ((UINT32)A | ((UI(NT32)(B) << 8) | )    \
                                    ((UINT32)(C) << 16) | ((UINT32)(D) << 24))
#define NIC_SIG                    SIGNATURE_32('N', 'I', 'C', 'P')

/* ============================================================
 * [13] LIST_ENTRY
 *   struct _LIST_ENTRY { ForwardLink, BackLink }  (both LIST_ENTRY *)
 *   InitListHead(Head)      -> Head points to itself both ways
 *   InsertTail(Head, Entry) -> Entry goes just before Head
 * ============================================================ */
typedef struct _LIST_ENTRY {
    struct _LIST_ENTRY* ForwardList;
    struct _LIST_ENTRY* BackList;
} LIST_ENTRY;

void InitListHead(LIST_ENTRY* Head) {
    Head->ForwardList = Head;
    Head->BackList = Head;
}

void InsertTail(LIST_ENTRY* Head, LIST_ENTRY* Entry) {
    Entry->ForwardList = Head;
    Entry->BackList = Head->BackList;
    Head->BackList->ForwardList = Entry;
    Head->BackList = Entry;
}

/* ============================================================
 * [14] PROTOCOLS
 *   MY_NIC_PROTOCOL   : GetMacLow (IN This, OUT UINT32 *MacLow)
 *   MY_DIAG_PROTOCOL  : SelfTest  (IN This, OUT UINT8  *Result)
 * ============================================================ */
typedef struct _MY_NIC_PROTOCOL     MY_NIC_PROTOCOL;
typedef struct _MY_DIAG_PROTOCOL    MY_DIAG_PROTOCOL;

typedef EFI_STATUS (*MY_NIC_GET_MAC_LOW)    (IN MY_NIC_PROTOCOL* This, OUT UINT32* MacLow);
typedef EFI_STATUS (*MY_DIAG_SELF_TEST)     (IN MY_DIAG_PROTOCOL* This, OUT UINT8* Result);

struct _MY_NIC_PROTOCOL {
    MY_NIC_GET_MAC_LOW GetMacLow;
};

struct _MY_DIAG_PROTOCOL {
    MY_DIAG_SELF_TEST SelfTest;
};

/* ============================================================
 * [15] PRIVATE DATA  (Signature FIRST)
 *   Signature  UINT32
 *   MacLow     UINT32
 *   Flags      UINT8          bit7 = Error
 *   Link       LIST_ENTRY
 *   Proto      MY_NIC_PROTOCOL    embedded
 *   Diag       MY_DIAG_PROTOCOL   embedded
 * ============================================================ */
typedef struct _MY_PRIVATE_DATA {
    UINT32              Signature;
    UINT32              MacLow;
    UINT8               Flags;      // BIT7 = Error
    LIST_ENTRY          Link;
    MY_NIC_PROTOCOL     Proto;
    MY_DIAG_PROTOCOL    Diag;
} MY_PRIVATE_DATA;

// #define BIT(n)                              (1u << (n))
#define MY_PRIVATE_DATA_FLAG_ERROR_BIT      7
/* ============================================================
 * [16] FROM-HELPERS  (use CR -> NULL on bad signature)
 *   NicFromProto(This) -> Private   via Proto
 *   NicFromDiag(This)  -> Private   via Diag
 *   NicFromLink(Link)  -> Private   via Link
 * ============================================================ */
// MY_PRIVATE_DATA* GetPrivateFromNic(IN MY_NIC_PROTOCOL* This, IN UINT32 Signature) {
//     return CR(This, MY_PRIVATE_DATA, Proto, Signature);
// 
// MY_PRIVATE_DATA* GetPrivateFromDiag(IN MY_DIAG_PROTOCOL* This, IN UINT32 Signature) {
//     return CR(This, MY_PRIVATE_DATA, Diag, Signature);
// }

#define NIC_PRIVATE_DATA_FROM_LIST_ENTRY(a)   CR(a, MY_PRIVATE_DATA, Link, NIC_SIG)
#define NIC_PRIVATE_DATA_FROM_MY_NIC_PROTOCOL(a)   CR(a, MY_PRIVATE_DATA, Proto, NIC_SIG)
#define NIC_PRIVATE_DATA_FROM_MY_DIAG_PROTOCOL(a)   CR(a, MY_PRIVATE_DATA, Diag, NIC_SIG)

EFI_STATUS NicFromProto(IN MY_NIC_PROTOCOL* This, OUT MY_PRIVATE_DATA** Out) {
    if (This == NULL || Out == NULL) {
        return EFI_INVALID_PARAMETER;
    }

    if ((*Out = NIC_PRIVATE_DATA_FROM_MY_NIC_PROTOCOL(This)) == NULL) {
        return EFI_NOT_FOUND;
    }
    return EFI_SUCCESS;
}

EFI_STATUS NicFromDiag(IN MY_DIAG_PROTOCOL* This, OUT MY_PRIVATE_DATA** Out) {
    if (This == NULL || Out == NULL) {
        return EFI_INVALID_PARAMETER;
    }

    if ((*Out = NIC_PRIVATE_DATA_FROM_MY_DIAG_PROTOCOL(This)) == NULL) {
        return EFI_NOT_FOUND;
    }
    return EFI_SUCCESS;
}

EFI_STATUS NicFromLink(IN LIST_ENTRY* This, OUT MY_PRIVATE_DATA** Out) {
    if (This == NULL || Out == NULL) {
        return EFI_INVALID_PARAMETER;
    }

    if ((*Out = NIC_PRIVATE_DATA_FROM_LIST_ENTRY(This)) == NULL) {
        return EFI_NOT_FOUND;
    }
    return EFI_SUCCESS;
}

BOOLEAN TestBit(IN UINT8 Reg, IN UINT8 Bit) {
    return ((Reg >> Bit) & 1u);
}

/* ============================================================
 * [17] FUNCTIONS
 *   NicGetMacLow : guard -> NicFromProto -> NULL? INVALID -> *OUT
 *   NicSelfTest  : guard -> NicFromDiag  -> Result = bit7 ? 0xEE : 0x00
 * ============================================================ */
EFI_STATUS NicGetMacLow(IN MY_NIC_PROTOCOL* This, OUT UINT32* MacLow) {
    EFI_STATUS          status;
    MY_PRIVATE_DATA*    Private;
    if (MacLow == NULL) {
        return EFI_INVALID_PARAMETER;
    }
    
    status = NicFromProto(This, &Private);
    if (status != EFI_SUCCESS) {
        return status;
    }
    
    *MacLow = Private->MacLow;
    
    return EFI_SUCCESS;
}

EFI_STATUS NicSelfTest(IN MY_DIAG_PROTOCOL* This, OUT UINT8* Result) {
    EFI_STATUS          status;
    MY_PRIVATE_DATA*    Private;
    
    if (Result == NULL) {
        return EFI_INVALID_PARAMETER;
    }
    
    status = NicFromDiag(This, &Private);
    if (status != EFI_SUCCESS) {
        return status;
    }
    
    *Result = TestBit(Private->Flags, MY_PRIVATE_DATA_FLAG_ERROR_BIT)
                        ? 0xEE : 0x00;

    return EFI_SUCCESS;
}

/* ============================================================
 * [18] INSTANCES                                   -> GLOBALS
 *   NIC0 : Signature NIC_SIG, MacLow 0x11223344, Flags 0x00
 *   NIC1 : Signature NIC_SIG, MacLow 0xAABBCCDD, Flags bit7 set
 *   BAD  : Signature NOT NIC_SIG, MacLow 0xDEADBEEF, Flags 0x00
 *   Link  : zero for now, InsertTail fills it later (in main)
 *   Proto : { NicGetMacLow }      Diag : { NicSelfTest }
 *   BAD never goes in the list: it only exists to make CR give NULL
 * ============================================================ */
#define BIT(n)      (1u << (n))

// LIST_ENTRY Link;
// // InitListHead(&Link);
// // InsertTail();

// MY_NIC_PROTOCOL Proto = {NicGetMacLow};
// MY_DIAG_PROTOCOL Diag = {NicSelfTest};

MY_PRIVATE_DATA NIC0 = {NIC_SIG, 0x11223344, 0x00, {NULL, NULL}, {NicGetMacLow}, {NicSelfTest}};
MY_PRIVATE_DATA NIC1 = {NIC_SIG, 0xAABBCCDD, BIT(7), {NULL, NULL}, {NicGetMacLow}, {NicSelfTest}};
MY_PRIVATE_DATA BAD = {0, 0xDEADBEEF, 0x00, {NULL, NULL}, {NicGetMacLow}, {NicSelfTest}};

/* ============================================================
 * [19] LIST HEAD
 *   GLOBAL   : LIST_ENTRY gNicList;   (the head, not inside a private)
 *   IN main(): InitListHead(&gNicList)            <- first line of main
 *              InsertTail(&gNicList, &NIC0.Link)
 *              InsertTail(&gNicList, &NIC1.Link)
 *   result   : head -> NIC0.Link -> NIC1.Link -> head  (circular)
 * ============================================================ */
LIST_ENTRY gNicList;
 

/* ============================================================
 * [20] WALK                                        -> FUNCTION
 *   UINTN WalkList(VOID)          returns Count, called from main
 *   (a for loop can't sit outside a function in C)
 *
 *   locals at the top : LIST_ENTRY *Link, EFI_STATUS Status,
 *                       MY_PRIVATE_DATA *Private, MacLow, Result, Count
 *   for  start : Link = gNicList.ForwardList
 *        stop  : Link == &gNicList        (address of the head)
 *        step  : Link = Link->ForwardList
 *   each node  : NicFromLink(Link, ...)  -> EFI_ERROR? continue
 *                GetMacLow via Private->Proto -> EFI_ERROR? continue
 *                SelfTest  via Private->Diag  -> EFI_ERROR? continue
 *                print "Node %d  MacLow=0x%08X  SelfTest=0x%02X"
 *                Count++
 *   return Count
 * ============================================================ */
UINTN WalkList(VOID) {
    UINTN Count = 0;
    // while (gNicList.ForwardList != &gNicList) {
    LIST_ENTRY* Link;
    for (Link = gNicList.ForwardList; Link != &gNicList; Link = Link->ForwardList)
        EFI_STATUS          Status;
        MY_PRIVATE_DATA*    Private;
        UINT32              MacLow;
        UINT8               Result;
        
        Status = NicFromLink(Link, &Private);
        if (EFI_ERROR(Status)) { DEBUG_ERROR("...")); continue; }
        
        Status = Private->Proto.GetMacLow(&Private->Proto, &MacLow);
        if (EFI_ERROR(Status)) { DEBUG_ERROR("...")); continue; }
        
        Status = Private->Diag.SelfTest(&Private->Diag, &Result);
        if (EFI_ERROR(Status)) { DEBUG_ERROR("...")); continue; }
        
        printf("Node %1u MacLow=0x%08X SelfTest=0x%02X\n", (unsigned long)Count, MacLow, Result);
        
        Count++;
        // gNicList = gNicList.ForwardList;
    }
    
    return Count;
}

/* ============================================================
 * [21] CROSS-PROTOCOL HOP  (Diag pointer -> NIC protocol)
 *   FUNCTION (above main):
 *     MY_NIC_PROTOCOL *DiagToNic(IN MY_DIAG_PROTOCOL *Diag)
 *       Diag -> NicFromDiag -> Private -> return &Private->Proto
 *       fail -> return NULL
 *
 *   IN main() (after the walk):
 *     1. D1  = &NIC1.Diag          <- only place NIC1 is named
 *     2. Nic = DiagToNic(D1)       -> NULL? print error
 *     3. Status = Nic->GetMacLow(Nic, &x) -> EFI_ERROR? print error
 *     4. print x
 * ============================================================ */
 MY_NIC_PROTOCOL* DiagToNic(IN MY_DIAG_PROTOCOL* Diag) {
    //  MY_PRIVATE_DATA* Private = CR(Diag, MY_PRIVATE_DATA, Diag, NIC_SIG);
    EFI_STATUS Status;
    MY_PRIVATE_DATA* Private;
    
    Status = NicFromDiag(Diag, &Private);
    if (EFI_ERROR(Status)) {
        return NULL;
    }
    
    return &Private->Proto;
 }

/* ============================================================
 * [22] main()  — steps in order
 *   1. InitListHead + 2x InsertTail                 ([19])
 *   2. Count = WalkList()                           ([20])
 *   3. hop D1 -> Nic -> GetMacLow                   ([21])
 *   4. CHECKs below — write each ? on paper BEFORE you run
 *   5. return 0
 *
 *   CHECK("[1] NIC_SIG value",          ?, NIC_SIG)
 *        'N'=0x4E 'I'=0x49 'C'=0x43 'P'=0x50, A -> bits 7:0 ... D -> 31:24
 *   CHECK("[2] list Count",             ?, Count)
 *   CHECK("[3] hop D1 -> MacLow",       ?, x)
 *   CHECK("[4] D1 SelfTest Result",     ?, Result)   D1->SelfTest(D1, ...)
 *   CHECK("[5] BAD GetMacLow status",   ?, Status)   via &BAD.Proto
 *   CHECK("[6] GetMacLow(NULL) status", ?, Status)
 *   CHECK("[7] offsetof Link",          ?, offsetof(MY_PRIVATE_DATA, Link))
 *   CHECK("[8] offsetof Proto",         ?, offsetof(MY_PRIVATE_DATA, Proto))
 *   CHECK("[9] offsetof Diag",          ?, offsetof(MY_PRIVATE_DATA, Diag))
 * ============================================================ */
int main(void) {
    InitListHead(&gNicList);
    InsertTail(&gNicList, &NIC0.Link);
    InsertTail(&gNicList, &NIC1.Link);
    
    UINTN Count = WalkList();
    
    MY_DIAG_PROTOCOL* D1 = &NIC1.Diag;
    UINT32 MacLow;
    
    MY_NIC_PROTOCOL* Proto;
    
    Proto= DiaToNic(D1);
    if (Proto == NULL) { DEBUG_ERROR("DiagToNic failed"); return 1; }
    
    EFI_STATUS  MC_Status = Proto->GetMacLow(Proto, &MacLow);
    
    UINT8 Result;
    EFI_STATUS RS_Status;
    RS_Status = D1->SelfTest(D1, &Result);
    
    EFI_STATUS BAD_Status;
    BAD_Status = BAD.Proto.GetMacLow(&BAD.Proto, &MacLow);
    
    CHECK("[1] NIC_SIG value", 0x5043494E, NIC_SIG);
    // CHECK("[2] list Count", 2, Count);
    // CHECK("[3] hop D1 -> MacLow", 0xAABBCCDD, MacLow);
    CHECK("[4] D1 SelfTest Result", 0xEE, Result);
    CHECK("[5] BAD GetMacLow Status", EFI_NOT_FOUND, BAD_Status);
    CHECK("[6] GetMacLow(NULL) Status", EFI_INVALID_PARAMETER, Proto->GetMacLow(NULL, NULL));
    CHECK("[7] offsetof Link", 0x10, offsetof(MY_PRIVATE_DATA, Link));
    CHECK("[8] offsetof Proto", 0x20, offsetof(MY_PRIVATE_DATA, Proto));
    CHECK("[9] offsetof Diag", 0x28, offsetof(MY_PRIVATE_DATA, Diag));
    
    return 0;
}
/* ============================================================
 * [23] ANSWER IN A COMMENT  (no code)
 *   Q: why must CR's 4th parameter NOT be named Signature?
 *      hint: expand ->Signature by hand when the parameter is Signature
 * ============================================================ */

# endif  // REP 3


/* ############################################################################
 *  REP 5 — BINDING REP              (Install -> Locate -> Supported)
 *  Spec comments only — you write every line.
 *  Mini handle database in plain C, same shape as Boot Services.
 * ##########################################################################*/
#if REP == 5

/* ============================================================
 * [24] TYPES + EXTRA STATUS                        -> GLOBALS
 *   #define, cast to EFI_STATUS:
 *     EFI_UNSUPPORTED      3
 *     EFI_ALREADY_STARTED  20
 *   EFI_GUID   : UINT32 Data1, UINT16 Data2, UINT16 Data3, UINT8 Data4[8]
 *   EFI_HANDLE : VOID *
 *   CompareGuid(A, B) -> BOOLEAN       FUNCTION, memcmp of sizeof(EFI_GUID)
 *   3 GUIDs (any values, all different):
 *     gMyPciIoGuid, gMyNicGuid, gMyBindingGuid
 * ============================================================ */

typedef enum _EFI_STATUS {
    EFI_UNSUPPORTED     : 3,
    EFI_ALREADY_STARTED : 20
} EFI_STATUS;

typedef struct _EFI_GUID {
    UINT32  Data1;
    UINT16  Data2;      // 0x04
    UINT16  Data3;      // 0x06
    UINT8   Data4[8];   // 0x08
}   EFI_GUID;           // 0x10

typedef VOID* EFI_HANDLE;

BOOLEAN CompareGuid(IN EFI_GUID* A, IN EFI_GUID* B) {

    // UINT8 ret = Memcmp(A, B, sizeof(EFI_GUID));
    // if (ret != 0) {
    //     return FALSE;
    // }
    // return TRUE;
    
    return (memcmp(A, B, sizeof(EFI_GUID)) == 0);
}

EFI_GUID gMyPciIoGuid = {0xABCDABCD, 0xABCD, 0xABCD,
    {0xAB, 0xAB, 0xAB, 0xAB, 0xAB, 0xAB, 0xAB, 0xAB}
};
EFI_GUID gMyNicGuid = {0x12345678, 0x1234, 0x1234,
    {0x12, 0x12, 0x12, 0x12, 0x12, 0x12, 0x12, 0x12}
};
EFI_GUID gMyBindingGuid = {0xABCD1234, 0xAB12, 0xAB12,
    {0xA1, 0xA1, 0xA1, 0xA1, 0xA1, 0xA1, 0xA1, 0xA1}
};

/* ============================================================
 * [25] HANDLE DATABASE                             -> GLOBALS
 *   entry : { EFI_HANDLE Handle; EFI_GUID Guid; VOID *Interface; }
 *   gDb[8], gDbCount
 *   handle pool : UINT8 gHandlePool[4], gHandleCount
 *                 new handle = &gHandlePool[gHandleCount++]
 *                 (a handle is only a unique address)
 * ============================================================ */
typedef struct _HANDLE_DATABASE {
    EFI_HANDLE  Handle;
    EFI_GUID    Guid;
    VOID*       Interface;
} HANDLE_DATABASE;

HANDLE_DATABASE gDb[8];
UINTN gDbCount = 0;

UINT8 gHandlePool[4];
UINTN gHandleCount = 0;

/* ============================================================
 * [26] INSTALL                                     -> FUNCTION
 *   EFI_STATUS Install(IN OUT EFI_HANDLE *Handle, IN EFI_GUID *Guid,
 *                      IN VOID *Interface)
 *   Handle or Guid NULL          -> EFI_INVALID_PARAMETER
 *   *Handle == NULL              -> new handle, write it back
 *   Guid already on *Handle      -> EFI_INVALID_PARAMETER
 *   add entry to gDb             -> EFI_SUCCESS
 * ============================================================ */
Typedef EFI_STATUS (*EFI_INSTALL)(IN OUT EFI_Handle* Handle, IN EFI_GUID * Guid, IN VOID* Interface);

EFI_STATUS
Install(
    IN OUT EFI_HANDLE*  Handle,
    IN EFI_GUID*        Guid,
    IN VOID*            Interface
) {
    UINTN it;
    
    if (Handle == NULL || Guid == NULL) {
        return EFI_INVALID_PARAMETER;
    }
    
    if (gDbCount >= sizeof(gDb) / sizeof(gDb[0])) {
        return EFI_INVALID_PARAMETER;
    }

    if (*Handle == NULL) {
        if (gHandleCount >= sizeof(gHandlePool) / sizeof(gHandlePool[0])) {
            return EFI_INVALID_PARAMETER;
        }
        *Handle = &gHandlePool[gHandleCount++];
    }

    // gHandlePool[gHandleCount] = {};
    
    for (it = 0; it < gDbCount; i++) {
        if ((gDb[it].Handle == *Handle) && CompareGuid(&gDb[it].Guid, Guid)) {
            return EFI_INVALID_PARAMETER;
        }
    }
    // gDb[gDbCount++] = {*Handle, *Guid, Interface};
    
    gDb[gDbCount].Handle = *Handle;
    gDb[gDbCount].Guid = *Guid;
    gDb[gDbCount].Interface = Interface;
    gDbCount++;
    
    return EFI_SUCCESS;
}

/* ============================================================
 * [27] LOCATE                                      -> 2 FUNCTIONS
 *   EFI_STATUS HandleProtocol(IN EFI_HANDLE Handle, IN EFI_GUID *Guid,
 *                             OUT VOID **Interface)
 *     found on this Handle -> SUCCESS,   not there -> EFI_UNSUPPORTED
 *   EFI_STATUS LocateProtocol(IN EFI_GUID *Guid, OUT VOID **Interface)
 *     first match anywhere -> SUCCESS,   none      -> EFI_NOT_FOUND
 * ============================================================ */
 EFI_STATUS
 HandleProtocol(
    IN EFI_HANDLE   Handle,
    IN EFI_GUID*    Guid,
    OUT VOID**      Interface
    )
{
    if (Handle == NULL || Guid == NULL || Interface == NULL) {
        return EFI_INVALID_PARAMETER;
    }
    
    INTN it;
    
    for (it = 0; it < gDbCount; it++) {
        // if (CompareGuid(&gDb[it].Guid, Guid) {
        if (gDb[it].Handle == Handle && CompareGuid(&gDb[it].Guid, Guid)) {
            *Interface = gDb[it].Interface;
            return EFI_SUCCESS;
        }
    }
    return EFI_UNSUPPORTED;
}

EFI_STATUS
LocateProtocol(
    IN EFI_GUID *   Guid,
    OUT VOID**      Interface
    )
{
    UINTN it;
    
        if (Guid == NULL || Interface == NULL) {
        return EFI_INVALID_PARAMETER;
    }
    
    for (it = 0; it < gDbCount; it++) {
        if (CompareGuid(&gDb[it].Guid, Guid)) {
            *Interface = gDb[it].Interface;
            return EFI_SUCCESS;
        }
    }
    
    return EFI_NOT_FOUND;
}

/* ============================================================
 * [28] SUPPORTED                                   -> GLOBALS + FUNCTION
 *   MY_PCI_IO     : plain data struct { UINT16 VendorId; UINT8 ClassCode; }
 *                   DEV0 = { 0x8086, 0x02 }   Intel NIC
 *                   DEV1 = { 0x8086, 0x01 }   Intel storage
 *   MY_BINDING_PROTOCOL : { Supported }    (one function pointer)
 *   EFI_STATUS Supported(IN MY_BINDING_PROTOCOL *This,
 *                        IN EFI_HANDLE Controller)
 *     1. HandleProtocol(Controller, PciIo) fails    -> EFI_UNSUPPORTED
 *     2. VendorId != 0x8086 or ClassCode != 0x02    -> EFI_UNSUPPORTED
 *     3. HandleProtocol(Controller, Nic) succeeds   -> EFI_ALREADY_STARTED
 *     4.                                            -> EFI_SUCCESS
 *   Supported only READS — it never installs anything
 * ============================================================ */
typedef struct _MY_PCI_IO {
    UINT16  VendorId;
    UINT8   ClassCode;
} MY_PCI_IO;

MY_PCI_IO DEV0 = { 0x8086, 0x02 };
MY_PCI_IO DEV1 = { 0x8086, 0x01 };

typedef struct _MY_BINDING_PROTOCOL MY_BINDING_PROTOCOL;

typedef EFI_STATUS (*MY_SUPPORTED)(
    IN MY_BINDING_PROTOCOL* This,
    IN EFI_HANDLE           Controller
);

struct _MY_BINDING_PROTOCOL {
    MY_SUPPORTED Supported;  
};

EFI_STATUS
Supported(
    IN MY_BINDING_PROTOCOL* This,
    IN EFI_HANDLE           Controller
    )
{
    EFI_STATUS  Status;
    MY_PCI_IO*  PciIo;
    VOID*       Nic;
    
    if (This == NULL) {
        return EFI_INVALID_PARAMETER;
    }
    
    Status = HandleProtocol(Controller, &gMyPciIoGuid, (VOID**)&PciIo);
    if (EFI_ERROR(Status)) {
        return EFI_UNSUPPORTED;
    }
    
    if (PciIo->VendorId != 0x8086 || PciIo->ClassCode != 0x02) {
        return EFI_UNSUPPORTED;
    }
    
    Status = HandleProtocol(Controller, &gNicGuid, &Nic);
    if (!EFI_ERROR(Status)) {
        return EFI_ALREADY_STARTED;
    }
    
    return EFI_SUCCESS;
}


/* ============================================================
 * [29] main()  — steps in order
 *   1. H0 = NULL, Install PciIo &DEV0      -> new handle
 *   2. H1 = NULL, Install PciIo &DEV1      -> new handle
 *   3. Img = NULL, Install Binding &gBinding -> new handle
 *   4. LocateProtocol(Binding) -> Bd
 *   5. Bd->Supported(Bd, H0), Bd->Supported(Bd, H1), print both
 *   6. Install Nic on H0 (any non-NULL pointer)  <- pretend Start ran
 *   7. CHECKs below — write each ? on paper BEFORE you run
 *   8. return 0
 *
 *   CHECK("[1] Supported(H0)",                 ?, ...)   before step 6
 *   CHECK("[2] Supported(H1)",                 ?, ...)
 *   CHECK("[3] LocateProtocol(Nic) before 6",  ?, ...)
 *   CHECK("[4] Install PciIo on H0 again",     ?, ...)
 *   CHECK("[5] Supported(H0) after step 6",    ?, ...)
 *   CHECK("[6] HandleProtocol(H1, Nic)",       ?, ...)
 *
 *   ORDER TO REMEMBER:  GUID -> Database -> Install -> Locate -> Supported
 * ============================================================ */

#endif /* REP == 5 */
