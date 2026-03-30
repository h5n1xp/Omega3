//
//  CIA.cpp
//  SDL3Test
//
//  Created by Matt Parsons on 13/02/2026.
//

#define      PRA      0
#define      PRB      1
#define      DDRA     2
#define      DDRB     3
#define      TALO     4
#define      TAHI     5
#define      TBLO     6
#define      TBHI     7
#define      TODL     8
#define      TODM     9
#define      TODH     10

#define      SDR      12
#define      ICR      13
#define      CRA      14
#define      CRB      15

#include "CIA.hpp"

void DummyInterrupt(bool set){
    printf("CIA Called an Inrerrupt");
}


void CIA::Init(Drives* disks){

    drives = disks;
    
    interrupt = DummyInterrupt;
    

    
    pra = 1;
    
}

void CIA::SetInterruptCallBack(void (*func)(bool)){
    interrupt = func;
}


uint8_t CIA::Read(int addr){
    
    uint8_t retVal = 0;
    
    switch(addr){
        case 0:
            retVal = _PRA();
            break;
        case 1:
            retVal =  _PRB();
            break;
        case 2:
            retVal =  _DDRA();
            break;
        case 3:
            retVal =  _DDRB();
            break;
        case 4:
            retVal =  _TALO();
            break;
        case 5:
            retVal =  _TAHI();
            break;
        case 6:
            retVal =  _TBLO();
            break;
        case 7:
            retVal =  _TBHI();
            break;
        case 8:
            retVal =  _TODL();
            break;
        case 9:
            retVal =  _TODM();
            break;
        case 10:
            retVal =  _TODH();
            break;
        case 11:
            retVal =  0;
            break;
        case 12:
            retVal =  _SDR();
            break;
        case 13:
            retVal =  _ICR();
            break;
        case 14:
            retVal =  _CRA();
            break;
        case 15:
            retVal =  _CRB();
            break;
        default:
            retVal =  0;
            break;
    }
    
    /*
    if(addr == 0){
        if(isA){
            printf("CIA A:%d - 0x%x\n",addr,retVal);
        }else{
            printf("CIA B:%d - 0x%x\n",addr,retVal);
        }
    }
    */
    return retVal;
    
}

void CIA::Write(int addr, uint8_t value){
    
    
    switch(addr){
        case 0:
            _PRA(value);
            break;
        case 1:
            _PRB(value);
            break;
        case 2:
            _DDRA(value);
            break;
        case 3:
            _DDRB(value);
            break;
        case 4:
            _TALO(value);
            break;
        case 5:
            _TAHI(value);
            break;
        case 6:
            _TBLO(value);
            break;
        case 7:
            _TBHI(value);
            break;
        case 8:
            _TODL(value);
            break;
        case 9:
            _TODM(value);
            break;
        case 10:
            _TODH(value);
            break;
        case 11:
            break;
        case 12:
            _SDR(value);
            break;
        case 13:
            _ICR(value);
            break;
        case 14:
            _CRA(value);
            break;
        case 15:
            _CRB(value);
            break;
            
    }
    
}


void CIA::_PRA(uint8_t value){
    
    
    if(isA){

        if(value & 1){
            OVL = true;
        }else{
            OVL = false;
            if(RST){
                RST = false;
            }

        }
        
        
        
        if(value & 2){
            LED = false;
            //printf("LED OFF\n");
        }else{
            LED = true;
            //printf("LED ON\n");
        }
        
    }
    
    
    
    pra = value;
}

void CIA::_PRB(uint8_t value){
    
    if(isA){
        //printf("Parallel port output\n");
        prb = value;
        return;
    }else{

        uint8_t bits = ~value;  //invert the bits so I can read them
        int drivenumber = (bits >> 3) & 0xF;

        int driveNum;
        switch(drivenumber){
            case 1:  driveNum = 0; break;
            case 2:  driveNum = 1; break;
            case 4:  driveNum = 2; break;
            case 8:  driveNum = 3; break;
            default: driveNum = -1; break;
        }

        bool motorOn = bits & 0x80;
        int sideVal = (bits >> 2) & 1;
        int directionVal = (bits >> 1) & 1;
        bool stepPulse = (bits & 0x1) && !(prevBits & 0x1);  // rising edge only
        prevBits = bits;

        drives->updatePRB(driveNum, motorOn, sideVal, directionVal, stepPulse);
        
        
        //printf("WRITE PRB: 0x%x\n",value);
        
        //reg[PRB] = value;
        return;
    }
    

}
void CIA::_DDRA(uint8_t value){ddra = value;}
void CIA::_DDRB(uint8_t value){ddrb = value;}

