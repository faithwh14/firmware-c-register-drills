#include <stdint.h>
#include <stdio.h>
#include <assert.h>
#include <stdbool.h>

#define BIT(n)      (1u << (n))

uint32_t MmioRead(uintptr_t address) {
    return *(volatile uint32_t *)address;
}

void MmioWrite(uintptr_t address, uint32_t value) {
    *(volatile uint32_t *)address = value;
}

uint32_t SetBit32(uint32_t value, uint32_t bit) {
    return value | BIT(bit);
}

uint32_t ClearBit32(uint32_t value, uint32_t bit) {
    return value & ~BIT(bit);
}

uint32_t ToggleBit32(uint32_t value, uint32_t bit) {
    return value ^ BIT(bit);
}

bool TestBit32(uint32_t value, uint32_t bit) {
    return ((value & BIT(bit)) != 0u); 
}

uint32_t MmioSetBit32(uintptr_t address, uint32_t bit) {
    uint32_t value = SetBit32(MmioRead(address), bit); 
    MmioWrite(address, value);
    
    return value;
}

uint32_t GetMask32(uint8_t lo, uint8_t hi) {
    uint8_t diff = (hi - lo) + 1;
    
    return (uint32_t)((BIT(diff) - 1) << lo);
}

uint32_t GetField32(uint32_t value, uint8_t lo, uint8_t hi) {
    uint32_t mask = GetMask32(lo, hi);
    
    return (uint32_t)((value & mask) >> lo);
}

uint32_t SetField32(uint32_t value, uint8_t lo, uint8_t hi, uint32_t new) {
    uint32_t mask = GetMask32(lo, hi);
    
    value = value & ~mask;
    
    return (value | ((new << lo) & mask));
}

bool IsPowerOfTwo(uintptr_t value) {
    return (value & (value - 1)) == 0;
}

bool IsAligned(uintptr_t first, uintptr_t second) {
    return (first & (second - 1)) == 0;
}

uintptr_t AlignedUp(uintptr_t value, uintptr_t align) {
    uintptr_t mask = align - 1;
    value = value + mask;
    
    return value & ~mask;
}

uintptr_t AlignedDown(uintptr_t value, uintptr_t align) {
    uintptr_t mask = align - 1;
    
    return value & ~mask;
}

uint16_t Swap16(uint16_t value) {
    return (uint16_t)(value >> 8 | value << 8);
}

uint32_t Swap32(uint32_t value) {
#if 0
    return (uint32_t)(value >> 24 | value << 24 | (value >> 8 & 0xFF00) | (value << 8 & 0xFF0000));
#else
    return ((uint32_t) Swap16(value) << 16) | Swap16(value >> 16);
#endif
}

uint16_t ReadLe16(const uint8_t *reg) {
    return (((uint16_t)reg[1]) << 8) | reg[0];
}

uint32_t ReadLe32(const uint8_t* reg) {
#if 1
    return (uint32_t)reg[0]
        |  (uint32_t)reg[1] << 8
        |  (uint32_t)reg[2] << 16
        |  (uint32_t)reg[3] << 24;
#else
    return ((uint32_t)ReadLe16(&reg[2]) << 16) | ReadLe16(reg);
#endif
}

static void FakeDelayUs(uint32_t us) {
    (void)us;
}

#define ReadyBit 5
bool MmioPollBit32(uintptr_t address, uint32_t bit, uint32_t timeoutUs) {
    for (uint32_t it = 0; it < timeoutUs; it++) {
        uint32_t value = MmioRead(address);
        if (TestBit32(value, bit)) {
            return true;
        }
        FakeDelayUs(1);
    }
    return false;
}




