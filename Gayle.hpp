//
//  Gayle.hpp
//  SDL3Test
//
//  Created by Matt Parsons on 11/03/2026.
//

#ifndef Gayle_hpp
#define Gayle_hpp

#include <stdio.h>
#include <atomic>
#include <stdint.h>


#include "MemoryGate.hpp"
#include "Chipset.hpp"

enum OpCode {
    RD8 = 0, RD16, RD32,
    WT8, WT16, WT32
};



class Gayle{
public:
    void Init(int chipSize, int slowSize, uint8_t* rom);
    void Reset();
    
    uint32_t Read8(uint32_t address);
    uint32_t Read16(uint32_t address);
    uint32_t Read32(uint32_t address);
    
    void Write8(uint32_t address, uint32_t value);
    void Write16(uint32_t address, uint32_t value);
    void Write32(uint32_t address, uint32_t value);
    
    
    uint32_t SyncRead8(uint32_t address);
    uint32_t SyncRead16(uint32_t address);
    uint32_t SyncRead32(uint32_t address);
    
    void SyncWrite8(uint32_t address, uint32_t value);
    void SyncWrite16(uint32_t address, uint32_t value);
    void SyncWrite32(uint32_t address, uint32_t value);
    
    uint32_t PostAndWait(OpCode op, uint32_t addr, uint32_t val = 0);
    void Service(void);
    
    void SetChipset(Chipset* c);
    Chipset* chipset;
    MGate* chipram;
    MGate* chipregGate;
    
    void LoadExtROM(uint8_t* extROM);
    
private:
    MGate* gate[256];
    MGate* ciaGate;
    MGate* slowram;
    MGate* fastram;
   // MGate* fastram2;
    MGate* rom;
    
    
    std::atomic<uint8_t> MBstatus; // 0: Free, 1: Full
    OpCode MBopCode;
    uint32_t MBaddress;
    uint32_t MBvalue;
    
};





#endif /* Gayle_hpp */
