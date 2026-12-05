#include <stdio.h>
#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#include <memory.h>

/* ============================================================
 * [1] PRELUDE — types + markers
 *   UINT8 UINT16 UINT32 UINT64 UINTN BOOLEAN VOID
 *   TRUE = 1, FALSE = 0
 *   IN  OUT  OPTIONAL   -> empty macros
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

#define DEBUG_ERROR(...)      do { printf("DEBUG ERROR : "); printf(__VA_ARGS__); printf("\n"); } while (0)

#define CHECK(name, expected, actual)                                                   \
    do {                                                                                \
        if ((expected) == (actual)) {                                                   \      
            printf("PASS %s\n", (name));                                                \
        } else {                                                                        \
            printf("FAIL %s exp=0x%11X got=0x%11X\n", (name),                           \
                    (unsigned long long)(expected), (unsigned long long)(actual));      \
        }                                                                               \
    } while (0)                                                                         \

/* ============================================================
 * [2] EFI_STATUS
 *   EFI_SUCCESS = 0, EFI_INVALID_PARAMETER = 2, EFI_NOT_FOUND = 14
 * ============================================================ */
typedef enum {
    EFI_SUCCESS             = 0,
    EFI_INVALID_PARAMETER   = 2,
    EFI_NOT_FOUND           = 14
} EFI_STATUS;

#define IS_EFI_ERROR(x)     (x != EFI_SUCCESS ? 1 : 0)
/* ============================================================
 * [3] BASE_CR(Record, TYPE, Field)
 *   Record = address of Field inside a TYPE
 *   Result = address of the TYPE that contains it
 *   Math:  Private = (byte address of Record) - offsetof(TYPE, Field)
 * ============================================================ */
#define BASE_CR(Record, Type, Field)        ((Type*)((UINT8*)(Record) - offsetof(Type, Field)))
#define CR(Record, Type, Field, Signature)  (((BASE_CR(Record, Type, Field)->Signature == Signature) ? BASE_CR(Record, Type, Field) : NULL))

/* ============================================================
 * [4] PROTOCOL — what consumers see
 *   a) forward-declare:  typedef struct _MY_NIC_PROTOCOL MY_NIC_PROTOCOL;
 *   b) 3 function-pointer typedefs, all return EFI_STATUS:
 *        GetMacLow (IN This, OUT UINT32  *MacLow)
 *        IsLinkUp  (IN This, OUT BOOLEAN *Up)
 *        IsFull    (IN This, OUT BOOLEAN *Full)
 *   c) struct _MY_NIC_PROTOCOL { 3 function pointers }
 * ============================================================ */
typedef struct _MY_NIC_PROTOCOL MY_NIC_PROTOCOL;

typedef EFI_STATUS (*MY_NIC_GET_MAC_LOW)    (IN MY_NIC_PROTOCOL* This, OUT UINT32 *MacLow);
typedef EFI_STATUS (*MY_NIC_IS_LINK_UP)     (IN MY_NIC_PROTOCOL* This, OUT BOOLEAN *Up);
typedef EFI_STATUS (*MY_NIC_IS_FULL)        (IN MY_NIC_PROTOCOL* This, OUT BOOLEAN *Full);

struct _MY_NIC_PROTOCOL {
    MY_NIC_GET_MAC_LOW GetMacLow;
    MY_NIC_IS_LINK_UP  IsLinkUp;
    MY_NIC_IS_FULL     IsFull;
};


/* ============================================================
 * [5] PRIVATE DATA — one per NIC
 *   MacLow  UINT32           low 4 bytes of MAC
 *   Flags   UINT8            bit0 LinkUp, bit1 FullDuplex, bit7 Error
 *   Proto   MY_NIC_PROTOCOL  EMBEDDED (not a pointer)
 * ============================================================ */
typedef struct _MY_PRIVATE_DATA {
    UINT32              MacLow;
    UINT8               Flags;
    MY_NIC_PROTOCOL     Proto;
} MY_PRIVATE_DATA;


/* ============================================================
 * [6] TestBit(Value, Bit) helper  -> TRUE / FALSE
 *   No magic numbers in the functions: name bit0 and bit1
 * ============================================================ */
BOOLEAN TestBit(IN UINT8 Value, IN UINT8 Bit) {
    return ((Value >> Bit) & 1u);
}


/* ============================================================
 * [7] THE 3 FUNCTIONS
 *   Step 1: This == NULL or OUT == NULL -> EFI_INVALID_PARAMETER
 *   Step 2: Private = BASE_CR(This, <private type>, Proto)
 *   Step 3: fill OUT from Private, return EFI_SUCCESS
 * ============================================================ */
#define NIC_FLAG_LINK_UP_BIT   0
#define NIC_FLAG_FULL_DUP_BIT  1

MY_PRIVATE_DATA* NicFromProto(IN MY_NIC_PROTOCOL* This) {
    return BASE_CR(This, MY_PRIVATE_DATA, Proto);
}

