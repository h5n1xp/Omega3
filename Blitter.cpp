//
//  Blitter.cpp
//  SDL3Test
//
//  Created by Matt Parsons on 16/02/2026.
//

#include "Blitter.hpp"
//#include "Bus.hpp"
#include "Gayle.hpp"

//********************* BLITER SECTION *****************************

uint16_t Blitter::logicFunction(int minterm, uint16_t wordA, uint16_t wordB, uint16_t wordC){
    
    //Not section
    uint16_t notA = ~wordA;
    uint16_t notB = ~wordB;
    uint16_t notC = ~wordC;
    uint16_t channelD = 0;
    
    //Logic Section
    
    if(minterm & 0x80){
        channelD =            (wordA & wordB & wordC);}
    if(minterm & 0x40){
        channelD = channelD | (wordA & wordB & notC);}
    if(minterm & 0x20){
        channelD = channelD | (wordA & notB  & wordC);}
    if(minterm & 0x10){
        channelD = channelD | (wordA & notB  & notC);}
    if(minterm & 0x08){
        channelD = channelD | (notA  & wordB & wordC);}
    if(minterm & 0x04){
        channelD = channelD | (notA  & wordB & notC);}
    if(minterm & 0x02){
        channelD = channelD | (notA  & notB  & wordC);}
    if(minterm & 0x01){
        channelD = channelD | (notA  & notB  & notC);}
    
    return channelD;
}


void Blitter::Init(void* iBus){
    bus = iBus;
}


void Blitter::Execute(){
}


void printB(uint16_t v){
    
    for(int i=0; i<16;++i){
        
        if(v & 0x8000){
            printf("*");
        }else{
            printf("_");
        }
        v = v << 1;
        
    }
    
    
}


void Blitter::drawLine(int x1, int y1, int x2, int y2) {

    int planeAddr = 0;
    
    int dx = abs(x2 - x1);
    int dy = abs(y2 - y1);
    int sx = (x1 < x2) ? 1 : -1;
    int sy = (y1 < y2) ? 1 : -1;
    int err = dx - dy;

    int lastY = -1; // Track the last Y where a pixel was plotted
    bool onedot = (bltcon1 & 0x0002) != 0;

    while (true) {
        bool shouldPlot = true;

        // One-Dot Logic: Skip if we are on the same Y as the last plotted pixel
        if (onedot && y1 == lastY) {
            shouldPlot = false;
        }

        if (shouldPlot) {
            // 1. Convert X, Y to Address
            // bltcmod is usually (width_in_bytes)
            // planeAddr is the start of the bitplane
            int byteOffset = (y1 * (bltcmod + 2)) + (x1 >> 3);
            int bitInByte = 7 - (x1 & 7);
            
            //plotPixel(planeAddr + byteOffset, 1 << bitInByte);
            lastY = y1;
        }

        if (x1 == x2 && y1 == y2) break;

        int e2 = 2 * err;
        if (e2 > -dy) {
            err -= dy;
            x1 += sx;
        }
        if (e2 < dx) {
            err += dx;
            y1 += sy;
        }
    }
}

