//!@author mucki (coding@mucki.dev)
//!@copyright Copyright (C) 2026
//! please see original woody-opl project (https://github.com/rofl0r/woody-opl) for licensing terms.
#pragma once

#include "./opl.h"
#include "oplite.h" // for InstrumentDefinitions

class Woody
{
private:
    inline static constexpr uint8_t KeyOn = 0x20;
    inline static constexpr uint8_t Carrier[9] = { 3, 4, 5, 11, 12, 13, 19, 20, 21 };
    inline static constexpr uint8_t Modulator[9] = { 0, 1, 2, 8, 9, 10, 16, 17, 18 };

public:
    Woody(uint32_t sampleRate=32000) :
        instruments{nullptr},
        channelCommand{0}
    {
        adlib_init(sampleRate);
        adlib_write(0x01, 0x20); // enable waveform selection
    }

    void setInstruments(const InstrumentDefinitions* defs)
    {
        instruments = defs;
    }
 
    void keyOn(uint8_t channel, uint8_t note, uint8_t instrument, uint8_t attenuation=0)
    {
        if ((instruments==nullptr) || (instrument>=175)) return;
        const auto& instrumentDef = instruments->instruments[instrument];
        const auto& voice = instrumentDef.voices[0];
        if (instrumentDef.fixedPitch)
        {
            note = instrumentDef.fixedPitchNote;
        }
        else
        {
            note += voice.baseNoteOffset;
        }

        uint8_t feedback=voice.feedback << 1;
        if (voice.additive) feedback |= 1;
        adlib_write(0xC0 + channel, feedback);

        for (int i=0; i<2; ++i)
        {
            const auto& opDef = i==0 ? voice.modulator : voice.carrier;
            uint8_t op = i == 0 ? Modulator[channel] : Carrier[channel];

            const uint8_t* opDefBytes = reinterpret_cast<const uint8_t*>(&opDef);
            adlib_write(0x20 + op, opDefBytes[0]);
            uint8_t level = opDef.attenuation + attenuation;
            if (level > 63) level=63;
            level |= opDef.keyScalingOfLevel << 6;
            adlib_write(0x40 + op, level);
            adlib_write(0x60 + op, opDefBytes[1]);
            adlib_write(0x80 + op, opDefBytes[2]);
            adlib_write(0xE0 + op, opDefBytes[3]);
        }

        float frequency = 440.0 * std::pow(2.0f, (float(note) - 69.0f) / 12.0f);
        uint32_t fnum = frequency;
        uint32_t block = 0;
        while ((fnum >= 1024) && (block < 7))
        {
            fnum >>=1;
            block++;
        }
        if (fnum >= 1024) fnum=1023;
        uint16_t command = fnum | (block << 10);

        channelCommand[channel] = command;
        adlib_write(0xA0 + channel, command & 0xFF);
        adlib_write(0xB0 + channel, (command >> 8) | KeyOn);
    }

    void keyOff(uint8_t channel, uint8_t)
    {
        auto cmd = channelCommand[channel];
        adlib_write(0xB0+channel, cmd >> 8);
    }

    uint32_t getSamples(int8_t* samples, uint32_t sampleCount) const
    {
        int16_t buffer[32000];
        uint32_t ofs=0;
        while (ofs < sampleCount)
        {
            auto chunk = std::min<uint32_t>(32000, sampleCount-ofs);
            adlib_getsample(buffer, chunk);
            for (uint32_t i=0; i<chunk; ++i)
            {
                int16_t val = buffer[i] / 32;
                if (val > 127) val=127;
                else if (val<-128) val=-128;
                samples[ofs+i] = val;
            }
            ofs += chunk;
        }
        return sampleCount;
    }

private:
    const InstrumentDefinitions* instruments;
    uint16_t channelCommand[9];
};

#include "opl.c"