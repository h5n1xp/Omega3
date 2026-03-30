//
//  Denise.cpp
//  SDL3Test
//
//  Created by Matt Parsons on 06/03/2026.
//

#include "Denise.hpp"

void Denise::Init(){


    // Default display window for PAL Workbench
    hstart  = 0x81;        // 129
    hstop   = 0x81 + 0x100;// 385 - hardware wraps stop
    vstart  = 0x2C;        // 44
    vstop   = 0x2C + 0x100;// 300

    dffstrt = 0x3C;
    dffstop = 0xD4;

    for(int i = 0; i < DISP_WIDTH * DISP_HEIGHT; i++){
        framebuffer[i] = 0xFF000000;
    }
}

//------------------------------------------------------------------
// Colour helpers
//------------------------------------------------------------------

uint32_t Denise::RGB12(uint16_t colour){
    uint32_t v = ((colour << 12) & 0xF00000) |
                 ((colour <<  8) & 0x00F000) |
                 ((colour <<  4) & 0x0000F0);
    v |= (v >> 4);
    return v | 0xFF000000;
    
    /*
     // My original Optimised OCS2ARGB function
     uint32_t value  =  ((color <<12)& 0xF00000) | ((color <<8)&0xF000) | ((color << 4)&0xF0); // high nybble.
     value |= (value >> 4);// low nybble
     value  = value | 0xFF000000; //opaque alpha
     return value;
     */
    
}

void Denise::drawPixel(int x, int y, uint32_t colour){
    
   // x -=120;
   // y -=22;
    
    if(x < 0 || x >= DISP_WIDTH)  return;
    if(y < 0 || y >= DISP_HEIGHT) return;
    framebuffer[(DISP_WIDTH * y) + x] = colour;
}

//------------------------------------------------------------------
// Planar to chunky conversion
//------------------------------------------------------------------

void Denise::Planar2Chunky(int planes, uint16_t* bpldat, uint8_t* buffer){
    
    //uint16_t bpldats[6] = { bpl1dat, bpl2dat, bpl3dat, bpl4dat, bpl5dat, bpl6dat };
    
    //int planes = planeCount();
    uint16_t dat = bpldat[0];
    for(int i = 0; i < 16; ++i){
        buffer[15 - i] = dat & 1;
        dat >>= 1;
    }

    for(int j = 1; j < planes; ++j){
        dat = bpldat[j];
        for(int i = 0; i < 16; ++i){
            buffer[15 - i] |= (dat & 1) << j;
            dat >>= 1;
        }
    }
}

//------------------------------------------------------------------
// Bitplane fetch state machines
//------------------------------------------------------------------




//------------------------------------------------------------------
// FetchBitplanes - called by event queue each DMA slot
//------------------------------------------------------------------


void Denise::applyModulos(){
    if(planeCount()){
            static int modDebugCount = 0;
            if(modDebugCount < 5){
                printf("applyModulos: line=%d bpl1pt=$%06X bpl2pt=$%06X mod1=%d mod2=%d planes=%d hires=%d\n",
                       Hline, bpl1pt, bpl2pt, bpl1mod, bpl2mod, planeCount(), isHires());
                modDebugCount++;
            }

            bpl1pt += bpl1mod;
            bpl3pt += bpl1mod;
            bpl5pt += bpl1mod;

            bpl2pt += bpl2mod;
            bpl4pt += bpl2mod;
            bpl6pt += bpl2mod;

    }
}


//------------------------------------------------------------------
// DisplayPixels - outputs 4 hires pixels per DMA slot
//------------------------------------------------------------------



