/**
 * @file test_lineart.cpp
 * @brief The line-art JAVIT effects (ui/LineArtFx.h): only the eyes, the lower face plate and the reactor change
 */

#include <vector>

#include "test_framework.h"
#include "ui/LineArtFx.h"

namespace {
using namespace lineart;

std::vector<uint16_t> makeBase() {
    std::vector<uint16_t> b((size_t)kW * kH);
    for (size_t i = 0; i < b.size(); i++) b[i] = (uint16_t)(0x1000 + (i * 37) % 0x4000);  // a busy picture
    return b;
}

// compose into a canvas wider than the picture (pitch 240), like the firmware
std::vector<uint16_t> render(const std::vector<uint16_t>& base, const Params& p, int pitch = 240) {
    std::vector<uint16_t> dst((size_t)pitch * kH, 0xFFFF);
    compose(base.data(), dst.data(), pitch, p);
    return dst;
}

bool inRect(const Rect& r, int x, int y) { return x >= r.x0 && x < r.x1 && y >= r.y0 && y < r.y1; }
bool inReactor(int x, int y) {
    const int o = kReactR * 14 / 10 + 1;
    return (x - kReactX) * (x - kReactX) + (y - kReactY) * (y - kReactY) <= o * o;
}
}  // namespace

TEST(lineart_default_is_the_picture) {
    const auto base = makeBase();
    const auto out = render(base, Params{});
    for (int y = 0; y < kH; y++)
        for (int x = 0; x < kW; x++) CHECK(out[(size_t)y * 240 + x] == base[(size_t)y * kW + x]);
    CHECK(out[kW] == 0xFFFF);  // nothing outside the picture is touched
}

TEST(lineart_eye_glow_changes_only_the_eyes) {
    const auto base = makeBase();
    Params p;
    p.eyeGain = 480;
    const auto out = render(base, p);
    bool brighter = false;
    for (int y = 0; y < kH; y++)
        for (int x = 0; x < kW; x++) {
            const uint16_t a = out[(size_t)y * 240 + x], b = base[(size_t)y * kW + x];
            if (!inRect(kEyeL, x, y) && !inRect(kEyeR, x, y)) CHECK(a == b);
            else if (a != b) brighter = true;
        }
    CHECK(brighter);
}

TEST(lineart_blink_closes_the_eyes_from_both_sides) {
    const auto base = makeBase();
    Params p;
    p.blink = 100;
    const auto out = render(base, p);
    const int mid = (kEyeL.y0 + kEyeL.y1) / 2;
    CHECK(out[(size_t)kEyeL.y0 * 240 + kEyeL.x0] == 0);
    CHECK(out[(size_t)(kEyeL.y1 - 1) * 240 + kEyeL.x0] == 0);
    CHECK(out[(size_t)mid * 240 + kEyeL.x0] == 0);  // fully closed: every row hidden
    p.blink = 40;
    const auto half = render(base, p);
    CHECK(half[(size_t)mid * 240 + kEyeL.x0] == base[(size_t)mid * kW + kEyeL.x0]);  // the middle still open
}

TEST(lineart_jaw_moves_down_and_leaves_a_dark_gap) {
    const auto base = makeBase();
    Params p;
    p.jaw = 3;
    const auto out = render(base, p);
    const int x = kJaw.x0 + 5;
    CHECK(out[(size_t)(kJaw.y0 - 1) * 240 + x] == base[(size_t)(kJaw.y0 - 1) * kW + x]);  // above: unchanged
    CHECK(out[(size_t)kJaw.y0 * 240 + x] == 0);                                           // the gap
    CHECK(out[(size_t)(kJaw.y0 + 3) * 240 + x] == base[(size_t)kJaw.y0 * kW + x]);        // the plate, 3 px lower
    CHECK(out[(size_t)kJaw.y1 * 240 + x] == base[(size_t)kJaw.y1 * kW + x]);              // below: unchanged
    CHECK(out[(size_t)kJaw.y0 * 240 + (kJaw.x0 - 1)] == base[(size_t)kJaw.y0 * kW + kJaw.x0 - 1]);  // beside: unchanged
}

TEST(lineart_reactor_effect_stays_inside_its_circle) {
    const auto base = makeBase();
    for (int spin = 0; spin < 2; spin++) {
        Params p;
        p.reactGain = 400;
        p.spin = spin;
        p.spinPhase = 1.0f;
        const auto out = render(base, p);
        bool changed = false;
        for (int y = 0; y < kH; y++)
            for (int x = 0; x < kW; x++) {
                const bool same = out[(size_t)y * 240 + x] == base[(size_t)y * kW + x];
                if (!inReactor(x, y)) CHECK(same);
                else if (!same) changed = true;
            }
        CHECK(changed);
    }
}

TEST(lineart_gain_never_overflows) {
    const auto base = makeBase();
    Params p;
    p.eyeGain = 1000;
    p.reactGain = 1000;
    const auto out = render(base, p);  // channels are clamped: no wrap-around to dark
    for (int x = kEyeL.x0; x < kEyeL.x1; x++) {
        const uint16_t v = detail::swap(out[(size_t)kEyeL.y0 * 240 + x]), b = detail::swap(base[(size_t)kEyeL.y0 * kW + x]);
        CHECK((v & 31) >= (b & 31));
        CHECK(((v >> 5) & 63) >= ((b >> 5) & 63));
        CHECK((v >> 11) >= (b >> 11));
    }
}
