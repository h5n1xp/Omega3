//
//  Denise.hpp
//  SDL3Test
//
//  Created by Matt Parsons on 06/03/2026.
//

#ifndef Denise_hpp
#define Denise_hpp

#include <stdio.h>
#include <stdint.h>

#define DISP_WIDTH  912
#define DISP_HEIGHT 312

class Denise {
public:
    
    void Init();
    
    void DisplayPixels(bool DMAOn);    // outputs 4 pixels per call

    //Denise ID
    uint16_t DENISEID(bool isWrite, uint16_t value);
    
    //Sync Strobes
    uint16_t STREQU(bool isWrite, uint16_t value);
    uint16_t STRVBL(bool isWrite, uint16_t value);
    uint16_t STRHOR(bool isWrite, uint16_t value);
    uint16_t STRLONG(bool isWrite, uint16_t value);
    
    //VHPOS
    uint16_t VPOSR(bool isWrite, uint16_t value);
    uint16_t VHPOSR(bool isWrite, uint16_t value);
    
    // Register handlers
    uint16_t BPLCON0 (bool isWrite, uint16_t value);
    uint16_t BPLCON1 (bool isWrite, uint16_t value);
    uint16_t BPLCON2 (bool isWrite, uint16_t value);
    uint16_t BPLCON3 (bool isWrite, uint16_t value);
    uint16_t BPL1MOD (bool isWrite, uint16_t value);
    uint16_t BPL2MOD (bool isWrite, uint16_t value);
    uint16_t BPL1DAT (bool isWrite, uint16_t value);
    uint16_t BPL2DAT (bool isWrite, uint16_t value);
    uint16_t BPL3DAT (bool isWrite, uint16_t value);
    uint16_t BPL4DAT (bool isWrite, uint16_t value);
    uint16_t BPL5DAT (bool isWrite, uint16_t value);
    uint16_t BPL6DAT (bool isWrite, uint16_t value);
    uint16_t BPL7DAT (bool isWrite, uint16_t value);
    uint16_t BPL8DAT (bool isWrite, uint16_t value);
    
    uint16_t BPL1PTH (bool isWrite, uint16_t value);
    uint16_t BPL1PTL (bool isWrite, uint16_t value);
    uint16_t BPL2PTH (bool isWrite, uint16_t value);
    uint16_t BPL2PTL (bool isWrite, uint16_t value);
    uint16_t BPL3PTH (bool isWrite, uint16_t value);
    uint16_t BPL3PTL (bool isWrite, uint16_t value);
    uint16_t BPL4PTH (bool isWrite, uint16_t value);
    uint16_t BPL4PTL (bool isWrite, uint16_t value);
    uint16_t BPL5PTH (bool isWrite, uint16_t value);
    uint16_t BPL5PTL (bool isWrite, uint16_t value);
    uint16_t BPL6PTH (bool isWrite, uint16_t value);
    uint16_t BPL6PTL (bool isWrite, uint16_t value);
    
    uint16_t BPL7PTH (bool isWrite, uint16_t value);
    uint16_t BPL7PTL (bool isWrite, uint16_t value);
    
    uint16_t BPL8PTH (bool isWrite, uint16_t value);
    uint16_t BPL8PTL (bool isWrite, uint16_t value);
    
    uint16_t COLOR   (int index, bool isWrite, uint16_t value);
    uint16_t DIWSTRT (bool isWrite, uint16_t value);
    uint16_t DIWSTOP (bool isWrite, uint16_t value);
    uint16_t DFFSTRT (bool isWrite, uint16_t value);
    uint16_t DFFSTOP (bool isWrite, uint16_t value);

    // Sprite registers
    uint16_t SPRxPTH (int n, bool isWrite, uint16_t value);
    uint16_t SPRxPTL (int n, bool isWrite, uint16_t value);
    uint16_t SPRxPOS (int n, bool isWrite, uint16_t value);
    uint16_t SPRxCTL (int n, bool isWrite, uint16_t value);
    uint16_t SPRxDATA(int n, bool isWrite, uint16_t value);
    uint16_t SPRxDATB(int n, bool isWrite, uint16_t value);
    
    //ECS Registers
    uint16_t  VTOTAL(bool isWrite, uint16_t value);
    uint16_t  VSSTOP(bool isWrite, uint16_t value);
    uint16_t  VBSTRT(bool isWrite, uint16_t value);
    uint16_t  VBSTOP(bool isWrite, uint16_t value);
    
    // Raster position - set by Agnus each slot
    int      ColorClock = 0;
    int      Hline      = 0;

    // Display window - set from DIWSTRT/DIWSTOP
    int      hstart   = 129;
    int      hstop    = 449;
    int      vstart   = 44;
    int      vstop    = 300;

    // Fetch window - set from DFFSTRT/DFFSTOP
    int      dffstrt  = 0x3C;
    int      dffstop  = 0xD4;

    //Bitplane Internals
    int      planeCount() const {
        return (bplcon0 & 0x7000) >> 12;
    }
    uint16_t bplcon0  = 0;
    uint32_t framebuffer[DISP_WIDTH * DISP_HEIGHT];
    
    // Bitplane pointers
    uint32_t bpl1pt   = 0;
    uint32_t bpl2pt   = 0;
    uint32_t bpl3pt   = 0;
    uint32_t bpl4pt   = 0;
    uint32_t bpl5pt   = 0;
    uint32_t bpl6pt   = 0;
    uint32_t bpl7pt   = 0;
    uint32_t bpl8pt   = 0;
    
    // Bitplane data registers
    uint16_t bplxdat[8];
    
    // Sprite state
    struct Sprite {
        uint32_t pt    = 0;
        uint16_t pos   = 0;
        uint16_t ctl   = 0;
        uint16_t dat[2];
        int      x     = 0;
        int      w     = 32;    //Hires Pixels, so only 16 pixels in reality
        int      vstart= 0;
        int      vstop = 0;
        bool     armed = false;
        uint8_t  pixelBuffer[16]  = {};  // output of Planar2Chunky
        int pixelIndex = 0;
    } sprite[8];
    
    void     applyModulos();
    bool     isHires()const{
        return  bplcon0 & 0x8000;
    }
    void ResetHLine();
    
    // Colour palette
    uint32_t palette[64]   = {};
    uint16_t paletteRaw[64]= {};   // raw 12-bit values for register reads
    
private:
    
    // BPLCON registers
    uint16_t bplcon1  = 0;
    uint16_t bplcon2  = 0;
    uint16_t bplcon3  = 0;

    // Modulos
    int16_t  bpl1mod  = 0;
    int16_t  bpl2mod  = 0;


    
    // Display pipeline
    int BufferPos = 0;
    uint8_t  pixelBuffer[64]  = {};  // output of Planar2Chunky
    int      displayIndex     = 0;
    uint32_t pixel;
    uint32_t lastPixel;
    int shiftStart;

    
    //Internal Helper Functions

    void     Planar2Chunky(int planes, uint16_t* bpldat, uint8_t* buffer);
    uint32_t RGB12(uint16_t colour);
    void     drawPixel(int x, int y, uint32_t colour);
    
};

#endif /* Denise_hpp */
