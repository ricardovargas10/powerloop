#pragma once

#include "../Base.h"

// ---------- sons da bateria (sintetizados, sem arquivos) ----------
class DrumSynth
{
public:
    void prepare (double sampleRate)
    {
        fs = sampleRate; dt = (float) (1.0 / fs);
        hatHp.highPass (fs, 7000); crashHp.highPass (fs, 4500); snareHp.highPass (fs, 1200);
        for (auto* v : { &kick, &snare, &hat, &crash, &clk }) v->t = 10.0f;
    }

    void hitKick (float vel)          { kick = { 0.0f, vel }; kickPhase = 0; }
    void hitSnare (float vel)         { snare = { 0.0f, vel }; }
    void hitHat (float vel)           { hat = { 0.0f, vel }; }
    void hitCrash()                   { crash = { 0.0f, 1.0f }; }
    void click (bool accent)          { clk = { 0.0f, 1.0f }; clickFreq = accent ? 1760.0f : 1320.0f; }

    float renderDrums() noexcept
    {
        float out = 0;

        if (kick.t < 0.7f)
        {
            const float f = 48.0f + 120.0f * std::exp (-kick.t / 0.03f);
            kickPhase += f * dt;
            out += std::sin (2 * efx::pi * kickPhase) * std::exp (-kick.t / 0.25f) * 0.9f * kick.vel;
            kick.t += dt;
        }

        if (snare.t < 0.5f)
        {
            out += (snareHp.process (noise()) * std::exp (-snare.t / 0.11f) * 0.55f
                    + std::sin (2 * efx::pi * 190.0f * snare.t) * std::exp (-snare.t / 0.04f) * 0.35f) * snare.vel;
            snare.t += dt;
        }

        if (hat.t < 0.2f)
        {
            out += hatHp.process (noise()) * std::exp (-hat.t / 0.03f) * 0.32f * hat.vel;
            hat.t += dt;
        }

        if (crash.t < 2.5f)
        {
            out += crashHp.process (noise()) * std::exp (-crash.t / 0.9f) * 0.22f;
            crash.t += dt;
        }

        return out;
    }

    float renderClick() noexcept
    {
        if (clk.t >= 0.08f) return 0.0f;
        const float y = std::sin (2 * efx::pi * clickFreq * clk.t) * std::exp (-clk.t / 0.015f) * 0.5f;
        clk.t += dt;
        return y;
    }

private:
    struct Voice { float t = 10.0f, vel = 1.0f; };

    float noise() noexcept
    {
        seed = seed * 1664525u + 1013904223u;
        return (float) (int32_t) seed * (1.0f / 2147483648.0f);
    }

    double fs = 48000;
    float dt = 1.0f / 48000, kickPhase = 0, clickFreq = 1320;
    uint32_t seed = 12345;
    Voice kick, snare, hat, crash, clk;
    efx::Biquad hatHp, crashHp, snareHp;
};
