#include "opl.h"
#include <stdio.h>
#include <stdlib.h>

void DWORD(FILE* f, uint32_t val)
{
    fwrite(&val, 4, 1, f);
}

void WORD(FILE* f, uint16_t val)
{
    fwrite(&val, 2, 1, f);
}

void writeWAV(const char* filename, int16_t* samples, size_t sampleCount, size_t sampleRate)
{
    FILE* file=fopen(filename, "wb");

    fwrite("RIFF", 1, 4, file);
    DWORD(file, sampleCount*2+36);
    fwrite("WAVE", 1, 4, file);
    fwrite("fmt ", 1, 4, file);
    DWORD(file, 16);
    WORD(file, 1);               /* WAVE_FORMAT_PCM */
    WORD(file, 1);               /* channel 1=mono,2=stereo */
    DWORD(file, sampleRate);     /* samplesPerSec */
    DWORD(file, 2 * sampleRate); /* bytesPerSec */
    WORD(file, 2);               /* blockSize */
    WORD(file, 16);              /* bitsPerSample */
    fwrite("data", 1, 4, file);
    DWORD(file, 2 * sampleCount);
    fwrite(samples, 2, sampleCount, file);
    fclose(file);
}

int main(int argc, char** argv)
{
    if (argc < 6)
    {
        printf("Usage: %s <samplerate> <attack> <decay> <sustain> <release> [<onSamples> <offSamples]\n", argv[0]);
        return -1;
    }

    int samplerate = atoi(argv[1]);
    int attack = atoi(argv[2]);
    int decay = atoi(argv[3]);
    int sustain = atoi(argv[4]);
    int release = atoi(argv[5]);
    uint8_t AD = (attack << 4) | decay;
    uint8_t SR = (sustain << 4) | release;

    int onSamples=samplerate/2;
    int offSamples=samplerate/2;
    if (argc >=8)
    {
        onSamples = atoi(argv[6]);
        offSamples = atoi(argv[7]);
    }

    adlib_init(samplerate);
    adlib_write(0x01, 0x20); // enable waveform selection

    // operator 0 == modulator, channel 0
    adlib_write(0x20, 0x21);    // tremolo off, vibrato off, sustain, KSR low, frequency multipler 1
    adlib_write(0x40, 0x3F);    // KSL off, level -63 (muted)
    adlib_write(0x60, 0x0F);    // attack 0 (never), decay 15 (instant)
    adlib_write(0x80, 0xFF);    // sustain 15 (silent), release 15 (instant)
    adlib_write(0xE0, 0x00);    // sine wave

    // operator 3 == carrier, channel 0
    adlib_write(0x23, 0x21);    // tremolo off, vibrato off, sustain, KSR low, frequency multipler 1
    adlib_write(0x43, 0x08);    // KSL off, level 0 (full volume)
    adlib_write(0x63, AD); 
    adlib_write(0x83, SR);
    adlib_write(0xE3, 0x08);    // sine wave envelope test pattern

    // channel 0
    adlib_write(0xC0, 0x00);    // no feedback, FM mode
    adlib_write(0xA0, 0xB8);    // frequency 440 hz
    adlib_write(0xB0, 0x21);    // key on, block 0, frequency 440 hz

    int16_t* buffer=malloc(2*(onSamples+offSamples));
    adlib_getsample(buffer, onSamples);
    adlib_write(0xB0, 0x01);    // key off, block 0, frequency 440 hz
    adlib_getsample(buffer+onSamples, offSamples);

    writeWAV("envelope.wav", buffer, onSamples+offSamples, samplerate);
    free(buffer);
    return 0;
}