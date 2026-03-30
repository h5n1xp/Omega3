//
//  Paula.cpp
//  SDL3Test
//
//  Created by Matt Parsons on 20/03/2026.
//
//  Paula – Amiga OCS audio chip, fire-and-forget implementation.
//
//  The SDL audio callback reads samples directly from chip RAM using the
//  current register values (period, volume).  The DMA thread only does
//  lightweight DMACON edge detection to start/stop channels.
//
//  When a buffer runs out the callback reloads from lc/len and fires an
//  interrupt so the CPU can set up the next buffer at its leisure.
//

#include "Paula.hpp"
#include "MemoryGate.hpp"

//static constexpr float PAULA_CLOCK = 3546895.f;  // PAL colour-clock Hz
static constexpr float PAULA_CLOCK = 3579545.f;   // NTSC colour-clock Hz
static constexpr float OUTPUT_RATE = 48000.f;


// ─────────────────────────────────────────────────────────────────────────────
void Paula::Init(MGate* cr, uint16_t* dc){
    chipram      = cr;
    dmaconPtr    = dc;
}

void Paula::OpenAudio(){
    SDL_SetHint(SDL_HINT_AUDIO_DEVICE_SAMPLE_FRAMES, "128");

    SDL_AudioSpec spec{};
    spec.format   = SDL_AUDIO_S16;
    spec.channels = 2;
    spec.freq     = OUTPUT_RATE;

    audioStream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, AudioCallback, this);

    if (!audioStream) {
        SDL_Log("Paula: failed to open audio – %s", SDL_GetError());
        return;
    }
    SDL_ResumeAudioStreamDevice(audioStream);
}


// ─────────────────────────────────────────────────────────────────────────────
// Load / Reload
// ─────────────────────────────────────────────────────────────────────────────


void Paula::Load(int i){
    if(channel[i].len < 1){
        channel[i].playing = false;
        return;
    }
    channel[i].pt           = channel[i].lc;
    channel[i].bytesRemaining = static_cast<float>(channel[i].len * 2);
    channel[i].index        = 0.f;
}

