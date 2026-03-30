//
//  Chipset.hpp
//  SDL3Test
//
//  Created by Matt Parsons on 06/03/2026.
//

#ifndef Chipset_hpp
#define Chipset_hpp

#include <stdio.h>
#include "stdint.h"

#include <mutex>
#include <condition_variable>

#include "Copper.hpp"
#include "Blitter.hpp"
#include "Denise.hpp"
#include "CIA.hpp"
#include "Paula.hpp"
#include "Drives.hpp"

class Chipset{
public:

    void Init(void* bus);
    

    
    
    uint16_t (*Registers[257])(bool isWrite,uint16_t value);

    uint16_t JOY0DAT(bool isWrite, uint16_t value);
    uint16_t JOY1DAT(bool isWrite, uint16_t value);
    uint16_t CLXDAT(bool isWrite, uint16_t value);
    uint16_t ADKCONR(bool isWrite, uint16_t value);
    uint16_t POT0DAT(bool isWrite, uint16_t value);
    uint16_t POT1DAT(bool isWrite, uint16_t value);

    uint16_t POTGOR(bool isWrite, uint16_t value);
    uint16_t DSKDATR(bool isWrite, uint16_t value);
    uint16_t SERDATR(bool isWrite, uint16_t value);
    
    uint16_t DSKBYTR(bool isWrite, uint16_t value);
    uint16_t DSKPTH(bool isWrite, uint16_t value);
    uint16_t DSKPTL(bool isWrite, uint16_t value);
    uint16_t DSKLEN(bool isWrite, uint16_t value);
    uint16_t DSKDAT(bool isWrite, uint16_t value);
    uint16_t DSKSYNC(bool isWrite, uint16_t value);
    
    uint16_t SERDAT(bool isWrite, uint16_t value);
    uint16_t SERPER(bool isWrite, uint16_t value);
    uint16_t JOYTEST(bool isWrite, uint16_t value);
    uint16_t POTGO(bool isWrite, uint16_t value);

    uint16_t REFPTR(bool isWrite, uint16_t value);
    
    uint16_t DENISEID(bool isWrite, uint16_t value);
    
    uint16_t DMACON(bool isWrite, uint16_t value);
    uint16_t INTENA(bool isWrite, uint16_t value);
    uint16_t INTREQ(bool isWrite, uint16_t value);
    void RequestInterrupt(uint16_t intLevel);
    
    uint16_t ADKCON(bool isWrite, uint16_t value);
    

    
    
    uint16_t NOOP(bool isWrite,uint16_t value);
    
    Copper copper;
    Blitter blitter;
    Denise denise;
    Paula paula;


    //CIAs
    CIA CIAA;
    CIA CIAB;

    // Drives
    Drives* drives = nullptr;

    // Bus pointer for DMA access to chip RAM
    void* busPtr = nullptr;
    
    void CIAAInterrupt(bool set);
    void CIABInterrupt(bool set);
    
    uint16_t dmacon;
    uint16_t potgo;
    
    void CheckInterrupt();
    //int IRQMask;
    std::atomic<uint16_t> IRQMask;
    
    //Host display synchronisation
    std::mutex frame_mtx;
    std::condition_variable cv;
    bool ready_for_next_frame = true;
    
private:
    
    uint16_t pot0dat;
    uint16_t pot1dat;
    
    uint16_t clxdat;
    
    uint16_t joy0dat;
    uint16_t joy1dat;
    
    uint16_t dskbytr;

    uint16_t dskdatr;
    uint16_t intena;
    std::atomic<uint16_t> intreq;
    uint16_t adkcon;

    // Disk DMA state
    uint32_t dskpt = 0;
    uint16_t dsklenPrev = 0;
    uint16_t dsksync = 0x4489;
    
};

#endif /* Chipset_hpp */
