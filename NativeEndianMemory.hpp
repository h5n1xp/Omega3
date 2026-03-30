//
//  NativeEndianMemory.hpp
//  SDL3Test
//
//  Created by Matt Parsons on 19/03/2026.
//

#ifndef NativeEndianMemory_hpp
#define NativeEndianMemory_hpp

#include <stdio.h>
#include <stdint.h>
#include "MemoryGate.hpp"

// Memory Page
class NativeGate : public MGate{
public:
    
    virtual uint32_t Read8(uint32_t address);
    virtual uint32_t Read16(uint32_t address);
    virtual uint32_t Read32(uint32_t address);
    
    virtual void Write8(uint32_t address, uint32_t value);
    virtual void Write16(uint32_t address, uint32_t value);
    virtual void Write32(uint32_t address, uint32_t value);

};



#endif /* NativeEndianMemory_hpp */
