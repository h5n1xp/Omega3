//
//  ROMGate.hpp
//  SDL3Test
//
//  Created by Matt Parsons on 13/03/2026.
//

#ifndef ROMGate_hpp
#define ROMGate_hpp

#include <stdio.h>
#include "MemoryGate.hpp"

//ROM Gate
class ROMGate : public MGate {
  public:

    void Write8(uint32_t address, uint32_t value);
    void Write16(uint32_t address, uint32_t value);
    void Write32(uint32_t address, uint32_t value);
    
};






#endif /* ROMGate_hpp */