void Blitter::Instant(){


    countDown--;
    
    if(countDown > 0){
        return;
    }
    
    //All operations start with a Zero Flag
    Gayle* b = ((Gayle*)bus);
    
    if(bltcon1 & 1){
        
  

            //Line Mode
            // printf("Blitter Line Mode\n");

             int octCode      = (bltcon1 >> 2) & 7;
             int startPixel   = bltcon0 >> 12;
             int minterm      = bltcon0 & 0xFF;
             int patternShift = bltcon1 >> 12;
             int d            = 0;
            bool onedot      = (bltcon1 & 0x0002); // Bit 1 of BLTCON1
             bool moved_v     = true;             // In ONEDOT mode, always plot the first pixel
         
             uint16_t pattern = bltbdat;
             pattern = (pattern >> patternShift) | (pattern << (16 - patternShift));

             bltsizh = bltsizv;

             int planeAddr = bltcpt & 0x1FFFFE;

             if(octCode == 2 || octCode == 5 || octCode == 7){
                 startPixel = 15 - startPixel;
                 planeAddr += 1;
             }

        
        auto plotPixel = [&](uint32_t byteAddr, uint16_t mask) {
            // If One-Dot is on, only plot if we just moved to a NEW scanline
            if (onedot && !moved_v) return;

            uint16_t pixel = b->chipram->Read16(byteAddr);
            pixel = logicFunction(minterm, mask, pattern, pixel);
            b->chipram->Write16(byteAddr, pixel);
            
            if (pixel != 0) {
                b->chipset->DMACON(true, 0x2000);
            }
            
            // Once we plot a pixel for this scanline, clear the flag
            moved_v = false;
        };

        // 3. Update the stepBresenham lambda to signal vertical movement
        auto stepBresenham = [&](int &d_ref, int sign, bool &mv_ref, bool yIsMajor) {
            if ((int16_t)bltapt >= 0) { // Note: Use >= 0 for standard hardware behavior
                bltapt += (int16_t)bltamod;
                d_ref += sign;
                
                // If X is major, a D >= 0 move means we stepped vertically
                if (!yIsMajor) mv_ref = true;
            } else {
                bltapt += (int16_t)bltbmod;
            }
            
            // If Y is major, every single step is a vertical move
            if (yIsMajor) mv_ref = true;

            bltsizv--;
            pattern = (pattern >> 1) | (pattern << 15);
        };
        
        
         switch(octCode) {
             case 0: // Right & Down (X > Y)
                 while(bltsizv) {
                     int i = bltsizh - bltsizv;
                     int offset = d + startPixel;
                     plotPixel((planeAddr + (offset >> 3) + (i * bltcmod)) & ~1, 0x8000 >> (offset & 15));
                     stepBresenham(d, 1, moved_v, true); // Horizontal +, check for vertical move
                 }
                 break;

             case 1: // Right & Up (X > Y)
                 while(bltsizv) {
                     int i = bltsizh - bltsizv;
                     int offset = d + startPixel;
                     plotPixel((planeAddr + (offset >> 3) - (i * bltcmod)) & ~1, 0x8000 >> (offset & 15));
                     stepBresenham(d, 1, moved_v, true);
                 }
                 break;

             case 2: // Left & Up (X > Y)
                 while(bltsizv) {
                     int i = bltsizh - bltsizv;
                     int offset = d + startPixel;
                     plotPixel((planeAddr - (offset >> 3) + (i * bltcmod)) & ~1, 0x0001 << (offset & 15));
                     stepBresenham(d, 1, moved_v, true);
                 }
                 break;

             case 3: // Left & Down (X > Y)
                 while(bltsizv) {
                     int i = bltsizh - bltsizv;
                     int offset = d + startPixel;
                     plotPixel((planeAddr + (offset >> 3) - (i * bltcmod)) & ~1, 0x8000 >> (offset & 15));
                     stepBresenham(d, -1, moved_v, true);
                 }
                 break;

             case 4: // Down & Right (Y > X)
                 while(bltsizv) {
                     int i = bltsizh - bltsizv;
                     int offset = i + startPixel;
                     plotPixel((planeAddr + (offset >> 3) + (d * bltcmod)) & ~1, 0x8000 >> (offset & 15));
                     stepBresenham(d, 1, moved_v, false);
                 }
                 break;

             case 5: // Down & Left (Y > X)
                 while(bltsizv) {
                     int i = bltsizh - bltsizv;
                     int offset = i + startPixel;
                     plotPixel((planeAddr - (offset >> 3) + (d * bltcmod)) & ~1, 0x0001 << (offset & 15));
                     stepBresenham(d, 1, moved_v, false);
                 }
                 break;

             case 6: // Up & Right (Y > X)
                 while(bltsizv) {
                     int i = bltsizh - bltsizv;
                     int offset = i + startPixel;
                     plotPixel((planeAddr + (offset >> 3) - (d * bltcmod)) & ~1, 0x8000 >> (offset & 15));
                     stepBresenham(d, 1, moved_v, false);
                 }
                 break;

             case 7: // Up & Left (Y > X)
                 while(bltsizv) {
                     int i = bltsizh - bltsizv;
                     int offset = i + startPixel;
                     plotPixel((planeAddr - (offset >> 3) - (d * bltcmod)) & ~1, 0x0001 << (offset & 15));
                     stepBresenham(d, 1, moved_v, false);
                 }
                 break;
         }

            
            bltsizh = 0;
            bltsizv = 0;
        
        
        }else{
            
            //Area Copy Blitter
            //printf("Blitter Copy Mode: %d\n",count);
           //printf("blit %d: A-%06x (%d) B-%06x (%d) C-%06x (%d) D-%06x (%d) W-%d H-%d\n",count,bltapt,bltamod,bltbpt,bltbmod,bltcpt,bltcmod,bltdpt,bltdmod,bltsizh,bltsizv);
           //printf("bltcon0-%04x bltcon1-%04x afwm-%04x alwm-%04x\n", bltcon0, bltcon1, bltafwm, bltalwm);

            
            int useMask = bltcon0 >> 8;
            int shiftA = bltcon0 >> 12;
            int shiftB = bltcon1 >> 12;
            int minterm = bltcon0 & 255;
            int xIncrement = 2; // 1 for words, 2 for bytes
            int fillmode = (bltcon1 & 0x18) >> 3; // 1= Inclusive Fill, 2 = Exclusive Fill
            int fillCarryInput = (bltcon1 & 0x4) >> 2;  //Fill carry input value
            
            //if descend mode is on.
            if((bltcon1 & 2)){
                xIncrement = -2;
                
            }
            
        
            uint16_t afwm = bltafwm;
            uint16_t alwm = bltalwm;
            
            int firstHWord =  bltsizh;

            
            //Word Align all address
            bltapt &= 0xFFFFFFFE;
            bltbpt &= 0xFFFFFFFE;
            bltcpt &= 0xFFFFFFFE;
            bltdpt &= 0xFFFFFFFE;

            
            uint16_t previousA = 0;
            uint16_t previousB = 0;
            uint16_t channelA = bltadat;
            uint16_t channelB = bltbdat;
            uint16_t channelD = 0;
           
            while(bltsizv){
                
                uint16_t fillCarry = fillCarryInput;  // reset per row
                bltsizh = firstHWord; //reset the h counter
                
                while(bltsizh){

                    
                    //Channel A
                    if(useMask & 8){
                        bltadat = b->chipram->Read16(bltapt);
                        bltapt += xIncrement;
                    }
                    channelA = bltadat;
                    
                    //Channel B
                    if(useMask & 4){
                        bltbdat = b->chipram->Read16(bltbpt);
                        bltbpt += xIncrement;
                    }
                    channelB = bltbdat;
                    
                    //Channel C
                    if(useMask & 2){
                        bltcdat = b->chipram->Read16(bltcpt);
                        bltcpt += xIncrement;
                    }
                    
                    
                    //Masking section

                    if(bltsizh==firstHWord){
                        channelA = channelA & afwm;
                    }
                        
                    if(bltsizh == 1){
                        channelA = channelA & alwm;
                    }
                    
                    
                    uint16_t A = channelA; //Need to record the masked A for next cycle (Thanks to aros-sg on eab)
                    
                    //shifting section ******************
                    
                    if(xIncrement == -2){
                        
                        channelA = (previousA >> (16-shiftA)) | (channelA << shiftA);
                        channelB = (previousB >> (16-shiftB)) | (channelB << shiftB);
                        
                    }else{
                        
                        channelA = (previousA << (16-shiftA)) | (channelA >> shiftA);
                        channelB = (previousB << (16-shiftB)) | (channelB >> shiftB);
                        
                    }
                    
                    
                    
                    previousA = A;
                    previousB = bltbdat;
                    
                    
                    channelD = logicFunction(minterm, channelA, channelB, bltcdat);
                    
                    
                    // Corrected Fill Logic
                    if(fillmode && (xIncrement == -2)) {
                        uint16_t filledWord = 0;
                                                
                        /*
                        if(fillmode==1){
                            

                            
                            
                        }else{
                            
                            for(int i = 0; i < 16; ++i){
                                int current = (channelD >> i) & 0x1 ;
                                
                                if(current){
                                    fillCarry = 1 - fillCarry;
                                }
                                filledWord |= fillCarry << i;
                            }
                            
                            
                        }
                       */
                        
                        
                       // if (fillmode && (xIncrement == -2)) {
                           // uint16_t filledWord = 0;
                        for(int bit = 0; bit < 16; bit++) {
                            uint16_t inputBit = (channelD >> bit) & 1;
                            
                            // 1. Determine output based on OLD carry
                            if(fillmode == 1) { // Inclusive
                                if(fillCarry | inputBit) filledWord |= (1 << bit);
                            } else {            // Exclusive
                                if(fillCarry)            filledWord |= (1 << bit);
                            }

                            // 2. Toggle carry for the NEXT bit
                            fillCarry ^= inputBit;
                        }
                      
                        
                        
                        channelD = filledWord;
                         
                        }
                
                
                    
                    
                    //Zero Flag - If any Channel D word is non zero then clear the flag
                    if(channelD != 0){
                        b->chipset->DMACON(true, 0x2000); // Clear blitter zero flag
                    }
                    
                    
                    //Channel D
                    if(useMask & 1){
                        b->chipram->Write16(bltdpt, channelD);
                        bltdpt += xIncrement;
                    }
                    
                    

                    bltsizh -= 1;
                }
                
                
                if(xIncrement == -2){
                    bltapt -= bltamod;
                    bltbpt -= bltbmod;
                    bltcpt -= bltcmod;
                    bltdpt -= bltdmod;
                }else{
                
                    bltapt += bltamod;
                    bltbpt += bltbmod;
                    bltcpt += bltcmod;
                    bltdpt += bltdmod;
                }
                
                //bltadat = channelA;
                bltsizv -= 1;
            }
            
        }
    
    bltsize = 0; // all done;
    b->chipset->DMACON(true, 0x4000); // Clear Blitter busy
    b->chipset->INTREQ(true, 0x8040);  // Raise Blitter interrupt
    
}




