#pragma once
#include "Performance.h"
#include <algorithm>

namespace RusStreet
{
// Mono sources are mixed in listener space. All times are in seconds at 24 kHz.
class Ambience
{
    unsigned seed = 19735;
    float indoors = 0, street = .4f, pan = .5f, step = 2, bell = 3, rail = 0, unit = 0, low = 0, mid = 0, foot = 0;
    float distance = 0, phase = 0, drip = 0, dripPitch = 0;
    Point last = Cast[0].home;
    bool inside = false;
    float noise()
    {
        seed = seed * 1664525U + 1013904223U;
        return float(seed >> 12) / 524288.f - 1.f;
    }

  public:
    void update(Point p, float yaw, float time)
    {
        bool room = indoor(p);
        if (room != inside && ((p.x < 27 && p.y < -13) || (p.x < 31 && p.y > 14)))
            bell = 0;
        inside = room;
        float delta = Range(p, last);
        if (delta < 1.1f)
            distance += delta;
        if (distance > .98f)
        {
            step = 0;
            distance = 0;
        }
        last = p;
        float left = 0, right = 0;
        rail = 0;
        for (int i = 0; i < 10; ++i)
        {
            Point car = Traffic(i, time);
            float r = Range(p, car);
            float side = ((car.y - p.y) * std::cos(yaw) - (car.x - p.x) * std::sin(yaw)) / (r + .5f);
            float gain = (i ? 1.f : 1.45f) / (1 + r * r * .007f);
            if (!i)
                rail = gain;
            left += gain * (1 - side);
            right += gain * (1 + side);
        }
        street = .23f + std::min(1.3f, (left + right) * .54f);
        pan = (right + .22f) / (right + left + .44f);
    }
    void render(short *output, int frames, bool conversation)
    {
        constexpr float dt = 1.f / 24000;
        for (int i = 0; i < frames; i++)
        {
            indoors += ((inside ? 1.f : 0.f) - indoors) * .00015f;
            const float dry = 1 - .91f * indoors;
            phase += dt;
            if (phase >= 1)
                phase -= 1;
            const auto tone = [&](float hz, float t) { return std::sin(6.2831853f * hz * t); };
            const float n = noise();
            low += (n - low) * .017f;
            mid += (n - mid) * .19f;
            if (noise() > .99986f)
            {
                drip = 0;
                dripPitch = 1100 + noise() * 450;
            }
            float rain = mid * .033f + (drip < .05f ? .037f * tone(dripPitch, drip) * std::exp(-92 * drip) : 0.f);
            float lanes =
                street * (low * .49f + mid * .105f) + rail * (tone(73, phase) * .038f + tone(356, phase) * .009f);
            float room = .012f * tone(50, phase) + .006f * tone(100, phase) + mid * .012f;
            float f = 0;
            if (step < .3f)
            {
                foot += (n - foot) * .45f;
                f = (foot * .16f + .19f * tone(indoors > .4f ? 124 : 85, step)) * std::exp(-38 * step);
                f += n * .065f * std::exp(-72 * std::abs(step - .07f));
            }
            if (bell < 1.3f)
                f += .064f * (tone(1180, bell) + .63f * tone(1773, bell)) * std::exp(-4.4f * bell);
            float center = rain * dry + room * indoors + f;
            const float gain = conversation ? .5f : 1.f;
            for (int side = 0; side < 2; side++)
            {
                float v = gain * (center + lanes * dry * (side ? pan : 1 - pan));
                output[i * 2 + side] = short(32767 * std::clamp(v, -.92f, .92f));
            }
            step += dt;
            bell += dt;
            drip += dt;
        }
    }
};
} // namespace RusStreet
