#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <memory.h>

#define BIT(n)      (1u << (n))

#define BASE_CR(Record, Type, Field)  \
            (Type*)(uint8_t*)(Record) - offsetof(Type, Field)

#define CR(Record, Type, Field, Signature)  \
            BASE_CR(Record, Type, Field)->Signature \
            == Signature ? BASE_CR(Record, Type, Field) : NULL

#define GenMask(lo, hi)     ((BIT(hi - lo + 1) - 1) << (lo))


typedef enum _DRV_STATUS {
    STATUS_INVALID_PARAMETERS,
    STATUS_ERROR,
    STATUS_NOTFOUND,
    STATUS_OK
} DRV_STATUS;

/////////////////////////////////
// Set Bits
/////////////////////////////////
uint32_t SetBit(uint32_t reg, int n) {
    return reg | BIT(n);
}

uint32_t ClearBit(uint32_t reg, int n) {
    return reg & ~BIT(n);
}

uint32_t ToggleBit(uint32_t reg, int n) {
    return reg ^ BIT(n);
}

uint8_t TestBit(uint32_t reg, int n) {
    return (reg >> n) & 1u; 
}


/////////////////////////////////
// 3: Mask & Field
/////////////////////////////////
DRV_STATUS SetField(uint32_t* reg, int lo, int hi, uint32_t value) {
    if ((reg == NULL) || (lo > hi) || (lo < 0) || (hi > 31)) {
        return STATUS_INVALID_PARAMETERS;
    }

    uint32_t msk = GenMask(lo, hi);
    *reg = (*reg & ~msk) | (value << lo) & msk;
    
    return STATUS_OK;
}

DRV_STATUS GetField(uint32_t* reg, int lo, int hi, uint32_t* out) {
    if ((reg == NULL) || (lo > hi) || (lo < 0) || (hi > 31)) {
        return STATUS_INVALID_PARAMETERS;
    }
    
    uint32_t msk = GenMask(lo, hi);
    
    *out = (*reg & msk) >> lo;
    
    return STATUS_OK;
}
/////////////////////////////////
// 4: Alignments
/////////////////////////////////
uint8_t IsPowOf2(uint32_t reg) {
    return (uint8_t)(reg != 0) && (reg & (reg - 1) == 0);
}

DRV_STATUS AlignUp(uint32_t reg, int n, uint32_t* align) {
    *align = reg & ~(BIT(n + 1) - 1);
    
    return STATUS_OK;
}

DRV_STATUS AlignDown(uint32_t reg, int n, uint32_t* align) {
    *align = (reg + BIT(n + 1) - 1) & ~(BIT(n+1) - 1);
    
    return STATUS_OK;
}