void CIA::_TALO(uint8_t value){
    taPrescalar = (taPrescalar & 0xFF00) | value;
}
void CIA::_TAHI(uint8_t value){
    taPrescalar = (taPrescalar & 0x00FF) | (value << 8);

    // 8520/6526: writing TAHI while timer is stopped auto-loads the counter
    if(!(cra & 0x1)){
        ta = taPrescalar;
    }

    // HRM/6526: in one-shot mode, writing TAHI force-loads and starts
    if(cra & 0x8){
        ta = taPrescalar;
        cra |= 1;
    }
}

void CIA::_TBLO(uint8_t value){
    tbPrescalar = (tbPrescalar & 0xFF00) | value;
}
void CIA::_TBHI(uint8_t value){
    tbPrescalar = (tbPrescalar & 0x00FF) | (value << 8);
    
    // 8520/6526: writing TAHI while timer is stopped auto-loads the counter
    if( !(crb & 0x1)){
        tb = tbPrescalar;
    }
    
    // HRM/6526: in one-shot mode, writing TAHI force-loads and starts
    if(crb & 0x8){
        tb = tbPrescalar;
        crb |= 1;
    }
    
}

void CIA::_TODL(uint8_t value){
    
    if(crb & 0x80){
        todAlarm = (todAlarm & 0xFFFF00) | value;
        return;
    }
    tod = (tod & 0xFFFF00) | value;
}
void CIA::_TODM(uint8_t value){
    
    if(crb & 0x80){
        todAlarm = (todAlarm & 0xFF00FF) | (value << 8);
        return;
    }
    tod = (tod & 0xFF00FF) | (value << 8);
}
void CIA::_TODH(uint8_t value){
    
    if(crb & 0x80){
        todAlarm = (todAlarm & 0x00FFFF) | (value << 16);
        return;
    }
    tod = (tod & 0x00FFFF) | (value << 16);
}

void CIA::_SDR(uint8_t value){

    //
    sdr = value;
    
}

void CIA::_ICR(uint8_t value){

    if(value & 0x80){
        ICRMask = ICRMask | (value & 0x7F);

        // 8520 behaviour: if any newly enabled mask bits match
        // already-pending event flags, fire the interrupt immediately
        if(icr & ICRMask){
            interrupt(true);
        }
    }else{
        ICRMask = ICRMask ^ (value & ICRMask); // clear requested bits
    }
}

void CIA::_CRA(uint8_t value){
    
    if(value & 0x10){
        ta = taPrescalar;
        value &= 0xEF;
    }
    
    cra = value;
}

void CIA::_CRB(uint8_t value){
    
    if(value & 0x10){
        tb = tbPrescalar;
        value &= 0xEF;
    }
    
    crb = value;
}





//****************************************************
//                 READ Register
//****************************************************

uint8_t CIA::_PRA(){
   
    uint8_t retVal = 0xFF; //Start with all bits set
    
    
    if(isA){

        //Mouse buttons
        if(FIR1){
            retVal &= 0x7F;
        }
        
        if(FIR0){
            retVal &= 0xBF;
        }
        
        //Disk status
        if(drives->ready()){
            retVal &= 0xDF;
        }
        if(drives->track0()){
            retVal &= 0xEF;
        }
        if(drives->writeProtect()){
            retVal &= 0xF7;
        }
        if(drives->change()){
            retVal &= 0xFB;
        }
    
        //misc
        if(LED){
            retVal &= 0xFD;
        }
        
        if(!OVL){

            retVal &= 0xFE;
        }
        
        //printf("READ  PRA: 0x%x\n",retVal);
        //reg[0] = retVal;    //Only needed for debugging
        return retVal;
    }
    
    
    return retVal;

}

