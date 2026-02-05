/*
 * sound.c - Simple tone generation for LED Football
 *
 * Generates simple waveforms to emulate the charming beeps and whistles
 * of the original LED handhelds. Not attempting hi-fi reproduction,
 * just capturing the spirit.
 */

#include "sound.h"
#include "raylib.h"
#include <stdlib.h>
#include <math.h>

#define SAMPLE_RATE 44100
#define PI 3.14159265358979323846f

/* Pre-generated sound buffers */
static Sound sndWhistleSingle;
static Sound sndWhistleDouble;
static Sound sndWhistleTriple;
static Sound sndTouchdown;
static Sound sndFieldGoal;
static Sound sndBlip;

/* Generate a square wave tone */
static short* GenerateSquareWave(float freq, float duration, float volume, int *outSamples) {
    int samples = (int)(SAMPLE_RATE * duration);
    short *data = (short*)malloc(samples * sizeof(short));

    float period = SAMPLE_RATE / freq;
    short amplitude = (short)(32767 * volume);

    for (int i = 0; i < samples; i++) {
        /* Square wave: high for half period, low for other half */
        float phase = fmodf((float)i, period) / period;
        data[i] = (phase < 0.5f) ? amplitude : -amplitude;

        /* Apply simple envelope to reduce clicks */
        float env = 1.0f;
        int fadeLen = SAMPLE_RATE / 100;  /* 10ms fade */
        if (i < fadeLen) {
            env = (float)i / fadeLen;
        } else if (i > samples - fadeLen) {
            env = (float)(samples - i) / fadeLen;
        }
        data[i] = (short)(data[i] * env);
    }

    *outSamples = samples;
    return data;
}

/* Generate a whistle sound (frequency sweep) */
static short* GenerateWhistle(float startFreq, float endFreq, float duration, float volume, int *outSamples) {
    int samples = (int)(SAMPLE_RATE * duration);
    short *data = (short*)malloc(samples * sizeof(short));

    short amplitude = (short)(32767 * volume);

    for (int i = 0; i < samples; i++) {
        float t = (float)i / samples;
        float freq = startFreq + (endFreq - startFreq) * t;
        float period = SAMPLE_RATE / freq;

        /* Square wave */
        float phase = fmodf((float)i, period) / period;
        data[i] = (phase < 0.5f) ? amplitude : -amplitude;

        /* Envelope */
        float env = 1.0f;
        int fadeLen = SAMPLE_RATE / 50;
        if (i < fadeLen) {
            env = (float)i / fadeLen;
        } else if (i > samples - fadeLen) {
            env = (float)(samples - i) / fadeLen;
        }
        data[i] = (short)(data[i] * env);
    }

    *outSamples = samples;
    return data;
}

/* Concatenate sound buffers */
static short* ConcatBuffers(short **buffers, int *lengths, int count, int *outTotal) {
    int total = 0;
    for (int i = 0; i < count; i++) {
        total += lengths[i];
    }

    short *result = (short*)malloc(total * sizeof(short));
    int offset = 0;

    for (int i = 0; i < count; i++) {
        for (int j = 0; j < lengths[i]; j++) {
            result[offset++] = buffers[i][j];
        }
    }

    *outTotal = total;
    return result;
}

/* Add silence to a buffer */
static short* AddSilence(short *buffer, int bufferLen, int silenceMs, int *outLen) {
    int silenceSamples = (SAMPLE_RATE * silenceMs) / 1000;
    int total = bufferLen + silenceSamples;

    short *result = (short*)malloc(total * sizeof(short));

    for (int i = 0; i < bufferLen; i++) {
        result[i] = buffer[i];
    }
    for (int i = bufferLen; i < total; i++) {
        result[i] = 0;
    }

    *outLen = total;
    return result;
}

/* Create a raylib Sound from raw samples */
static Sound CreateSoundFromSamples(short *samples, int sampleCount) {
    Wave wave = {0};
    wave.frameCount = sampleCount;
    wave.sampleRate = SAMPLE_RATE;
    wave.sampleSize = 16;
    wave.channels = 1;
    wave.data = samples;

    Sound sound = LoadSoundFromWave(wave);
    /* Don't free samples yet - LoadSoundFromWave copies the data */
    return sound;
}

