//
//  Gayle.cpp
//  SDL3Test
//
//  Created by Matt Parsons on 11/03/2026.
//

#include "Gayle.hpp"
#include "CIAGate.hpp"
#include "ChipregGate.hpp"
#include "ROMGate.hpp"
#include "IDE.hpp"
#include "RTC.hpp"

#include "NativeEndianMemory.hpp"

#include <stdlib.h>
#include "kick12.h"
#include <stdio.h>
#include <time.h>


#include "SDL3/SDL.h"
uint32_t Gayle::PostAndWait(OpCode op, uint32_t addr, uint32_t val) {
    // 1. Wait for mailbox to be idle (if previously used)
    while (MBstatus.load(std::memory_order_acquire) == 1);

    // 2. Fill the mail
    MBopCode = op;
    MBaddress = addr;
    MBvalue = val;

    // 3. Hand over to DMA
    MBstatus.store(1, std::memory_order_release);

    // 4. Wait for DMA to finish
    while (MBstatus.load(std::memory_order_acquire) == 1) {
        // Optional: cpu_relax() or short sleep to save power
        //SDL_DelayNS(1);
    }
    
    return MBvalue;
}


void Gayle::Service() {
    // 1. Check if there is work to do
    if (MBstatus.load(std::memory_order_acquire) != 1) return;

    // 2. Service the request
    switch (MBopCode) {
        case RD8: MBvalue = Read8(MBaddress); break;
        case RD16: MBvalue = Read16(MBaddress); break;
        case RD32: MBvalue = Read32(MBaddress); break;
        
        case WT8: Write8(MBaddress, MBvalue); break;
        case WT16: Write16(MBaddress, MBvalue); break;
        case WT32: Write32(MBaddress, MBvalue); break;
    }

    // 3. Signal completion back to CPU
    MBstatus.store(0, std::memory_order_release);
}

//NULL page
class NULLPage : public MGate {
  public:
    uint32_t Read8(uint32_t address);
    uint32_t Read16(uint32_t address);
    uint32_t Read32(uint32_t address);
    
    void Write8(uint32_t address, uint32_t value);
    void Write16(uint32_t address, uint32_t value);
    void Write32(uint32_t address, uint32_t value);
    
};

uint32_t NULLPage::Read8(uint32_t address){
    return 0;//0xFFFFFFFF;
}
uint32_t NULLPage::Read16(uint32_t address){
    return 0;//0xFFFFFFFF;
}
uint32_t NULLPage::Read32(uint32_t address){
    return 0;//0xFFFFFFFF;
}

void NULLPage::Write8(uint32_t address, uint32_t value){
    return;
}
void NULLPage::Write16(uint32_t address, uint32_t value){
    return;
}
void NULLPage::Write32(uint32_t address, uint32_t value){
    return;
}




//Autoconfig NULL page - returns $FF to signal "no board present"
class AutoconfigNULLPage : public MGate {
  public:
    uint32_t Read8(uint32_t address);
    uint32_t Read16(uint32_t address);
    uint32_t Read32(uint32_t address);

    void Write8(uint32_t address, uint32_t value);
    void Write16(uint32_t address, uint32_t value);
    void Write32(uint32_t address, uint32_t value);
};

uint32_t AutoconfigNULLPage::Read8(uint32_t address){
    return 0xFF;
}
uint32_t AutoconfigNULLPage::Read16(uint32_t address){
    return 0xFFFF;
}
uint32_t AutoconfigNULLPage::Read32(uint32_t address){
    return 0xFFFFFFFF;
}

void AutoconfigNULLPage::Write8(uint32_t address, uint32_t value){
}
void AutoconfigNULLPage::Write16(uint32_t address, uint32_t value){
}
void AutoconfigNULLPage::Write32(uint32_t address, uint32_t value){
}





