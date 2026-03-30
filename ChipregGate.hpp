//
//  ChipregGate.hpp
//  SDL3Test
//
//  Created by Matt Parsons on 13/03/2026.
//

#ifndef ChipregGate_hpp
#define ChipregGate_hpp

#include <stdio.h>
#include "MemoryGate.hpp"
#include "Chipset.hpp"

//Chipreg Gate
class ChipregGate : public MGate {
  public:
    
    void Init(Chipset* chip);
    
    uint32_t Read8(uint32_t address);
    uint32_t Read16(uint32_t address);
    uint32_t Read32(uint32_t address);
    
    void Write8(uint32_t address, uint32_t value);
    void Write16(uint32_t address, uint32_t value);
    void Write32(uint32_t address, uint32_t value);
    
private:
    Chipset* chipset;
};




#endif /* ChipregGate_hpp */
