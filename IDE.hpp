//
//  IDE.h
//  Omega2
//
//  Created by Matt Parsons on 10/01/2024.
//

#ifndef IDE_h
#define IDE_h

#include "stdint.h"
#include "CIA.hpp"  // So we can flash the drive LED

void InitIDE(char* path);
void CloseIDE(void);

void IDESetCIA(CIA* cia);

int GayleCheck(int value);

int ReadIDE(int size, uint32_t address);
void WriteIDE(int size, uint32_t address, uint32_t value);

int GetIDEIndex(void);

void IDECycle(void);


#endif /* IDE_h */