void Denise::DisplayPixels(bool DMAOn){
    int scroll1 = (bplcon1 & 0xF) << 1; // turn Lowres pixels value into hires pixel value for display
    
    int ccx   = (ColorClock << 2);
    int y     = Hline;
    int start = hstart << 1;
    int stop  = hstop  << 1;
    
    
    
    for(int i = 0; i < 4; ++i){
        
        // Sprites
        int spritePixel = 0;
        int palOffset[] ={16,16,20,20,24,24,28,28};
        for(int j = 0; j<8; ++j){
            
            if(y >= sprite[j].vstart && y < sprite[j].vstop ){
                if(ccx > (sprite[j].x) && ccx < sprite[j].w ){
                    if(sprite[j].armed){
                        int temp = sprite[j].pixelBuffer[sprite[j].pixelIndex >> 1];
                        if(temp){
                            spritePixel = temp + palOffset[j];
                        }
                        
                        
                        sprite[j].pixelIndex += 1;
                        sprite[j].pixelIndex &= 0x1F; // hack to cover up incorect sprite behaviour
                        
                    }
                    
                }
            }
        }
        
        
        
        uint32_t pixel = palette[0];
        
        if(planeCount() && (y > vstart) && (y <= vstop) ){
            
            //Start the Shifter
            if(ccx == shiftStart + scroll1){
                if(isHires()){
                    displayIndex = 46;
                }else{
                    displayIndex = 94;
                }
            }
                
            
                if(isHires()){
                    if(displayIndex >= 64){
                        displayIndex = 0;
                    }
                    
                    pixel = palette[pixelBuffer[displayIndex]];
                    
                }else{
                    if(displayIndex >= 128){
                        displayIndex = 0;
                    }
                    
                    //HAM6
                    if(bplcon0 & 0x800){
                        int control= pixelBuffer[displayIndex >> 1];

                        int opcode = control >> 4;
                        int value = ((control & 0xF) << 4) | (control & 0xF) ;

                            switch(opcode){
                                case 0:
                                    pixel = palette[control];
                                    break;
                                case 1:
                                    pixel =  (lastPixel & 0xFFFFFF00) | value;//blue
                                    break;
                                case 2:
                                    pixel =  (lastPixel & 0xFF00FFFF) | (value << 16);//red
                                    break;
                                case 3:
                                    pixel =  (lastPixel & 0xFFFF00FF) | (value << 8);//green
                                    break;
                            }

                        lastPixel = pixel;
                    }else{
                        // Normal + EHB
                        pixel = palette[pixelBuffer[displayIndex >> 1]];
                    }
                    
                }
                
                
                // Sprites
                if(spritePixel){
                    pixel = palette[spritePixel];
                }
    
            displayIndex++;
        }
        
        
        if(ccx >= start && ccx < stop){
            drawPixel(ccx, y, pixel);
        }else{
            drawPixel(ccx, y, palette[0]);
        }
        ccx++;
    }
    
}

void Denise::ResetHLine(){
    BufferPos = 0;
}

//------------------------------------------------------------------
// Register handlers
//------------------------------------------------------------------

uint16_t Denise::DENISEID(bool isWrite, uint16_t value){
    
    return 0xFFFF; //("Denise ID Check: Return OCS\n");
    //return 0x00F8;  //("Denise ID Check: Return AGA\n");
}

uint16_t Denise::STREQU(bool isWrite, uint16_t value){
    return 0;
}


uint16_t Denise::STRVBL(bool isWrite, uint16_t value){
    return 0;
}


uint16_t Denise::STRHOR(bool isWrite, uint16_t value){
    return 0;
}
uint16_t Denise::STRLONG(bool isWrite, uint16_t value){
    return 0;
}


//VHPOS
uint16_t Denise::VPOSR(bool w, uint16_t v){
    if(w){ Hline = (Hline & 0xFF) | (v << 8); return 0; }
    
    return (Hline >> 8) | 0x8000; //add the long fram bit
}
uint16_t Denise::VHPOSR(bool w, uint16_t v){
    if(w){
        ColorClock = v & 0xFF;
        Hline = (Hline & 0xFF00) | (v >> 8);
        return 0;
    }
    uint16_t temp = (Hline << 8) | ColorClock;
    return temp;
}

uint16_t Denise::BPLCON0(bool w, uint16_t v){
    if(w){
        bplcon0 = v;
        return 0;
    }
    return bplcon0;
}
uint16_t Denise::BPLCON1(bool w, uint16_t v){
    if(w){
        bplcon1 = v;
        return 0;
    } return bplcon1;
}
uint16_t Denise::BPLCON2(bool w, uint16_t v){
    if(w){
        bplcon2 = v;
        return 0;
    }
    return bplcon2;
}
uint16_t Denise::BPLCON3(bool w, uint16_t v){ if(w){ bplcon3 = v; return 0; } return bplcon3; }

uint16_t Denise::BPL1MOD(bool w, uint16_t v){ if(w){ bpl1mod = (int16_t)v; return 0; } return (uint16_t)bpl1mod; }
uint16_t Denise::BPL2MOD(bool w, uint16_t v){ if(w){ bpl2mod = (int16_t)v; return 0; } return (uint16_t)bpl2mod; }