void Paula::Reload(int i){
    
    Load(i);
    
    //Let the CPU know we need the location of the next part of the buffer.
    if(InterruptCallback){
        InterruptCallback(0x8000 | (0x0080 << i));
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// SDL audio callback – runs on the SDL audio thread
//
// Reads 8-bit signed samples directly from chip RAM at the address and rate
// dictated by the current register values.  Period and volume changes take
// effect immediately (no latency beyond the device buffer).
// ─────────────────────────────────────────────────────────────────────────────


int16_t Paula::GetSample(int i){
    
    int8_t sample = (int8_t)chipram->Read8(channel[i].pt + (int)channel[i].index);
    
    int16_t retval = sample * channel[i].vol;
    channel[i].index += channel[i].incVal;
    channel[i].bytesRemaining -= channel[i].incVal;
 
    //if we run out of sample data, then load in the next set of values from the registers
    if(channel[i].bytesRemaining < 1.0){
        Reload(i);
    }
 

    
    return retval;
}

void SDLCALL Paula::AudioCallback(void* userdata, SDL_AudioStream* stream, int additional_amount, int /*total_amount*/){
    Paula* self = static_cast<Paula*>(userdata);

    int framesNeeded = additional_amount / static_cast<int>(sizeof(int16_t) * 2);

    static int16_t out[1024];          // max 512 stereo frames
    if (framesNeeded > 512) framesNeeded = 512;

    
    // Confirm with the DMA which channels are required for this Audio frame
    uint16_t dmacon = *self->dmaconPtr;
    
    if((dmacon & 0x201) == 0x201){
        if(self->channel[0].bytesRemaining > 0){
            if(!self->channel[0].playing){
                self->channel[0].playing = true;
                if(self->InterruptCallback){
                    self->InterruptCallback(0x8000 | (0x0080 << 0));
                }
            }
        }
    } else{
        self->channel[0].playing = false;
    }

    if((dmacon & 0x202) == 0x202){
        if(self->channel[1].bytesRemaining > 0){
            if(!self->channel[1].playing){
                self->channel[1].playing = true;
                if(self->InterruptCallback){
                    self->InterruptCallback(0x8000 | (0x0080 << 1));
                }
            }
        }
    } else{
        self->channel[1].playing = false;
    }

    if((dmacon & 0x204) == 0x204){
        if(self->channel[2].bytesRemaining > 0){
            if(!self->channel[2].playing){
                self->channel[2].playing = true;
                if(self->InterruptCallback){
                    self->InterruptCallback(0x8000 | (0x0080 << 2));
                }
            }
        }
    }else{
        self->channel[2].playing = false;
    }

    if((dmacon & 0x208) == 0x208){
       if(self->channel[3].bytesRemaining > 0){
            if(!self->channel[3].playing){
                self->channel[3].playing = true;
                if(self->InterruptCallback){
                    self->InterruptCallback(0x8000 | (0x0080 << 3));
                }
            }
        }
    }else{
        self->channel[3].playing = false;

    }
    

    
    //Build The Audio Frame
    //We could use the AUDxDAT Register here to allow CPU driven Audio
    //but that is out of scope for this version
    for (int f = 0; f < framesNeeded; ++f) {

        int32_t left  = 0;
        int32_t right = 0;

        if(self->channel[0].playing){
            left = self->GetSample(0);
        }
        
        if(self->channel[3].playing){
            left += self->GetSample(3);
        }
        
        if(self->channel[1].playing){
            right = self->GetSample(1);
        }
        if(self->channel[2].playing){
            right += self->GetSample(2);
        }

        // Scale to fill S16 range (max per channel: 127*64 = 8128, two channels = 16256) --- 1.65432 is the Master output volume, maximum value being 2, but that sounds horrible
        out[f * 2    ] = static_cast<int16_t>(left  * 1.65432);
        out[f * 2 + 1] = static_cast<int16_t>(right * 1.65432);
    }

    SDL_PutAudioStreamData(stream, out, framesNeeded * static_cast<int>(sizeof(int16_t) * 2));
}


// ─────────────────────────────────────────────────────────────────────────────
// Register handlers
// ─────────────────────────────────────────────────────────────────────────────

uint16_t Paula::AUDxLCH(int ch, bool isWrite, uint16_t value){
    if (isWrite) {
        channel[ch].lc = (channel[ch].lc & 0x0000FFFF) | (value << 16);
        return 0;
    }
    return static_cast<uint16_t>(channel[ch].lc >> 16);
}

uint16_t Paula::AUDxLCL(int ch, bool isWrite, uint16_t value){
    if (isWrite) {
        channel[ch].lc = (channel[ch].lc & 0xFFFF0000) | (value & 0xFFFE);
        return 0;
    }
    return static_cast<uint16_t>(channel[ch].lc & 0xFFFF);
}

uint16_t Paula::AUDxLEN(int ch, bool isWrite, uint16_t value){
    if (isWrite) {
        channel[ch].len = value;
        
        // Load immediately if DMA is off for this channel (CPU-driven playback / rapid
        // note change). Check both master enable (bit 9) and channel bit.
        uint16_t ints = (0x200 | (1 << ch));
        if((*dmaconPtr & ints) != ints){
            Load(ch);
        }
        
        return 0;
    }
    return channel[ch].len;
}

uint16_t Paula::AUDxPER(int ch, bool isWrite, uint16_t value){
    if (isWrite) {
        if(value < 110) value = 110; // As per the Amiga HRM, lowest possible period
        channel[ch].per = value;
        channel[ch].incVal = (PAULA_CLOCK / value) / OUTPUT_RATE;
        return 0;
    }
    return channel[ch].per;
}

uint16_t Paula::AUDxVOL(int ch, bool isWrite, uint16_t value){
    if (isWrite) {
        channel[ch].vol = value;
        return 0;
    }
    return channel[ch].vol;
}

uint16_t Paula::AUDxDAT(int ch, bool isWrite, uint16_t value){
    printf("CPU Driven Audio, This is not implmented yet!\n");
    InterruptCallback(0x8000 | (0x0080 << ch));
    return 0;
}