// Autoconfig Fast RAM board - presents an 8MB Zorro II memory card to AmigaOS.
//
// AmigaOS expansion.library scans $E80000 at boot, reads the config ROM nibbles,
// then writes the assigned base address to ec_BaseAddress ($E80044) and shuts
// the board up via ec_Shutup ($E8004C).  On receiving the base address we
// remap the fast RAM gate array entries to wherever the OS placed us and update
// the MGate base so address translation works correctly.
//
// Config ROM encoding: each logical config byte is two nibbles stored at
// consecutive even addresses.  Nibble N lives at physical offset N*2 from
// $E80000.  A byte read returns (nibble << 4) | (~nibble & 0xF): the data
// nibble in D7-D4 and its bitwise complement in D3-D0.  AmigaOS verifies
// (D7-D4) XOR (D3-D0) == 0xF and marks the board defective if it doesn't.
//
// Board description:
//   er_Type        = 0xE0  – Zorro II memory, add to free list, 8 MB
//   er_Product     = 0x01
//   er_Flags       = 0x00
//   er_Reserved03  = 0xFF  (required by spec)
//   er_Manufacturer= 0x07DB
//   er_SerialNumber= 0x00000001
class AutoconfigFastRAM : public MGate {
public:
    MGate**        gate;        // pointer to Gayle's gate array
    MGate*         fastram;     // the fast RAM MGate
    uint8_t*       fastramData; // raw fast RAM buffer
    MGate*         next;        // installed at gate[232] after this board shuts up
    const uint8_t* cfg;         // points to sCfg1 or sCfg2

    uint32_t Read8(uint32_t address)  override;
    uint32_t Read16(uint32_t address) override;
    uint32_t Read32(uint32_t address) override;

    void Write8(uint32_t address, uint32_t value)  override;
    void Write16(uint32_t address, uint32_t value) override;
    void Write32(uint32_t address, uint32_t value) override;
};

// Config ROM nibble tables — one per board.
// er_Type=0xE7 (Zorro II, MEMLIST, 4MB), er_Product=0x01,
// er_Manufacturer=0x07DB.  Registers from er_Flags onward are ACTIVE LOW
// (inverted on the bus), so we store ~actual_nibble in cfg[].
static const uint8_t sCfg1[64] = {
    0xE, 0x7,              // er_Type      = 0xE7  4MB Zorro II memory
    0x0, 0x1,              // er_Product   = 0x01
    0xF, 0xF,              // er_Flags     = 0x00  (inverted)
    0xF, 0xF,              // er_Reserved03= 0x00  (inverted)
    0xF, 0x8,              // er_Manufacturer high = 0x07 (inverted)
    0x2, 0x4,              // er_Manufacturer low  = 0xDB (inverted)
    0xF, 0xF,              // er_SerialNumber[0]   = 0x00 (inverted)
    0xF, 0xF,              // er_SerialNumber[1]   = 0x00 (inverted)
    0xF, 0xF,              // er_SerialNumber[2]   = 0x00 (inverted)
    0xF, 0xE,              // er_SerialNumber[3]   = 0x01 (inverted: ~0,~1)
    0xF, 0xF,              // er_InitDiagVec high  (inverted)
    0xF, 0xF,              // er_InitDiagVec low   (inverted)
    0xF,0xF,0xF,0xF,0xF,0xF,0xF,0xF,
    0xF,0xF,0xF,0xF,0xF,0xF,0xF,0xF,
    0xF,0xF,0xF,0xF,0xF,0xF,0xF,0xF,
    0xF,0xF,0xF,0xF,0xF,0xF,0xF,0xF,
    0xF,0xF,0xF,0xF,0xF,0xF,0xF,0xF,
};

static const uint8_t sCfg2[64] = {
    0xE, 0x7,              // er_Type      = 0xE7  4MB Zorro II memory
    0x0, 0x1,              // er_Product   = 0x01
    0xF, 0xF,              // er_Flags     = 0x00  (inverted)
    0xF, 0xF,              // er_Reserved03= 0x00  (inverted)
    0xF, 0x8,              // er_Manufacturer high = 0x07 (inverted)
    0x2, 0x4,              // er_Manufacturer low  = 0xDB (inverted)
    0xF, 0xF,              // er_SerialNumber[0]   = 0x00 (inverted)
    0xF, 0xF,              // er_SerialNumber[1]   = 0x00 (inverted)
    0xF, 0xF,              // er_SerialNumber[2]   = 0x00 (inverted)
    0xF, 0xD,              // er_SerialNumber[3]   = 0x02 (inverted: ~0,~2)
    0xF, 0xF,              // er_InitDiagVec high  (inverted)
    0xF, 0xF,              // er_InitDiagVec low   (inverted)
    0xF,0xF,0xF,0xF,0xF,0xF,0xF,0xF,
    0xF,0xF,0xF,0xF,0xF,0xF,0xF,0xF,
    0xF,0xF,0xF,0xF,0xF,0xF,0xF,0xF,
    0xF,0xF,0xF,0xF,0xF,0xF,0xF,0xF,
    0xF,0xF,0xF,0xF,0xF,0xF,0xF,0xF,
};

