#include <stdio.h>
#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>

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


/* ============================================================
 * [2] EFI_STATUS
 *   EFI_SUCCESS = 0, EFI_INVALID_PARAMETER = 2, EFI_NOT_FOUND = 14
 * ============================================================ */
typedef enum {
    EFI_SUCCESS             = 0,
    EFI_INVALID_PARAMETER   = 2,
    EFI_NOT_FOUND           = 14
} EFI_STATUS;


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
}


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



/* ============================================================
 * [8] INSTANCES — both Proto use the SAME 3 functions
 *   NIC0  MacLow 0x11223344  Flags 0x03
 *   NIC1  MacLow 0xAABBCCDD  Flags 0x80
 * ============================================================ */



int main(void)
{
    /* ========================================================
     * [9] CONSUMER — sees ONLY  MY_NIC_PROTOCOL *P0, *P1
     *   Print MacLow / LinkUp / Full for P0 and P1
     * ======================================================== */


    /* ========================================================
     * [10] PREDICT on paper first, then run and compare
     *   P0->IsFull(P0, &b)       b = ?
     *   P1->IsLinkUp(P1, &b)     b = ?
     *   P0->GetMacLow(P1, &x)    x = ?   <- trap: whose data, why?
     *   P0->IsLinkUp(NULL, &b)   status = ?
     * ======================================================== */


    return 0;
}