EFI_STATUS NicGetMacLow(IN MY_NIC_PROTOCOL* This, OUT UINT32* Out) {
    if (This == NULL || Out == NULL) {
        return EFI_INVALID_PARAMETER;
    }
    
    MY_PRIVATE_DATA* Private = NicFromProto(This);
    *Out = Private->MacLow;
    
    return EFI_SUCCESS;
}

EFI_STATUS NicIsLinkUp(IN MY_NIC_PROTOCOL* This, OUT BOOLEAN* IsLinkUp) {
    if (This == NULL || IsLinkUp == NULL) {
        return EFI_INVALID_PARAMETER;
    }
    
    MY_PRIVATE_DATA* Private = NicFromProto(This);
    *IsLinkUp = TestBit(Private->Flags, NIC_FLAG_LINK_UP_BIT);
    
    return EFI_SUCCESS;
}

EFI_STATUS NicIsFull(IN MY_NIC_PROTOCOL* This, OUT BOOLEAN* IsFull) {
    if (This == NULL || IsFull == NULL) {
        return EFI_INVALID_PARAMETER;
    }
    
    MY_PRIVATE_DATA* Private = NicFromProto(This);
    *IsFull = TestBit(Private->Flags, NIC_FLAG_FULL_DUP_BIT);
    
    return EFI_SUCCESS;
}


/* ============================================================
 * [8] INSTANCES — both Proto use the SAME 3 functions
 *   NIC0  MacLow 0x11223344  Flags 0x03
 *   NIC1  MacLow 0xAABBCCDD  Flags 0x80
 * ============================================================ */

// MY_NIC_PROTOCOL Proto0 = {NicGetMacLow, NicIsLinkUp, NicIsFull};
// MY_NIC_PROTOCOL Proto1;
// memcpy(&Proto1, &Proto0, sizeof(MY_NIC_PROTOCOL));

MY_PRIVATE_DATA NIC0 = {0x11223344, 0x03, {NicGetMacLow, NicIsLinkUp, NicIsFull}};
MY_PRIVATE_DATA NIC1 = {0xAABBCCDD, 0x80, {NicGetMacLow, NicIsLinkUp, NicIsFull}};


void PrintProtoInfo(IN MY_NIC_PROTOCOL* Proto) {
    EFI_STATUS  status;
    UINT32      MacLow;
    BOOLEAN     LinkUp;
    BOOLEAN     Full;

    status = Proto->GetMacLow(Proto, &MacLow);
    if (IS_EFI_ERROR(status)) {
        DEBUG_ERROR("GetMacLow is having problem!");
        return;
    }
    
    status = Proto->IsLinkUp(Proto, &LinkUp);
    if (IS_EFI_ERROR(status)) {
        DEBUG_ERROR("IsLinkUp is having problem!");
        return;
    }
    
    status = Proto->IsFull(Proto, &Full);
    if (IS_EFI_ERROR(status)) {
        DEBUG_ERROR("IsFull is having problem!");
        return;
    }

    printf("MacLow Info is: 0x%08X\n", MacLow);
    printf("LinkUp is: %s\n", LinkUp ? "UP" : "DOWN");
    printf("Full is: %s\n", Full ? "FULL" : "NOT FULL");
}

int main(void)
{
    /* ========================================================
     * [9] CONSUMER — sees ONLY  MY_NIC_PROTOCOL *P0, *P1
     *   Print MacLow / LinkUp / Full for P0 and P1
     * ======================================================== */
    MY_NIC_PROTOCOL* P0 = &NIC0.Proto;
    MY_NIC_PROTOCOL* P1 = &NIC1.Proto;
    
    
    PrintProtoInfo(P0);
    PrintProtoInfo(P1);

    /* ========================================================
     * [10] PREDICT on paper first, then run and compare
     *   P0->IsFull(P0, &b)       b = ?
     *   P1->IsLinkUp(P1, &b)     b = ?
     *   P0->GetMacLow(P1, &x)    x = ?   <- trap: whose data, why?
     *   P0->IsLinkUp(NULL, &b)   status = ?
     * ======================================================== */
    EFI_STATUS status;
    BOOLEAN b;
    UINT32 x;

    if ((status = P0->IsFull(P0, &b)) == EFI_SUCCESS) {
        CHECK("P0 IsFull", TRUE, b);   
    }
    
    if ((status = P1->IsLinkUp(P1, &b)) == EFI_SUCCESS) {
        CHECK("P1 IsLinkUp", TRUE, b);   
    }
    
    if ((status = P0->GetMacLow(P1, &x)) == EFI_SUCCESS) {
        CHECK("P0 GetMacLow", 0x11223344, x);
    }
    
    if ((status = P0->IsLinkUp(NULL, &b)) == EFI_SUCCESS) {
        CHECK("P0 IsLinkUp", FALSE, b);
    } else {
        DEBUG_ERROR("Argument is wrong, invalid parameter possible");
    }

    return 0;
}
