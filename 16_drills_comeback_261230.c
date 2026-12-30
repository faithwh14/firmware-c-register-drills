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

