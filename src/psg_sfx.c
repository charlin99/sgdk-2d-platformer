#include "psg_sfx.h"

typedef struct { bool active; PSGSound sound; u16 age; } Voice;
// Tone 0: jump/damage; tone 1: coin/life/score tick; tone 2: checkpoint;
// Victory uses tones 0 and 2, leaving tone 1 for the bonus tally.
// noise 3: footsteps/squish. Important events take priority on shared voices.
static Voice voices[4];

// Two bars at 120 BPM, in sixteenth notes with a sustained final beat.
static const u16 finale_melody[] = {
    523, 659, 784, 0, 1047, 988, 880, 784,
    698, 880, 1047, 0, 880, 784, 698, 659,
    587, 698, 880, 698, 784, 988, 1175, 988,
    1047
};
#define FINALE_CADENCE 180
#define FINALE_DURATION 240

static void render_voice(u16 channel)
{
    Voice *v = &voices[channel];
    const u16 t = v->age * 60 / (SYS_isPAL() ? 50 : 60);
    const u16 duration = v->sound == PSG_SFX_FINALE ? FINALE_DURATION :
        v->sound == PSG_SFX_VICTORY ? 120 : v->sound == PSG_SFX_DEATH ? 48 :
        v->sound == PSG_SFX_PAUSE ? 12 : v->sound == PSG_SFX_CHECKPOINT ? 24 :
        v->sound == PSG_SFX_SQUISH ? 9 : v->sound == PSG_SFX_LIFE ? 30 :
        v->sound == PSG_SFX_HURT ? 18 : v->sound == PSG_SFX_STEP ? 3 :
        v->sound == PSG_SFX_SCORE_TICK ? 2 : v->sound == PSG_SFX_COIN ? 10 : 12;
    if (t >= duration)
    {
        PSG_setEnvelope(channel, PSG_ENVELOPE_MIN);
        v->active = FALSE;
        return;
    }
    u16 frequency = 0;
    u16 envelope = 4 + t * 11 / duration;
    switch (v->sound)
    {
        case PSG_SFX_FINALE:
        {
            // C, F, D minor, G, then a sustained C-major resolution.
            static const u16 bass[] = {131, 175, 147, 196, 131};
            static const u16 harmony[] = {330, 349, 349, 392, 330};
            const u16 chord = t < 120 ? t / 60 : t < FINALE_CADENCE ? 2 + (t - 120) / 30 : 4;
            const u16 step = t * 2 / 15;
            if (t >= FINALE_CADENCE)
            {
                frequency = channel == 0 ? finale_melody[24] : channel == 1 ? harmony[4] : bass[4];
                envelope = 4 + channel + (t - FINALE_CADENCE) / 8;
            }
            else if (channel == 0)
            {
                frequency = finale_melody[step];
                envelope = frequency ? 4 + (t * 2 % 15) / 3 : PSG_ENVELOPE_MIN;
            }
            else
            {
                frequency = channel == 1 ? harmony[chord] : bass[chord];
                envelope = channel == 1 ? 9 + t % 15 / 3 : 6 + t % 30 / 4;
            }
            break;
        }
        case PSG_SFX_SCORE_TICK:
            // Short, quiet pulse: one tick per converted timer second.
            frequency = 1568;
            envelope = 7 + t * 4;
            break;
        case PSG_SFX_VICTORY:
        {
            // Original two-second C-major fanfare: lead plus chord roots.
            // Play once while the stage bonus is counted.
            static const u16 melody[] = {523, 659, 784, 1047, 988, 784,
                                         698, 880, 1047, 1175, 988, 1047};
            static const u16 bass[] = {131, 175, 196};
            if (channel == 0)
            {
                frequency = melody[t / 10];
                envelope = (t % 10 >= 8) ? PSG_ENVELOPE_MIN : 4 + (t % 10) / 2;
            }
            else
            {
                frequency = bass[t / 40];
                envelope = (t % 20 >= 16) ? PSG_ENVELOPE_MIN : 8 + (t % 20) / 4;
            }
            break;
        }
        case PSG_SFX_DEATH:
        {
            // Four descending notes, distinct from the short damage effect.
            static const u16 notes[] = {659, 523, 392, 196};
            frequency = notes[t / 12];
            envelope = 3 + (t % 12) * 10 / 12;
            break;
        }
        case PSG_SFX_PAUSE:
            frequency = t < 6 ? 988 : 659;
            envelope = 4 + (t % 6);
            break;
        case PSG_SFX_JUMP: frequency = 450 + t * 850 / 12; break;
        case PSG_SFX_COIN: frequency = t < 3 ? 988 : 1319; envelope = 3 + t * 12 / 10; break;
        case PSG_SFX_HURT: frequency = 600 - t * 25; envelope = 2 + t * 13 / 18; break;
        case PSG_SFX_LIFE:
        {
            static const u16 notes[] = {659, 831, 988, 1319, 1568};
            frequency = notes[t / 6];
            envelope = 3 + (t % 6);
            break;
        }
        case PSG_SFX_STEP:
            // Fixed noise clock leaves all three tone generators independent.
            PSG_setNoise(PSG_NOISE_TYPE_WHITE, PSG_NOISE_FREQ_CLOCK4);
            envelope = 10 + t * 2;
            break;
        case PSG_SFX_SQUISH:
            // Low buzzy impact followed by a brief noisy tail.
            PSG_setNoise(t < 4 ? PSG_NOISE_TYPE_PERIODIC : PSG_NOISE_TYPE_WHITE,
                         t < 4 ? PSG_NOISE_FREQ_CLOCK8 : PSG_NOISE_FREQ_CLOCK4);
            envelope = 3 + t * 12 / 9;
            break;
        case PSG_SFX_CHECKPOINT:
        {
            static const u16 notes[] = {784, 988, 1175};
            frequency = notes[t / 8];
            envelope = 3 + (t % 8);
            break;
        }
    }
    if (frequency) PSG_setFrequency(channel, frequency);
    PSG_setEnvelope(channel, envelope);
}

