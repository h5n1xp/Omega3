//
//  Copper.hpp
//  SDL3Test
//
//  Created by Matt Parsons on 16/02/2026.
//

#ifndef Copper_hpp
#define Copper_hpp

#include <stdio.h>
#include <stdint.h>

//New Structure below



class Copper{
    
    public:
        void Init(void* bus);
        void Reset(int list);       // COPJMP1 / COPJMP2
        bool Execute();             // called each DMA slot by event queue
        
        // Register handlers
        uint16_t COPCON(bool isWrite, uint16_t value);
        uint16_t COP1LCH(bool isWrite, uint16_t value);
        uint16_t COP1LCL(bool isWrite, uint16_t value);
        uint16_t COP2LCH(bool isWrite, uint16_t value);
        uint16_t COP2LCL(bool isWrite, uint16_t value);
        uint16_t COPJMP1(bool isWrite, uint16_t value);
        uint16_t COPJMP2(bool isWrite, uint16_t value);

    private:
        bool halted = false;
        bool cdang  = false;   // copper danger bit - allows writes below 0x40
        void* bus    = nullptr;
        
        uint16_t vhpos     = 0;        // VHPOS Latch
        uint32_t  cop1lc   = 0;     // copper list 1 address
        uint32_t  cop2lc   = 0;     // copper list 2 address
        uint32_t  pc       = 0;     // current program counter
        uint16_t  ir1      = 0;     // instruction register 1
        uint16_t  ir2      = 0;     // instruction register 2
        int       state    = 0;     // state machine
        
        bool isMove();
        bool isWait();
        bool isSkip();
        bool waitMet();
};
    

#endif /* Copper_hpp */
