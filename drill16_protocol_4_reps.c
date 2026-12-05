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

#define CR(Record, Type, Field, TestSignature)                  \
    ((BASE_CR(Record, Type, Field)->Signature == TestSignature)   \
    ? BASE_CR(Record, Type, Field): NULL)

/* ============================================================
 * [12] SIGNATURE_32(A, B, C, D)
 *   A -> bits 7:0,  B -> 15:8,  C -> 23:16,  D -> 31:24
 *   #define NIC_SIG  SIGNATURE_32('N','I','C','P')
 * ============================================================ */
#define SIGNATURE_32(A, B, C, D)      {A, B, C, D}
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


# endif  // REP 3