uint8_t IsAligned(uint32_t reg, uint32_t align) {
    // DRV_Status status;
    
    // if (status = AlignDown(reg, ))
    return (uint8_t)((reg & (align - 1) == 0);
}

/////////////////////////////////
// 5: Polling & Timeout
/////////////////////////////////
uint16_t FakeHWTick = 0;

/////////////////////////////////
// 6: Structure & MMIO
/////////////////////////////////
typedef struct _Hdr {
    uint32_t    Ctrl;       // 0x00
    uint32_t    Status;     // 0x04
    uint32_t    Data;       // 0x08
    uint16_t    Count;      // 0x0C
    uint16_t    Reserved;   // 0x0E
    uint32_t    IntMask;    // 0x10
} DEV_REGS;                 // 0x14

uint32_t MmioRead32(uintptr_t reg) {
    return *(volatile uint32_t*)reg;
}

void MmioWrite32(uintptr_t reg, uint32_t value) {
    *(volatile uint32_t*)reg = value;
}

uint16_t MmioRead16(uintptr_t reg) {
    return *(volatile uint16_t*)reg;
}

/////////////////////////////////
// 7: Union View
/////////////////////////////////
typedef union _Union_View {
    uint32_t data;
    struct Hdr {
        uint32_t Enable: 1;
        uint32_t Mode: 3;
        uint32_t : 4;
        uint32_t d: 24;
    } Hdr;
} CTRL_REG;

/////////////////////////////////
// 8: Swap & Little Endian
/////////////////////////////////
uint16_t Swap16(uint16_t reg) {
    return (uint16_t)(reg << 8 | reg >> 8);
}

uint32_t Swap32(uint32_t reg) {
    return (uint32_t)(reg << 24 | (reg >> 24)
            | ((reg << 8) & (0x00FF0000))
            | (reg >> 8) & (0x0000FF00));
}

uint64_t Swap64(uint64_t reg) {
    return ((uint64_t)Swap32((uint32_t)reg) << 32) | Swap32((uint32_t)(reg >> 32));
}

uint16_t ReadLe16(uint8_t* reg) {
    return (uint16_t)reg[1] << 8 | reg[0];
}

uint32_t ReadLe32(uint8_t* reg) {
    return ((uint32_t)reg[3] << 24 | (uint32_t)reg[2] << 16
            | (uint32_t)reg[1] << 8 | reg[0]);
}

uint64_t ReadLe64(uint8_t* reg) {
    return ReadLe32(reg) | ((uint64_t)ReadLe32(&reg[4]) << 32);
}

bool IsLittleEndian(uint8_t* reg) {
    uint16_t test = 0x1234;
    
    memcpy(reg, &test, 1);
    
    return (*reg == 0x34);
}

DRV_STATUS BigEndian32(uint8_t* reg, uint32_t* out) {
    if (out == NULL) {
        return STATUS_INVALID_PARAMETERS;
    }
    *out = ((uint32_t)reg[0] << 24 | (uint32_t)reg[1] << 16
            | (uint32_t)reg[2] << 8 | reg[3]);
        
    return STATUS_OK;
}

/////////////////////////////////
// 9: Ecam vs Legacy
/////////////////////////////////
#define BUS_MAX         255u
#define DEVICE_MAX      31u
#define FUNCTION_MAX    7u
#define REG_MAX         BIT(12) - 1

uint64_t GetEcam(
    uint8_t bus, uint8_t device, uint8_t function, uint16_t reg
) {
    if (bus > BUS_MAX || device > DEVICE_MAX
        || function > FUNCTION_MAX || reg > REG_MAX)
    {
        printf("Invalid parameters\n");
        return 0x0;
    }

    return (uint64_t)(reg | function << 12 | device << 15 | bus << 20);
}

uint32_t GetLegacy(uint8_t bus, uint8_t device, uint8_t function, uint16_t reg) {
    return (uint32_t)(1u << 32 | reg | (function & FUNCTION_MAX) << 5
            | (device & DEVICE_MAX) << 8 | (bus & BUS_MAX) << 13);
}

/////////////////////////////////
// 10: Checksum
/////////////////////////////////
uint8_t CalculateSum8(const uint8_t* buf, size_t len) {
    uint8_t total = 0;
    
    for (size_t it = 0; it < len; it++) {
        total += buf[it];    
    }
    
    return total;
}

uint8_t CalculateCheckSum8(const uint8_t* buf, size_t len) {
    return (uint8_t)(0 - CalculateSum8(buf, len));
}

/////////////////////////////////
// 11: Pointer Arithmetrics 
/////////////////////////////////
typedef struct _Header {
    uint32_t Status;
    uint32_t Data;
    uint8_t IsLast;
} Header;

// Not sure what function to develop
DRV_STATUS GetHeaderIdxStatus(Header* hdr, int n, uint32_t* status) {
    if (hdr == NULL) {
        return STATUS_INVALID_PARAMETERS;
    }
    // Check 
    Header target;
    
    // *status = hdr[n]->Status;
    for (int it = 0; it < n; it++) {
        target = hdr[it];
        if (target.IsLast == 1) {
            return STATUS_NOTFOUND;
        }
    }
    status = target.status;
    
    return STATUS_OK;
}


/////////////////////////////////
// 12: Ring Buffer
/////////////////////////////////
#define RING_SIZE   8

typedef struct _RingBuffer {
    uint8_t buffer[RING_SIZE];
    
    int head;
    int tail;
} RingBuffer;

DRV_STATUS RingInit(RingBuffer* ring) {
    if (ring == NULL) {
        return STATUS_INVALID_PARAMETERS;
    }
    
    ring->head = 0;
    ring->tail = 0;
    
    return STATUS_OK;
}

DRV_STATUS RingCount(RingBuffer* ring, int* count) {
    if (ring == NULL) {
        return STATUS_INVALID_PARAMETERS;
    }
    if (ring->head > (RING_SIZE - 1)) {
        // Debug(debug_info, "ring head value is bigger than the ring size");
        return STATUS_ERROR;
    }
    
    int n = ring->head - ring->tail;
    *count = n;
    
    return STATUS_OK;
}

DRV_STATUS RingPushValue(RingBuffer* ring, uint8_t value) {
    if (ring == NULL) {
        return STATUS_INVALID_PARAMETERS;
    }
    
    DRV_STATUS status;
    int count;
    
    if ((status = RingCount(ring, &count)) != STATUS_OK) {
        return status;
    }
    
    ring->buffer[ring->head] = value;
    ring->head = (ring->head == RING_SIZE) ? 0 : ring->head + 1;
    
    // Not sure if it is required to set status to status_ok again
    status = STATUS_OK;
    
    return status;
}

DRV_STATUS RingPopValue(RingBuffer* ring, uint8_t* buffer) {
    if (ring == NULL) {
        return STATUS_INVALID_PARAMETERS;
    }

    *buffer = ring->buffer[ring->tail];
    
    ring->tail = (ring->tail == RING_SIZE) ? 0: ring->tail + 1;
    
    return STATUS_OK;
}

/////////////////////////////////
// 14: List Entry & Container Record
/////////////////////////////////
typedef struct _List {
    struct _List* ForwardList;
    struct _List* BackList;
} List;

DRV_STATUS ListEntryInit(List* list) {
    list->ForwardList = list;
    list->BackList = list;
}

DRV_STATUS ListInsertHead(List* list, List* head) {
    if (list == Null || head == Null) {
        return STATUS_INVALID_PARAMETERS;
    }
    
    head->ForwardList = list->ForwardList;
    head->ForwardList->BackList = head;
    list->ForwardList = head;
    head->BackList = list;
    
    return STATUS_OK;
}

DRV_STATUS ListInsertTail(List* list, List* tail) {
    if (list == NULL || tail == NULL) {
        return STATUS_INVALID_PARAMETERS;
    }
    
    tail->BackList = list->BackList;
    tail->BackList->ForwardList = tail;
    list->BackList = tail;
    tail->ForwardList = list;
    
    return STATUS_OK;
}

DRV_STATUS ListClearHead(List* head) {
    if (head == NULL) {
        return STATUS_INVALID_PARAMETERS;
    }
    
    head->BackList->ForwardList = head->ForwardList;
    head->ForwardList->BackList = head->BackList;
    
    return STATUS_OK;
}

DRV_STATUS ListCount(List* list, int* count) {
    if (list == NULL) {
        return STATUS_INVALID_PARAMETERS;
    }
    
    int n = 0;
    List* curr = list;
    
    // Thinking for guard for maximum try
    while (curr->ForwardList != list) {
        n++;
        
        curr = curr->ForwardList;
    }
    
    *count = n;
    
    return STATUS_OK;
}


/////////////////////////////////
// 15: Capabilities Walk
/////////////////////////////////
#define CAP_STATUS          0x06
#define CAP_BIT             BIT(4)
#define FIRST_CAP_ID        0x34

#define CAP_ID_PM           0x40  // forgot, assume
#define CAP_ID_PCIE         0x50  // forgot, assume

#define CAP_EXT_ID_AER      0x100  // forgot, assume

#define MAX_CAP_ATTEMPT     48u  // 0x30
#define MAX_EXT_CAP_ATTEMPT 480u

uint8_t IsCapExist(uint8_t* base) {
    return (base + CAP_STATUS) & CAP_BIT;
}

DRV_STATUS GetFirstCapId(uint8_t* base, uint8_t* first_cap_id) {
    if (!IsCapExist(base)) {
        return STATUS_NOTFOUND;
    }
    
    *first_cap_id = base[FIRST_CAP_ID];
    
    return STATUS_OK;
}

DRV_STATUS Cap_find_id(uint8_t* base, uint8_t id) {
    if (!IsCapExist(base) {
        return STATUS_NOTFOUND;
    })
    
    DRV_STATUS status;
    // uint8_t first_cap_id;
    
    uint8_t curr_cap_id;
    uint8_t next_cap_idx;
    // uint16_t cap_header;
    
    status = GetFirstCapId(base, &next_cap_idx);
    
    for (size_t it = 0; it < MAX_CAP_ATTEMPT; it++) {
        // cap_header = *((uint16_t*)(base + curr));
        curr_cap_id = *(base + next_cap_idx) & 0xFC;
        if (curr_cap == id) {
            return STATUS_OK;
        }
        else if (curr_cap == 0x00) {
            return STATUS_NOTFOUND;
        }
        next_cap_idx = *(base + next_cap_idx + 1) & 0xFC;
    }
    
    return STATUS_NOTFOUND;
}


DRV_STATUS Cap_find_ext_id(uint8_t* base, uint16_t ext_id) {

}
/////////////////////////////////
// 16: Protocols
/////////////////////////////////
typedef void (SetFn*)(uint8_t* base, uint8_t value);
typedef uint8_t (GetFn*)(uint8_t* base);

typedef struct _Protocol {
    uint32_t data;
    SetFn SetExample;
    GetFn GetExample;
} Protocol;

uint32_t Signature = {'A', 'B', 'C', 'D'};

typedef struct _My_Private_Data {
    uint32_t Signature;
} My_Private_Data;

void SetExample(uint8_t* base, uint8_t value) {
    base[0] = value;
}

uint8_t GetExample(uint8_t* base) {
    return base[0];
}

// Not sure about this
DRV_STATUS GetPrivateData(Protocol* p, uint32_t signature, My_Private_Data* private) {
    if (p == NULL) {
        return STATUS_INVALID_PARAMETERS;
    }
    
    private = CR(p, My_Private_Data, Protocol, signature);

    return STATUS_OK;
}


/////////////////////////////////
// 16: Protocols 1
/////////////////////////////////
typedef void (SetFn*)(uint8_t* base, uint8_t value);
typedef uint8_t (GetFn*)(uint8_t* base);

typedef struct _MY_Protocol {
    uint32_t data;
    SetFn SetExample;
    GetFn GetExample;
} MY_Protocol;

uint32_t Signature = {'A', 'B', 'C', 'D'};

typedef struct _My_Private_Data {
    uint32_t Signature;
    uint32_t Status;
    MY_Protocol Protocol;
} My_Private_Data;

void SetExample(uint8_t* base, uint8_t value) {
    base[0] = value;
}

uint8_t GetExample(uint8_t* base) {
    return base[0];
}

// Not sure about this
DRV_STATUS GetPrivateData(MY_Protocol* p, uint32_t signature, My_Private_Data* private) {
    if (p == NULL) {
        return STATUS_INVALID_PARAMETERS;
    }
    
    private = CR(p, My_Private_Data, Protocol, signature);

    return STATUS_OK;
}


/////////////////////////////////
///////////// TEST //////////////
/////////////////////////////////


/////////////////////////////////
///////// Main Function /////////
/////////////////////////////////
int main(void) {
    printf("Hello World\n");
    
    return 0;
}
