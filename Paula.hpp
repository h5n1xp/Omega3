//
//  Paula.hpp
//  SDL3Test
//
//  Created by Matt Parsons on 20/03/2026.
//

#ifndef Paula_hpp
#define Paula_hpp

#include <stdint.h>
#include <atomic>
#include <functional>
#include "SDL3/SDL.h"

class MGate;

struct AudioChannel {

    // ── CPU-writable registers ───────────────────────────────────────────────
    uint32_t lc  = 0;       // sample pointer  (AUDxLCH / AUDxLCL)
    uint16_t len = 0;       // buffer length in words (AUDxLEN)
    uint16_t per = 200;     // period – lower = higher pitch (AUDxPER)
    uint16_t vol = 0;       // volume 0-64 (AUDxVOL)

    // ── Playback state (audio callback thread) ─────────────────────────────
    uint32_t pt        = 0;      // base address of current sample buffer
    float    index     = 0.f;    // fractional byte offset from pt
    float    incVal    = 0.406;
    float    bytesRemaining = 0.f;    // bytes remaining in current buffer
    std::atomic<bool> playing{false};
};

class Paula {
public:
    void Init(MGate* chipram, uint16_t* dmacon);
    void OpenAudio();

    std::function<void(uint16_t)> InterruptCallback;

    uint16_t AUDxLCH(int ch, bool isWrite, uint16_t value);
    uint16_t AUDxLCL(int ch, bool isWrite, uint16_t value);
    uint16_t AUDxLEN(int ch, bool isWrite, uint16_t value);
    uint16_t AUDxPER(int ch, bool isWrite, uint16_t value);
    uint16_t AUDxVOL(int ch, bool isWrite, uint16_t value);
    uint16_t AUDxDAT(int ch, bool isWrite, uint16_t value);

    AudioChannel channel[4];

private:
    void Reload(int i);
    void Load(int i);
    int16_t GetSample(int i);
    
    static void SDLCALL AudioCallback(void* userdata, SDL_AudioStream* stream, int additional_amount, int total_amount);

    SDL_AudioStream* audioStream = nullptr;

    MGate*    chipram    = nullptr;
    uint16_t* dmaconPtr  = nullptr;
};

#endif /* Paula_hpp */
