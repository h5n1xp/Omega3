//
//  Drives.hpp
//  SDL3Test
//
//  Created by Matt Parsons on 22/02/2026.
//

#ifndef Drives_hpp
#define Drives_hpp

#include <stdio.h>
#include <stdint.h>
#include <string>

static constexpr int MFM_TRACK_WORDS = 12668;
static constexpr int ADF_SIZE = 901120; // 80 tracks * 2 sides * 11 sectors * 512 bytes

class Floppy{
public:
    bool writeProtect = false;
    bool motor = false;
    bool ready = false;
    bool track0 = false;
    bool change = true; //Waiting for disk insertion

    int side = 0;
    int direction = 1;

    void step();
    void SetIDMode();

    bool DiskPresent();
    int getTrack() { return track; }

    void InsertDisk(const char* path);
    void EjectDisk();
    void EncodeMFMTrack();

    uint16_t mfmTrack[MFM_TRACK_WORDS];
    int mfmTrackLength = 0;

private:

    bool IDMode = false;
    int IDCountdown = 0;    // set to 32 to count the ID clocking bits.
    int track = 0;
    uint8_t* adfImage = nullptr;
    size_t adfSize = 0;
    std::string filePath;
    bool trackDirty = false;

};



class Drives{
public:

    void selectDisk(int);
    void updatePRB(int driveNum, bool motorOn, int side, int direction, bool stepPulse);

    bool motor();
    bool track0();
    bool ready();
    bool writeProtect();
    bool change();
    int side();
    int direction();

    void setSide(int);
    void setDirection(int);
    void setMotor(bool);
    void setIDMode(int);

    void step();

    Floppy* getSelectedDisk();

    Floppy disk[4];

    int currentDisk = -1;
private:

    bool IDMode = false;
    int IDCountdown = 0;    // set to 32 to count the ID clocking bits.
    bool lastMotorState = false;

};



#endif /* Drives_hpp */