uint16_t Denise::BPL1DAT(bool w, uint16_t v){
    if(w){
        bplxdat[0] = v;
        //for(int j = 0; j < 16; j++) latchBuffer[j] = pixelBuffer[j];
        Planar2Chunky(planeCount(), bplxdat, &pixelBuffer[BufferPos]);
        BufferPos += 16;
        BufferPos &= 63;
        return 0;
    }
    return bplxdat[0];
}
uint16_t Denise::BPL2DAT(bool w, uint16_t v){ if(w){ bplxdat[1] = v; return 0; } return bplxdat[1]; }
uint16_t Denise::BPL3DAT(bool w, uint16_t v){ if(w){ bplxdat[2] = v; return 0; } return bplxdat[2]; }
uint16_t Denise::BPL4DAT(bool w, uint16_t v){ if(w){ bplxdat[3] = v; return 0; } return bplxdat[3]; }
uint16_t Denise::BPL5DAT(bool w, uint16_t v){ if(w){ bplxdat[4] = v; return 0; } return bplxdat[4]; }
uint16_t Denise::BPL6DAT(bool w, uint16_t v){ if(w){ bplxdat[5] = v; return 0; } return bplxdat[5]; }
uint16_t Denise::BPL7DAT(bool w, uint16_t v){ if(w){ bplxdat[6] = v; return 0; } return bplxdat[6]; }
uint16_t Denise::BPL8DAT(bool w, uint16_t v){ if(w){ bplxdat[7] = v; return 0; } return bplxdat[7]; }

uint16_t Denise::BPL1PTH(bool w, uint16_t v){ if(w){ bpl1pt = (bpl1pt & 0x0000FFFF) | (v << 16); return 0; } return bpl1pt >> 16; }
uint16_t Denise::BPL1PTL(bool w, uint16_t v){ if(w){ bpl1pt = (bpl1pt & 0xFFFF0000) | v;         return 0; } return bpl1pt & 0xFFFF; }
uint16_t Denise::BPL2PTH(bool w, uint16_t v){ if(w){ bpl2pt = (bpl2pt & 0x0000FFFF) | (v << 16); return 0; } return bpl2pt >> 16; }
uint16_t Denise::BPL2PTL(bool w, uint16_t v){ if(w){ bpl2pt = (bpl2pt & 0xFFFF0000) | v;         return 0; } return bpl2pt & 0xFFFF; }
uint16_t Denise::BPL3PTH(bool w, uint16_t v){ if(w){ bpl3pt = (bpl3pt & 0x0000FFFF) | (v << 16); return 0; } return bpl3pt >> 16; }
uint16_t Denise::BPL3PTL(bool w, uint16_t v){ if(w){ bpl3pt = (bpl3pt & 0xFFFF0000) | v;         return 0; } return bpl3pt & 0xFFFF; }
uint16_t Denise::BPL4PTH(bool w, uint16_t v){ if(w){ bpl4pt = (bpl4pt & 0x0000FFFF) | (v << 16); return 0; } return bpl4pt >> 16; }
uint16_t Denise::BPL4PTL(bool w, uint16_t v){ if(w){ bpl4pt = (bpl4pt & 0xFFFF0000) | v;         return 0; } return bpl4pt & 0xFFFF; }
uint16_t Denise::BPL5PTH(bool w, uint16_t v){ if(w){ bpl5pt = (bpl5pt & 0x0000FFFF) | (v << 16); return 0; } return bpl5pt >> 16; }
uint16_t Denise::BPL5PTL(bool w, uint16_t v){ if(w){ bpl5pt = (bpl5pt & 0xFFFF0000) | v;         return 0; } return bpl5pt & 0xFFFF; }
uint16_t Denise::BPL6PTH(bool w, uint16_t v){ if(w){ bpl6pt = (bpl6pt & 0x0000FFFF) | (v << 16); return 0; } return bpl6pt >> 16; }
uint16_t Denise::BPL6PTL(bool w, uint16_t v){ if(w){ bpl6pt = (bpl6pt & 0xFFFF0000) | v;         return 0; } return bpl6pt & 0xFFFF; }

uint16_t Denise::BPL7PTH(bool w, uint16_t v){ if(w){ bpl7pt = (bpl7pt & 0x0000FFFF) | (v << 16); return 0; } return bpl7pt >> 16; }
uint16_t Denise::BPL7PTL(bool w, uint16_t v){ if(w){ bpl7pt = (bpl7pt & 0xFFFF0000) | v;         return 0; } return bpl7pt & 0xFFFF; }
uint16_t Denise::BPL8PTH(bool w, uint16_t v){ if(w){ bpl8pt = (bpl8pt & 0x0000FFFF) | (v << 16); return 0; } return bpl8pt >> 16; }
uint16_t Denise::BPL8PTL(bool w, uint16_t v){ if(w){ bpl8pt = (bpl8pt & 0xFFFF0000) | v;         return 0; } return bpl8pt & 0xFFFF; }


