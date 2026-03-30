//
//  CIA.hpp
//  SDL3Test
//
//  Created by Matt Parsons on 13/02/2026.
//

#ifndef CIA_hpp
#define CIA_hpp

#include <atomic>
#include "Drives.hpp"

class CIA{
public:
   
    void Init(Drives* disks);
    void SetInterruptCallBack(void (*func)(bool set));
    
    uint8_t Read(int addr);
    void Write(int addr, uint8_t value);
    
    void TOD(); // Called ether by Vertical or Horizontal blank
    
    void run(); // needs to be called about 700000 times per second
    
    bool isA = false;   //Identify which CIA is A
    
    void keydown(int key);
    void keyup(int key);
    
    bool FIR1 = false;
    bool FIR0 = false;
    bool LED = false;
    bool OVL = true;
    bool RST = true;   // set to true upon reset
    
    bool HDLED = false;
    void (*interrupt)(bool set);
    
    
    Drives* drives;
    
private:
  

    
    void _PRA(uint8_t value);
    void _PRB(uint8_t value);
    void _DDRA(uint8_t value);
    void _DDRB(uint8_t value);
    void _TALO(uint8_t value);
    void _TAHI(uint8_t value);
    void _TBLO(uint8_t value);
    void _TBHI(uint8_t value);
    void _TODL(uint8_t value);
    void _TODM(uint8_t value);
    void _TODH(uint8_t value);

    void _SDR(uint8_t value);
    void _ICR(uint8_t value);
    void _CRA(uint8_t value);
    void _CRB(uint8_t value);
  
    uint8_t _PRA();
    uint8_t _PRB();
    uint8_t _DDRA();
    uint8_t _DDRB();
    uint8_t _TALO();
    uint8_t _TAHI();
    uint8_t _TBLO();
    uint8_t _TBHI();
    uint8_t _TODL();
    uint8_t _TODM();
    uint8_t _TODH();

    uint8_t _SDR();
    uint8_t _ICR();
    uint8_t _CRA();
    uint8_t _CRB();
    
    uint8_t pra = 0;
    uint8_t prb = 0;
    uint8_t ddra = 0;
    uint8_t ddrb = 0;
    
    uint16_t ta = 65535;
    uint16_t taPrescalar = 65535;
    uint16_t tb = 65535;
    uint16_t tbPrescalar = 65535;
    uint32_t tod = 0;
    uint32_t todAlarm = 0;
    
    bool TODLatch = false;
    uint32_t TODLatchValue = 0;
    
    uint8_t sdr = 0;
    std::atomic<uint8_t> icr{0};
    uint8_t ICRMask = 0;
    
    uint8_t cra = 0;
    uint8_t crb = 0;

    uint8_t prevBits = 0;  // Previous inverted PRB value for edge detection

};


#endif /* CIA_hpp */