void PSGSFX_play(PSGSound sound)
{
    if (sound == PSG_SFX_VICTORY || sound == PSG_SFX_FINALE)
    {
        PSGSFX_stop_all();
        Z80_requestBus(TRUE);
        for (u16 channel = 0; channel <= 2; channel++)
        {
            if (channel == 1 && sound == PSG_SFX_VICTORY) continue;
            voices[channel].sound = sound;
            voices[channel].age = 0;
            voices[channel].active = TRUE;
            render_voice(channel);
        }
        Z80_releaseBus();
        return;
    }
    const u16 channel = (sound == PSG_SFX_CHECKPOINT || sound == PSG_SFX_PAUSE) ? 2 :
        (sound == PSG_SFX_STEP || sound == PSG_SFX_SQUISH) ? 3 :
        (sound == PSG_SFX_COIN || sound == PSG_SFX_LIFE || sound == PSG_SFX_SCORE_TICK ? 1 : 0);
    Voice *v = &voices[channel];
    if (v->active && ((v->sound == PSG_SFX_HURT && sound == PSG_SFX_JUMP) ||
                     (v->sound == PSG_SFX_LIFE && sound == PSG_SFX_COIN) ||
                     (v->sound == PSG_SFX_SQUISH && sound == PSG_SFX_STEP))) return;
    v->sound = sound;
    v->age = 0;
    v->active = TRUE;
    Z80_requestBus(TRUE);
    render_voice(channel);
    Z80_releaseBus();
}

void PSGSFX_update(void)
{
    Z80_requestBus(TRUE);
    for (u16 i = 0; i < 4; i++)
        if (voices[i].active)
        {
            voices[i].age++;
            render_voice(i);
        }
    Z80_releaseBus();
}

void PSGSFX_stop_all(void)
{
    Z80_requestBus(TRUE);
    for (u16 i = 0; i < 4; i++)
        if (voices[i].active)
        {
            PSG_setEnvelope(i, PSG_ENVELOPE_MIN);
            voices[i].active = FALSE;
        }
    Z80_releaseBus();
}