uint16_t Denise::COLOR(int index, bool w, uint16_t v){
    if(w){
        paletteRaw[index] = v;
        palette[index]    = RGB12(v);
        
        //EHB
        v = (v >> 1) & 0x777;
        palette[index+32] = RGB12(v);
        

        
        
        return 0;
    }
    return paletteRaw[index];
}

uint16_t Denise::DIWSTRT(bool w, uint16_t v){
    if(w){
        vstart = (v >> 8) & 0xFF;
        hstart = (v       & 0xFF);
        return 0;
    }
    return (vstart << 8) | hstart;
}

uint16_t Denise::DIWSTOP(bool w, uint16_t v){
    if(w){
        vstop = (v >> 8) & 0xFF;
        if(!(vstop & 0x80)){vstop |= 0x100;}
        hstop = (v & 0xFF) + 0x100;
        return 0;
    }
    return (vstop << 8) | (hstop & 0xFF);
}

uint16_t Denise::DFFSTRT(bool w, uint16_t v){
    if(w){
        dffstrt = v & 0xFC;
        shiftStart = dffstrt << 2;
        return 0;
    }
    return dffstrt;
}

uint16_t Denise::DFFSTOP(bool w, uint16_t v){
    if(w){ dffstop = (v & 0xFC) + 4; // Add 4 because we need to ensure the last DMS fetch group is activated.
        return 0;
    }
    return dffstop;
}

uint16_t Denise::SPRxPTH(int n, bool w, uint16_t v){
    if(w){ sprite[n].pt = (sprite[n].pt & 0x0000FFFF) | (v << 16); return 0; }
    return sprite[n].pt >> 16;
}
uint16_t Denise::SPRxPTL(int n, bool w, uint16_t v){
    if(w){ sprite[n].pt = (sprite[n].pt & 0xFFFF0000) | v;
        sprite[n].armed = false;
        return 0;
    }
    return sprite[n].pt & 0xFFFF;
}
uint16_t Denise::SPRxPOS(int n, bool w, uint16_t v){
    if(w){
        
        if(v==0){return 0;}
        sprite[n].pos    = v;
        sprite[n].vstart = (v >> 8) & 0xFF;
        sprite[n].x      = ((v & 0xFF) << 2); // convert to Hires pixels as used by the display output
        sprite[n].w      = sprite[n].x + 32;
        
        //My old code
        //sprite[n].x = ((v & 0xFF) << 2) | (sprite[n].x & 0x3); //Extract x position then convert it to hires pixels as required by display shifter
        
        return 0;
    }
    return sprite[n].pos;
}
uint16_t Denise::SPRxCTL(int n, bool w, uint16_t v){
    if(w){
        sprite[n].ctl   = v;
        sprite[n].vstop = (v >> 8) & 0xFF;
 
        if(v & 1){
            sprite[n].x      |= 0x1;
            sprite[n].w      = sprite[n].x + 32;
        }

        if(v & 2) sprite[n].vstop  |= 0x100;
        if(v & 4) sprite[n].vstart |= 0x100;
        
        sprite[n].x      += 1; // Needed as we are displaing the Spriates on a hires display
        
        if(sprite[n].vstop != 0){
            sprite[n].armed = true;
        }
        
        //My old code
        //sprite[n].x = (sprite[n].x & 0xFFFC) | ((v & 0x1) << 1);  // Extract x position than the convert it to hires pixels as required by display shifter
        
        return 0;
    }
    return sprite[n].ctl;
}
uint16_t Denise::SPRxDATA(int n, bool w, uint16_t v){
    if(w){ sprite[n].dat[0] = v; return 0; }
    return sprite[n].dat[0];
}
uint16_t Denise::SPRxDATB(int n, bool w, uint16_t v){
    if(w){ sprite[n].dat[1] = v;
        
        Planar2Chunky(2, sprite[n].dat,sprite[n].pixelBuffer);
        sprite[n].pixelIndex = 0;
        return 0;
    }
    return sprite[n].dat[1];
}


uint16_t Denise::VTOTAL(bool isWrite, uint16_t value){
    return 0;
}

uint16_t  Denise::VSSTOP(bool isWrite, uint16_t value){
    return 0;
}
uint16_t  Denise::VBSTRT(bool isWrite, uint16_t value){
    return 0;
}
uint16_t  Denise::VBSTOP(bool isWrite, uint16_t value){
    return 0;
}
