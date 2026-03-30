//
//  RTC.hpp
//  SDL3Test
//
//  Created by Matt Parsons on 24/03/2026.
//

#ifndef RTC_hpp
#define RTC_hpp

#include <stdio.h>
#include <time.h>
#include "MemoryGate.hpp"


class RTC : public MGate{
public:
    
    virtual void Init(uint32_t bas, uint8_t* dat, int siz);
    
    virtual uint32_t Read8(uint32_t address);
    virtual uint32_t Read16(uint32_t address);
    virtual uint32_t Read32(uint32_t address);
    
    virtual void Write8(uint32_t address, uint32_t value);
    virtual void Write16(uint32_t address, uint32_t value);
    virtual void Write32(uint32_t address, uint32_t value);
private:
    int ReadBatClock(uint32_t address);
    void SetBatClock(uint32_t address,uint8_t value);
    
    int BCDLower(int value);
    int BCDUpper(int value);
    
    int mode = 0;
    time_t batClockRawtime;
    struct tm* batClockInfo;
    uint8_t RTC[16];
    
};


#endif /* RTC_hpp */
