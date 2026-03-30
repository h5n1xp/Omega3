//
//  Blitter.hpp
//  SDL3Test
//
//  Created by Matt Parsons on 16/02/2026.
//

#ifndef Blitter_hpp
#define Blitter_hpp

#include <stdio.h>
#include <stdint.h>

class Blitter{
public:
    void Init(void* bus);
    void Execute();
    
    void Instant();
    
    // Register handlers - all follow same signature
    uint16_t BLTCON0 (bool isWrite, uint16_t value);
    uint16_t BLTCON1 (bool isWrite, uint16_t value);
    uint16_t BLTAFWM (bool isWrite, uint16_t value);
    uint16_t BLTALWM (bool isWrite, uint16_t value);
    uint16_t BLTCPTH (bool isWrite, uint16_t value);
    uint16_t BLTCPTL (bool isWrite, uint16_t value);
    uint16_t BLTBPTH (bool isWrite, uint16_t value);
    uint16_t BLTBPTL (bool isWrite, uint16_t value);
    uint16_t BLTAPTH (bool isWrite, uint16_t value);
    uint16_t BLTAPTL (bool isWrite, uint16_t value);
    uint16_t BLTDPTH (bool isWrite, uint16_t value);
    uint16_t BLTDPTL (bool isWrite, uint16_t value);
    uint16_t BLTSIZE (bool isWrite, uint16_t value);  // OCS - starts blit
    uint16_t BLTSIZV (bool isWrite, uint16_t value);  // ECS
    uint16_t BLTSIZH (bool isWrite, uint16_t value);  // ECS - starts blit
    uint16_t BLTCMOD (bool isWrite, uint16_t value);
    uint16_t BLTBMOD (bool isWrite, uint16_t value);
    uint16_t BLTAMOD (bool isWrite, uint16_t value);
    uint16_t BLTDMOD (bool isWrite, uint16_t value);
    uint16_t BLTCDAT (bool isWrite, uint16_t value);
    uint16_t BLTBDAT (bool isWrite, uint16_t value);
    uint16_t BLTADAT (bool isWrite, uint16_t value);
    uint16_t BLTDDAT (bool isWrite, uint16_t value);
    
private:
    int state = 0;
    uint16_t logicFunction(int minterm, uint16_t wordA, uint16_t wordB, uint16_t wordC);
    void* bus = nullptr;
    
    // Control registers
    uint16_t bltcon0 = 0;
    uint16_t bltcon1 = 0;
    uint16_t bltafwm = 0xFFFF;
    uint16_t bltalwm = 0xFFFF;

    // Pointers
    uint32_t bltcpt  = 0;
    uint32_t bltbpt  = 0;
    uint32_t bltapt  = 0;
    uint32_t bltdpt  = 0;

    // Modulos
    int16_t  bltcmod = 0;
    int16_t  bltbmod = 0;
    int16_t  bltamod = 0;
    int16_t  bltdmod = 0;

    // Size - used as countdown during blit
    uint16_t bltsize = 0;   // not used but worth keeping a record of.
    uint16_t bltsizv = 0;
    uint16_t bltsizh = 0;

    // Data registers
    uint16_t bltcdat = 0;
    uint16_t bltbdat = 0;
    uint16_t bltadat = 0;
    uint16_t bltddat = 0;

    void drawLine(int x1, int y1, int x2, int y2);
    
    int countDown = 0; //How many times has the bitter been used?
    
};

#endif /* Blitter_hpp */
