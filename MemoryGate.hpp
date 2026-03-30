//
//  Common.hpp
//  SDL3Test
//
//  Created by Matt Parsons on 06/03/2026.
//

#ifndef Common_hpp
#define Common_hpp

#include <stdio.h>
#include <stdint.h>


// Memory Page
class MGate{
public:
    
    virtual void Init(uint32_t bas, uint8_t* dat, int siz);
    
    virtual uint32_t Read8(uint32_t address);
    virtual uint32_t Read16(uint32_t address);
    virtual uint32_t Read32(uint32_t address);
    
    virtual void Write8(uint32_t address, uint32_t value);
    virtual void Write16(uint32_t address, uint32_t value);
    virtual void Write32(uint32_t address, uint32_t value);
    
    uint8_t* data;
protected:
    uint32_t base;
    uint32_t size;
    uint32_t mask;

    
};

#endif /* Common_hpp */