uint8_t CIA::_PRB(){
    
    uint8_t retVal = 0xFF;
    
    if(isA){
        return prb;
    }else{
        
        //step is always 1
        
        //Get direction
        if(drives->direction()){
            retVal &= 0xFD;
        }
        
        //Get side
        if(drives->side()){
            retVal &= 0xFB;
        }
        
        if(drives->currentDisk == 0){
            retVal &= 0xF7;
        }
        
        if(drives->currentDisk == 1){
            retVal &= 0xEF;
        }
        
        if(drives->currentDisk == 2){
            retVal &= 0xDF;
        }
        
        if(drives->currentDisk == 3){
            retVal &= 0xBF;
        }
        
        if(drives->motor()){
            retVal &= 0x7F;
        }
     
        return retVal;
    }
    
    return prb;
}

uint8_t CIA::_DDRA(){return ddra;}
uint8_t CIA::_DDRB(){return ddrb;}
uint8_t CIA::_TALO(){return ta & 0xFF;}
uint8_t CIA::_TAHI(){return ta >> 8;}
uint8_t CIA::_TBLO(){return tb & 0xFF;}
uint8_t CIA::_TBHI(){return tb >> 8;}

uint8_t CIA::_TODL(){
    
    if(TODLatch){
        TODLatch = false;
        return (TODLatchValue & 0xFF);
    }
    
    return (tod & 0xFF);
}
uint8_t CIA::_TODM(){
    
    if(TODLatch){
        return (TODLatchValue >> 8) & 0xFF;
    }
    
    return (tod >> 8) & 0xFF;
}
uint8_t CIA::_TODH(){
    TODLatchValue = tod;
    TODLatch = true;
    return (TODLatchValue >> 16) & 0xFF;
}



uint8_t CIA::_SDR(){

    uint8_t temp = sdr;
    sdr = 0;
    return temp;

}
uint8_t CIA::_ICR(){
    // Atomic exchange: reads icr and clears it in one shot.
    // DMA thread can't lose an event between read and clear.
    uint8_t retval = icr.exchange(0);
    if(retval){
        return 0x80 | retval;
    }
    return 0;
}
uint8_t CIA::_CRA(){
    return cra;
}
uint8_t CIA::_CRB(){
    return crb;
}


void CIA::TOD(){
    
    tod += 1;
    tod &= 0xFFFFFF; //Wraps the value to 24bits;
    
    if( tod == todAlarm){
        
        icr |= 0x4;
        if(ICRMask & 0x4){
            interrupt(true);
        }
    }
    
}

void CIA::run(){
    
    if(cra & 0x1){
        ta -= 1;
        
        if(ta==65535){
            ta = taPrescalar;

            icr |= 0x1;  // Always record the event
            if(ICRMask & 0x1){
                interrupt(true);
            }

            //If oneshot mode then clear the run flag
            if(cra & 0x8){
                cra &= 0xFE;
            }
            
        }
    }
    
    if(crb & 0x1){
        tb -= 1;
        
        if(tb==65535){
            tb = tbPrescalar;
            
            icr |= 0x2;
            if(ICRMask & 0x2){
                interrupt(true);
            }
            
            //If oneshot mode then clear the run flag
            if(crb & 0x8){
                crb &= 0xFE;
            }
        }
    }
}



//   ******************************* Keyboard handling ******************************************
const uint8_t keyMapping[] ={
        0x20,
        0x21,
        0x22,
        0x23,
        0x20, // a
        0x35, // b
        0x33, // c
        0x22, // d
        0x12, // e
        0x23, // f
        0x24, // g
        0x25, // h
        0x17, // i
        0x26, // j
        0x27, // k
        0x28, // l
        0x37, // m
        0x36, // n
        0x18, // o
        0x19, // p
        0x10, // q
        0x13, // r
        0x21, // s
        0x14, // t
        0x16, // u
        0x34, // v
        0x11, // w
        0x32, // x
        0x15, // y
        0x31, // z
        0x01, // 1
        0x02, // 2
        0x03, // 3
        0x04, // 4
        0x05, // 5
        0x06, // 6
        0x07, // 7
        0x08, // 8
        0x09, // 9
        0x0A, // 0
        0x44, // return
        0x45, // esc
        0x41, // back space
        0x42, // tab
        0x40, // space
        0x0B, // -
        0x0C, // =
        0x1A, // [
        0x1B, // ]
        0x0D, // "\"
        0x02,
        0x29, // ;
        0x2A, // '
        0x45,
        0x38, // ,
        0x39, // .
        0x3A, // /
        0x62, // caps lock
        0x50, // F1
        0x51, // F2
        0x52, // F3
        0x53, // F4
        0x54, // F5
        0x55, // F6
        0x56, // F7
        0x57, // F8
        0x58, // F9
        0x59, // F10
        0x5F,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x43,
        0x0,
        0x4E,
        0x4E, // curs right
        0x4F, // curs left
        0x4D, // curs down
        0x4C, // curs up
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x1A,
        0x2B,
        0x1B,
        0x0,
        0x0,
        0x0,
        0x20,
        0x35,
        0x33,
        0x22,
        0x00, // `
        0x23,
        0x24,
        0x25,
        0x17,
        0x26,
        0x27,
        0x28,
        0x37,
        0x36,
        0x18,
        0x19,
        0x10,
        0x13,
        0x21,
        0x14,
        0x16,
        0x34,
        0x11,
        0x32,
        0x15,
        0x31,
        0x0,
        0x4F, 
        0x4E,
        0x4D,
        0x4C,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x30,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x63,
        0x63, // ctrl
        0x60, // left shift
        0x66,
        0x66, // left Amiga
        0x61,
        0x61, // right shift
        0x67,
        0x67, // right Amiga
        0x0,
        0x0,
        0x0
};