/* Generate the "Charge!" melody approximation */
static short* GenerateCharge(int *outSamples) {
    /* Simplified "Charge!" melody: G-C-E-G-E-G (ascending) */
    float notes[] = {392.0f, 523.3f, 659.3f, 784.0f, 659.3f, 784.0f};
    float durations[] = {0.12f, 0.12f, 0.12f, 0.2f, 0.1f, 0.3f};
    int noteCount = 6;

    short *buffers[6];
    int lengths[6];

    for (int i = 0; i < noteCount; i++) {
        buffers[i] = GenerateSquareWave(notes[i], durations[i], 0.3f, &lengths[i]);
    }

    int total;
    short *result = ConcatBuffers(buffers, lengths, noteCount, &total);

    /* Free individual buffers */
    for (int i = 0; i < noteCount; i++) {
        free(buffers[i]);
    }

    *outSamples = total;
    return result;
}

void Sound_Init(void) {
    short *samples;
    int len;

    /* Single whistle: short frequency sweep down */
    samples = GenerateWhistle(1200.0f, 800.0f, 0.2f, 0.35f, &len);
    sndWhistleSingle = CreateSoundFromSamples(samples, len);
    free(samples);

    /* Double whistle: two short whistles */
    short *w1 = GenerateWhistle(1200.0f, 800.0f, 0.15f, 0.35f, &len);
    int len1 = len;
    short *w1s = AddSilence(w1, len1, 80, &len);
    free(w1);

    short *w2 = GenerateWhistle(1200.0f, 800.0f, 0.15f, 0.35f, &len);
    int len2 = len;

    short *wbuffers[] = {w1s, w2};
    int wlengths[] = {len, len2};
    samples = ConcatBuffers(wbuffers, wlengths, 2, &len);
    sndWhistleDouble = CreateSoundFromSamples(samples, len);
    free(w1s);
    free(w2);
    free(samples);

    /* Triple whistle: three short whistles */
    w1 = GenerateWhistle(1200.0f, 800.0f, 0.12f, 0.35f, &len);
    len1 = len;
    w1s = AddSilence(w1, len1, 60, &len);
    free(w1);
    int len1s = len;

    w2 = GenerateWhistle(1200.0f, 800.0f, 0.12f, 0.35f, &len);
    len2 = len;
    short *w2s = AddSilence(w2, len2, 60, &len);
    free(w2);
    int len2s = len;

    short *w3 = GenerateWhistle(1000.0f, 600.0f, 0.2f, 0.35f, &len);
    int len3 = len;

    short *tbuffers[] = {w1s, w2s, w3};
    int tlengths[] = {len1s, len2s, len3};
    samples = ConcatBuffers(tbuffers, tlengths, 3, &len);
    sndWhistleTriple = CreateSoundFromSamples(samples, len);
    free(w1s);
    free(w2s);
    free(w3);
    free(samples);

    /* Touchdown: Charge melody */
    samples = GenerateCharge(&len);
    sndTouchdown = CreateSoundFromSamples(samples, len);
    free(samples);

    /* Field goal: ascending tones */
    short *fg1 = GenerateSquareWave(523.3f, 0.15f, 0.3f, &len);
    int fglen1 = len;
    short *fg2 = GenerateSquareWave(659.3f, 0.15f, 0.3f, &len);
    int fglen2 = len;
    short *fg3 = GenerateSquareWave(784.0f, 0.25f, 0.3f, &len);
    int fglen3 = len;

    short *fgbuffers[] = {fg1, fg2, fg3};
    int fglengths[] = {fglen1, fglen2, fglen3};
    samples = ConcatBuffers(fgbuffers, fglengths, 3, &len);
    sndFieldGoal = CreateSoundFromSamples(samples, len);
    free(fg1);
    free(fg2);
    free(fg3);
    free(samples);

    /* Blip: very short tone */
    samples = GenerateSquareWave(880.0f, 0.03f, 0.2f, &len);
    sndBlip = CreateSoundFromSamples(samples, len);
    free(samples);
}

void Sound_Play(SoundEvent event) {
    switch (event) {
        case SOUND_WHISTLE_SINGLE:
            PlaySound(sndWhistleSingle);
            break;
        case SOUND_WHISTLE_DOUBLE:
            PlaySound(sndWhistleDouble);
            break;
        case SOUND_WHISTLE_TRIPLE:
            PlaySound(sndWhistleTriple);
            break;
        case SOUND_TOUCHDOWN:
            PlaySound(sndTouchdown);
            break;
        case SOUND_FIELD_GOAL:
            PlaySound(sndFieldGoal);
            break;
        case SOUND_BLIP:
            PlaySound(sndBlip);
            break;
        default:
            break;
    }
}

void Sound_Cleanup(void) {
    UnloadSound(sndWhistleSingle);
    UnloadSound(sndWhistleDouble);
    UnloadSound(sndWhistleTriple);
    UnloadSound(sndTouchdown);
    UnloadSound(sndFieldGoal);
    UnloadSound(sndBlip);
}
