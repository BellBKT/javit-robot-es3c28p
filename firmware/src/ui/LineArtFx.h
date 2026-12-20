/**
 * @file LineArtFx.h
 * @brief Portable pixel effects for the line-art JAVIT: one base picture (194x172, big-endian RGB565) plus three small
 *        changes drawn on top - the eyes (glow / blink), the lower face plate (moves down while speaking) and the arc
 *        reactor (pulse / spinning highlight). No allocation, no Arduino: covered by host_tests/test_lineart.cpp.
 */

#pragma once

#include <initializer_list>
#include <math.h>
#include <stdint.h>
#include <string.h>

namespace lineart {

constexpr int kW = 194, kH = 172;
constexpr size_t kFileBytes = (size_t)kW * kH * 2;

// Places in the base picture (from the artwork: crop 990x880 scaled by 0.1955)
struct Rect {
    int x0, y0, x1, y1;  // x1 / y1 exclusive
};
constexpr Rect kEyeL{75, 28, 93, 38};
constexpr Rect kEyeR{101, 28, 119, 38};
constexpr Rect kJaw{82, 57, 115, 74};
constexpr int kReactX = 98, kReactY = 137, kReactR = 24;

struct Params {
    int eyeGain = 256;     // 256 = as drawn, 0 = dark, 512 = twice as bright
    int blink = 0;         // 0 open .. 100 closed
    int jaw = 0;           // pixels the lower face plate is moved down (0..3)
    int reactGain = 0;     // -256 .. +512: added to the reactor's brightness (0 = as drawn)
    bool spin = false;     // the reactor's highlight turns (thinking)
    float spinPhase = 0;   // radians
};

namespace detail {
inline uint16_t swap(uint16_t v) { return (uint16_t)((v << 8) | (v >> 8)); }

// g: 256 = unchanged. Above 256 the pixel also gets a cyan lift, so dark parts of the artwork light up as well.
inline uint16_t gain(uint16_t be, int g) {
    const uint16_t v = swap(be);
    int r = v >> 11, gr = (v >> 5) & 63, b = v & 31;
    if (g <= 256) {
        r = r * g >> 8;
        gr = gr * g >> 8;
        b = b * g >> 8;
    } else {
        const int up = g - 256;
        r = r * g / 256 + (up * 2 >> 8);
        gr = gr * g / 256 + (up * 8 >> 8);
        b = b * g / 256 + (up * 10 >> 8);
        if (r > 31) r = 31;
        if (gr > 63) gr = 63;
        if (b > 31) b = 31;
    }
    return swap((uint16_t)((r << 11) | (gr << 5) | b));
}
}  // namespace detail

/** Draw the picture into dst (big-endian RGB565, row pitch dstPitch pixels, dst = the picture's top-left pixel). */
inline void compose(const uint16_t* base, uint16_t* dst, int dstPitch, const Params& p) {
    for (int y = 0; y < kH; y++) memcpy(dst + (size_t)y * dstPitch, base + (size_t)y * kW, kW * 2);

    // eyes
    if (p.eyeGain != 256) {
        for (const Rect& e : {kEyeL, kEyeR})
            for (int y = e.y0; y < e.y1; y++)
                for (int x = e.x0; x < e.x1; x++) {
                    uint16_t& px = dst[(size_t)y * dstPitch + x];
                    px = detail::gain(px, p.eyeGain);
                }
    }
    if (p.blink > 0) {  // the lids close from above and below
        for (const Rect& e : {kEyeL, kEyeR}) {
            const int h = e.y1 - e.y0;
            const int cover = (h * p.blink + 99) / 200;  // rows hidden at the top and at the bottom
            for (int k = 0; k < cover; k++)
                for (int x = e.x0; x < e.x1; x++) {
                    dst[(size_t)(e.y0 + k) * dstPitch + x] = 0;
                    dst[(size_t)(e.y1 - 1 - k) * dstPitch + x] = 0;
                }
        }
    }

    // lower face plate: the rows move down, the opening stays dark
    if (p.jaw > 0) {
        const int d = p.jaw;
        for (int y = kJaw.y1 - 1; y >= kJaw.y0 + d; y--)
            memcpy(dst + (size_t)y * dstPitch + kJaw.x0, base + (size_t)(y - d) * kW + kJaw.x0, (size_t)(kJaw.x1 - kJaw.x0) * 2);
        for (int y = kJaw.y0; y < kJaw.y0 + d; y++)
            memset(dst + (size_t)y * dstPitch + kJaw.x0, 0, (size_t)(kJaw.x1 - kJaw.x0) * 2);
    }

    // arc reactor: brightness from the centre out to 1.4 x radius; a turning highlight while thinking
    if (p.reactGain != 0 || p.spin) {
        const int R = kReactR, outer = R * 14 / 10;
        const float outer2 = (float)outer * outer;
        for (int dy = -outer; dy <= outer; dy++) {
            const int y = kReactY + dy;
            if (y < 0 || y >= kH) continue;
            for (int dx = -outer; dx <= outer; dx++) {
                const int x = kReactX + dx;
                if (x < 0 || x >= kW) continue;
                const float d2 = (float)(dx * dx + dy * dy);
                if (d2 > outer2) continue;
                const float d = sqrtf(d2);
                float w = d <= R ? 1.0f : 1.0f - (d - R) / (float)(outer - R);  // 1 inside, fading to 0 outside
                if (p.spin) w *= 0.5f + 0.5f * cosf(atan2f((float)dy, (float)dx) - p.spinPhase);
                const int g = 256 + (int)(p.reactGain * w);
                uint16_t& px = dst[(size_t)y * dstPitch + x];
                px = detail::gain(px, g < 0 ? 0 : g);
            }
        }
    }
}

}  // namespace lineart