uint32_t AutoconfigFastRAM::Read8(uint32_t address) {
    uint32_t offset    = address - 0xE80000;
    uint32_t nibbleIdx = offset >> 1;          // each nibble is 2 bytes apart
    if (nibbleIdx >= 64) return 0xFF;
    uint8_t n = cfg[nibbleIdx];
    return (n << 4) | (~n & 0xF);   // data nibble D7-D4, complement D3-D0
}

uint32_t AutoconfigFastRAM::Read16(uint32_t address) {
    return (Read8(address) << 8) | Read8(address + 1);
}

uint32_t AutoconfigFastRAM::Read32(uint32_t address) {
    return (Read16(address) << 16) | Read16(address + 2);
}

void AutoconfigFastRAM::Write8(uint32_t address, uint32_t value) {
    uint32_t offset = address - 0xE80000;

    printf("Autoconfig Write8: offset=$%02X value=$%02X\n", offset, value);

    if (offset == 0x48) {
        // ec_BaseAddress: A23-A20 nibble in D7-D4, e.g. $20 → base $200000.
        uint32_t baseAddr  = (value & 0xF0) << 16;
        int      startPage = baseAddr >> 16;

        fastram->Init(baseAddr, fastramData, 4194304);  // 4MB

        for (int i = 0; i < 64; ++i) {                 // 64 pages = 4MB
            gate[startPage + i] = fastram;
        }

        gate[232] = next;  // chain to next board (or acNullpage if last)

        printf("Autoconfig: 4MB fast RAM mapped at $%06X, board shut up\n", baseAddr);
    }
    else if (offset == 0x4C) {
        // Explicit ec_Shutup fallback.
        gate[232] = next;
        printf("Autoconfig: fast RAM board shut up (explicit)\n");
    }
}

void AutoconfigFastRAM::Write16(uint32_t address, uint32_t value) {
    Write8(address, value >> 8);
}

void AutoconfigFastRAM::Write32(uint32_t address, uint32_t value) {
    Write8(address, value >> 24);
}






//IDE page
class IDEPage : public MGate {
  public:
    uint32_t Read8(uint32_t address);
    uint32_t Read16(uint32_t address);
    uint32_t Read32(uint32_t address);
    
    void Write8(uint32_t address, uint32_t value);
    void Write16(uint32_t address, uint32_t value);
    void Write32(uint32_t address, uint32_t value);
    
};

uint32_t IDEPage::Read8(uint32_t address){
    // Gayle ID check
    if(address == 0xDE1000){
        //printf("Gayle ID Check: ");
        
        uint8_t c = GayleCheck(-1); // get gayle id
        //printf("%d\n",c);
        return c; // get gayle id
    }
    
    return ReadIDE(0, address);
}
uint32_t IDEPage::Read16(uint32_t address){
    //Gayle Detect
    if(address == 0xDE109A){
        //printf("Gayle Exists! (No 0xDFF09A Mirror)\n");
        return 0;
    }
    
    return ReadIDE(1, address);
}
uint32_t IDEPage::Read32(uint32_t address){
    return (Read16(address) << 16) | Read16(address + 2);
    //return (Read16(address + 2) << 16) | Read16(address);
}

void IDEPage::Write8(uint32_t address, uint32_t value){
    // Gayle ID check
    if(address == 0xDE1000){
        //printf("Reset Gayle - Byte\n");
        GayleCheck(0); //reset gayle id check
        return;
    }
    
    WriteIDE(0, address, value);
    return;
}
void IDEPage::Write16(uint32_t address, uint32_t value){
    
    //IDE Mirror, if this writes to the INTENA register, no Gayle present
    if(address==0xDE109A){
        return;
    }
    
    WriteIDE(1, address, value);
    return;
}
void IDEPage::Write32(uint32_t address, uint32_t value){
    Write16(address, value >> 16);
    Write16(address + 2, value & 0xFFFF);
    //Write16(address + 2, value >> 16);
    //Write16(address, value & 0xFFFF);
}










void Gayle::SetChipset(Chipset* c){
    chipset = c;
}