void CIA::keydown(int key){
  
    sdr = ~((keyMapping[key]<<1)) ; //place value in register
    
    icr |= 0x08;
    if(ICRMask & 0x08){
        interrupt(true);
    }
}

void CIA::keyup(int key){

    sdr = ~((keyMapping[key] << 1) | 1) ; //place value in register, with key up flag

    
    icr |= 0x08;
    if(ICRMask & 0x08){
        interrupt(true);
    }
}









/*
 
 //   ******************************* Keyboard handling ******************************************
 const uint8_t keyMapping[] ={
         0x20, // A
         0x21, // S
         0x22, // D
         0x23, // F
         0x25, // H
         0x24, // G
         0x31, // Z
         0x32, // X
         0x33, // C
         0x34, // V
         0x0,
         0x35, // B
         0x10, // Q
         0x11, // W
         0x12, // E
         0x13, // R
         0x15, // Y
         0x14, // T
         0x01, // 1
         0x02, // 2
         0x03, // 3
         0x04, // 4
         0x06, // 6
         0x05, // 5
         0x00, //
         0x09, // 9
         0x07, // 7
         0x45,
         0x28, // 8
         0x0A, // 10
         0x0,
         0x18, // O
         0x16, // U
         0x0,
         0x17, // I
         0x19, // P
         0x44, // Return
         0x28, // L
         0x26, // J
         0x2A,
         0x27, // K
         0x29, // ;
         0x0,
         0x38, // ,
         0x3A, // /
         0x36, // N
         0x37, // M
         0x39, // .
         0x42, // TAP
         0x40, // SPACE
         0x02,
         0x41,   //Back Space
         0x05,
         0x45, // ESC
         0x07,
         0x08,
         0x09,
         0x50,   //F1
         0x51,   //F2
         0x52,   //F3
         0x53,   //F4
         0x54,   //F5
         0x55,   //F6
         0x56,   //F7
         0x57,   //F8
         0x58,   //F9
         0x59,   //F10
         0x46,   //F11 -> Del    //These 2 keys are mapped this way for laptops without Del and Help keys
         0x5F,   //F12 -> Help
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x43, // Enter (Keypad)
         0x0,
         0x4E,
         0x4F,
         0x4D,
         0x4C,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x1A,
         0x2B,
         0x1B,
         0x0,
         0x0,
         0x0,
         0x20,
         0x35,
         0x33,
         0x22,
         0x12,
         0x23,
         0x24,
         0x25,
         0x17,
         0x26,
         0x27,
         0x28,
         0x37,
         0x36,
         0x18,
         0x19,
         0x10,
         0x13,
         0x21,
         0x14,
         0x16,
         0x34,
         0x11,
         0x32,
         0x15,
         0x31,
         0x0,
         0x4F, //curs left
         0x4E,   //Curs right
         0x4D,   //Curs down
         0x4C,   //Curs up
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x30,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x0,
         0x63,
         0x60,
         0x64,
         0x66,
         0x0,
         0x61,
         0x65,
         0x67,
         0x0,
         0x0,
         0x0,
         0x0
 };
 
 */