// Register handlers - all follow same signature
uint16_t Blitter::BLTCON0 (bool isWrite, uint16_t value){
    if(isWrite){
        bltcon0 = value;
        return 0;
    }
    return bltcon0;
}
uint16_t Blitter::BLTCON1 (bool isWrite, uint16_t value){
    if(isWrite){
        bltcon1 = value;
        return 0;
    }
    return bltcon1;
}
uint16_t Blitter::BLTAFWM (bool isWrite, uint16_t value){
    if(isWrite){
        bltafwm = value;
        return 0;
    }
    return bltafwm;
}
uint16_t Blitter::BLTALWM (bool isWrite, uint16_t value){
    if(isWrite){
        bltalwm = value;
        return 0;
    }
    return bltalwm;
}
uint16_t Blitter::BLTCPTH (bool isWrite, uint16_t value){
    if(isWrite){
        bltcpt =  (bltcpt & 0xFFFF) | (value << 16);
        return 0;
    }
    return bltcpt >> 16;
}
uint16_t Blitter::BLTCPTL (bool isWrite, uint16_t value){
    if(isWrite){
        bltcpt =  (bltcpt & 0xFFFF0000) | (value);
        return 0;
    }
    return bltcpt;
}
uint16_t Blitter::BLTBPTH (bool isWrite, uint16_t value){
    if(isWrite){
        bltbpt =  (bltbpt & 0xFFFF) | (value << 16);
        return 0;
    }
    return bltbpt >> 16;
}
uint16_t Blitter::BLTBPTL (bool isWrite, uint16_t value){
    if(isWrite){
        bltbpt =  (bltbpt & 0xFFFF0000) | (value);
        return 0;
    }
    return bltbpt;
}
uint16_t Blitter::BLTAPTH (bool isWrite, uint16_t value){
    if(isWrite){
        bltapt =  (bltapt & 0xFFFF) | (value << 16);
        return 0;
    }
    return bltapt >> 16;
}
uint16_t Blitter::BLTAPTL (bool isWrite, uint16_t value){
    if(isWrite){
        bltapt =  (bltapt & 0xFFFF0000) | (value);
        return 0;
    }
    return bltapt;
}
uint16_t Blitter::BLTDPTH (bool isWrite, uint16_t value){
    if(isWrite){
        bltdpt =  (bltdpt & 0xFFFF) | (value << 16);
        return 0;
    }
    return bltdpt >> 16;
}
uint16_t Blitter::BLTDPTL (bool isWrite, uint16_t value){
    if(isWrite){
        bltdpt =  (bltdpt & 0xFFFF0000) | (value);
        return 0;
    }
    return bltdpt;
}