uint32_t Gayle::Read8(uint32_t address){

    address &= 0xFFFFFF;

    if(chipset->CIAA.OVL){
            if(address < 0x80000){
               // printf("OVL\n");
                address += (0xF80000);
            }
    }
    
    int number = address >> 16;
    return gate[number]->Read8(address);
    
}
uint32_t Gayle::Read16(uint32_t address){

    address &= 0xFFFFFF;

    
    if(chipset->CIAA.OVL){
        if(address < 0x80000){
           // printf("OVL\n");
            address += (0xF80000);
        }
    }
    
     int number  = address >> 16;
    return gate[number]->Read16(address);
}

uint32_t Gayle::Read32(uint32_t address){

    address &= 0xFFFFFF;

    
    if(chipset->CIAA.OVL){
        if(address < 0x80000){
           // printf("OVL\n");
            address += (0xF80000);
        }
    }
    
    int number  = address >> 16;
    return gate[number]->Read32(address);
}

                       
void Gayle::Write8(uint32_t address, uint32_t value){

    address &= 0xFFFFFF;

    int number  = address >> 16;
    gate[number]->Write8(address, value);
}
void Gayle::Write16(uint32_t address, uint32_t value){

    address &= 0xFFFFFF;

    int number  = address >> 16;
    gate[number]->Write16(address, value);
}
void Gayle::Write32(uint32_t address, uint32_t value){

    address &= 0xFFFFFF;

    int number  = address >> 16;
    gate[number]->Write32(address, value);
}



uint32_t Gayle::SyncRead8(uint32_t address){
    return PostAndWait(RD8,address,0);
}
uint32_t Gayle::SyncRead16(uint32_t address){
    return PostAndWait(RD16,address,0);
}
uint32_t Gayle::SyncRead32(uint32_t address){
    return PostAndWait(RD32,address,0);
}

void Gayle::SyncWrite8(uint32_t address, uint32_t value){
    
    PostAndWait(WT8,address,value);
    
}
void Gayle::SyncWrite16(uint32_t address, uint32_t value){
    PostAndWait(WT16,address,value);
}
void Gayle::SyncWrite32(uint32_t address, uint32_t value){
    PostAndWait(WT32,address,value);
}


//******************************************************************************
//*
//*                                 GAYLE
//*
//******************************************************************************