uint16_t Blitter::BLTSIZE (bool isWrite, uint16_t value){  // OCS - starts blit
    if(isWrite){
        bltsize = value;    // Keep a copy of the value actually written to the register
        BLTSIZV(true, value >> 6);   // BLTSIZV
        BLTSIZH(true, value & 0x3F); // BLTSIZH
    }
    return bltsize;
}
uint16_t Blitter::BLTSIZV (bool isWrite, uint16_t value){  // ECS
    if(isWrite){
        bltsizv =  value;
        return 0;
    }
    return bltsizv;
}
uint16_t Blitter::BLTSIZH (bool isWrite, uint16_t value){  // ECS - starts blit
    if(isWrite){
        bltsizh =  value;
        ((Gayle*)bus)->chipset->DMACON(true, 0xC000 | 0xA000); // Set Blitter busy and Set blitter zero flags
        //Instant();                                                                   //Kick off the blitter, and compelte immediately
        //countDown = bltsizh * bltsizv * 32; //delay the Blitter   //Delay the Blitter to better emulate a real amiga
        return 0;
    }
    return bltsizh;
}



uint16_t Blitter::BLTCMOD (bool isWrite, uint16_t value){
    if(isWrite){
        bltcmod =  value;
        return 0;
    }
    return bltcmod;
}
uint16_t Blitter::BLTBMOD (bool isWrite, uint16_t value){
    if(isWrite){
        bltbmod =  value;
        return 0;
    }
    return bltbmod;
}
uint16_t Blitter::BLTAMOD (bool isWrite, uint16_t value){
    if(isWrite){
        bltamod =  value;
        return 0;
    }
    return bltamod;
}
uint16_t Blitter::BLTDMOD (bool isWrite, uint16_t value){
    if(isWrite){
        bltdmod =  value;
        return 0;
    }
    return bltdmod;
}
uint16_t Blitter::BLTCDAT (bool isWrite, uint16_t value){
    if(isWrite){
        bltcdat =  value;
        return 0;
    }
    return bltcdat;
}
uint16_t Blitter::BLTBDAT (bool isWrite, uint16_t value){
    if(isWrite){
        bltbdat =  value;
        return 0;
    }
    return bltbdat;
}
uint16_t Blitter::BLTADAT (bool isWrite, uint16_t value){
    if(isWrite){
        bltadat =  value;
        return 0;
    }
    return bltadat;
}
uint16_t Blitter::BLTDDAT (bool isWrite, uint16_t value){
    if(isWrite){
        bltddat =  value;
        return 0;
    }
    return bltddat;
}