void Gayle::Init(int cSize, int sSize, uint8_t* pROM){

    // =========================================================================
    // Amiga 500 Memory Map (24-bit / 16MB address space)
    //
    // Gate[N] handles addresses: N*$10000 to (N+1)*$10000-1
    //
    // Pages   Address Range      Description
    // -----   -------------      -----------
    // 0-7     $000000-$07FFFF    Chip RAM (512KB, mirrors via mask)
    // 8-31    $080000-$1FFFFF    Chip RAM mirrors (BANK0 - Gary /NRAME)
    // 32-159  $200000-$9FFFFF    Unmapped (BANK1-4, expansion/fast RAM)
    // 160-191 $A00000-$BFFFFF    CIA space (BANK5 - Gary /VPA)
    // 192-223 $C00000-$DFFFFF    Custom chip regs (BANK6 - Gary /RGAE)
    //                            Slow RAM overlays $C00000-$D7FFFF when installed
    // 224-247 $E00000-$F7FFFF    Unmapped (BANK7 lower - expansion/reserved)
    // 248-255 $F80000-$FFFFFF    Kickstart ROM (BANK7 upper - Gary /ROME)
    // =========================================================================


    // Step 1: NULL out the entire address space
    NULLPage* nullpage = new NULLPage();
    for(int i=0; i<256; ++i){
        gate[i] = nullpage;
    }


    // Step 2: Chip RAM - pages 0-31 ($000000-$1FFFFF)
    // Real chip is typically 512KB but the MGate mask handles wrapping,
    // e.g. with 512KB: mask=$7FFFF, so $080000 wraps to $000000
    uint8_t* chip = (uint8_t*)malloc(2097152);
    chipram = new MGate();
    chipram->Init(0, chip, cSize);

    for(int i=0; i < 32; ++i){   // 2MB window, wraps via mask
        gate[i] = chipram;
    }

    
    // Fast RAM – two 4MB boards, allocated here but NOT pre-mapped.
    // Each Autoconfig board maps itself when AmigaOS assigns a base address.
    uint8_t* fast  = (uint8_t*)calloc(1, 4194304);
    fastram  = new NativeGate();
    fastram->Init(0x200000, fast, 4194304);
    

    // Step 3: CIA space - pages 160-191 ($A00000-$BFFFFF)
    // Gary asserts /VPA for the entire 2MB range (BANK5)
    // CIA-A at $BFE001 (odd bytes, directly on D7-D0)
    // CIA-B at $BFD000 (even bytes, directly on D15-D8)
    // CIAGate decodes A12/A13 internally to select CIA-A vs CIA-B
    CIAGate* cp = new CIAGate();
    cp->Init(chipset);
    ciaGate = cp;

    //CIA Mirrors
    for(int i=160; i<192; ++i){  // $A00000-$BFFFFF
        //gate[i] = ciaGate;
    }

    //CIA is always found
    gate[191] = ciaGate;

    // Step 4: Custom chip registers - pages 192-223 ($C00000-$DFFFFF)
    // Gary asserts /RGAE for the entire 2MB range (BANK6)
    // Custom chips decode only the lower 9 bits (A1-A8), so registers
    // mirror throughout. addr & $1FE selects the register.
    ChipregGate* c = new ChipregGate();
    c->Init(chipset);
    chipregGate = c;

    //Chipreg Mirrors
    for(int i=192; i<222; ++i){  // $C00000-$DFFFFF
        gate[i] = chipregGate;
    }
    


    
    
    // Step 5: Slow RAM overlay - $C00000-$D7FFFF (when installed)
    // When present, slow RAM overlays the custom register mirrors
    // Custom regs remain visible at $D80000-$DFFFFF
    if(sSize > 0){
        uint8_t* slow = (uint8_t*)malloc(2097152);
        slowram = new MGate();
        slowram->Init(0xC00000, slow, sSize);

        int slowPages = sSize / 0x10000;  // Number of 64KB pages
        //if(slowPages > 24) slowPages = 32; // Max 1.5MB ($C00000-$D7FFFF)
        
        for(int i=0; i < slowPages; ++i){
            gate[192 + i] = slowram;
        }
    }

    
    //IDE
    auto ide = new IDEPage();
    gate[218] = ide;
    gate[222] = ide;
    
    //RTC
    gate[220] = new RTC();
    
    //Chip registers always at page 223, no matter what
    gate[223] = chipregGate;
    
    
    // Step 6: Autoconfig chain - $E80000 (page 232)
    // Board 1 shuts up → Board 2 takes over → Board 2 shuts up → acNullpage ($FF).
    AutoconfigNULLPage* acNullpage = new AutoconfigNULLPage();

    /*
    AutoconfigFastRAM* board2 = new AutoconfigFastRAM();
    board2->gate        = gate;
    board2->fastram     = fastram2;
    board2->fastramData = fast2;
    board2->cfg         = sCfg2;
    board2->next        = acNullpage;
*/
    AutoconfigFastRAM* board1 = new AutoconfigFastRAM();
    board1->gate        = gate;
    board1->fastram     = fastram;
    board1->fastramData = fast;
    board1->cfg         = sCfg1;
    board1->next        = acNullpage;//board2;

    gate[232] = board1;


    
    
    
    // Step 7: Kickstart ROM - pages 248-255 ($F80000-$FFFFFF)
    rom = new ROMGate();

    if(pROM){
        rom->Init(0xF80000, pROM, 524288);
    }else{
        rom->Init(0xF80000, (uint8_t*)kick12, 524288);
    }

    for(int i=248; i<256; ++i){
        gate[i] = rom;
    }

}



void Gayle::LoadExtROM(uint8_t* ROM){
    
    auto extRom = new ROMGate();
    rom->Init(0xF00000, ROM, 524288);
    
    for(int i=240; i<248; ++i){
        gate[i] = extRom;
    }
    
}

void Gayle::Reset(){

    AutoconfigNULLPage* acNullpage = new AutoconfigNULLPage();

    /*
    AutoconfigFastRAM* board2 = new AutoconfigFastRAM();
    board2->gate        = gate;
    board2->fastram     = fastram2;
    board2->fastramData = fastram2->data;
    board2->cfg         = sCfg2;
    board2->next        = acNullpage;
     */
    
    AutoconfigFastRAM* board1 = new AutoconfigFastRAM();
    board1->gate        = gate;
    board1->fastram     = fastram;
    board1->fastramData = fastram->data;
    board1->cfg         = sCfg1;
    board1->next        = acNullpage;//board2;

    gate[232] = board1;
}
