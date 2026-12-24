/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (KORNKREIS) */
/* KORNKREIS: a granular cloud. What comes in is written into a few seconds of memory; up to 64 soft grains read it back
 * from where TIME and SCATTER say, some of them an octave up or down (BEAM: octaves only, so it always fits the chord).
 * BLOOM feeds the cloud back into the memory and into a soft room; ABDUCT holds the memory while the input plays on. */
#include <cstdint>
#include <limits>
#include "FxCore.h"
using namespace fx;

enum { SIZE, DENSITY, TIME, SCATTER, BEAM, BLOOM, ABDUCT, MIX };
static const char *const kAbduct[] = {"OFF", "ON"};
const Spec &fxSpec()
{
    static const Spec s{
        "KORNKREIS", "KORNKREIS", "kornkreis", "GRANULAR CLOUD", 0xff86ff4fu, 1, Lay::L3,
        {{"size", "Size", 20, 1000, 220, Unit::Ms, 200},
         {"density", "Density", 0, 1, 0.5f},
         {"time", "Time", 0, 2000, 120, Unit::Ms, 350, nullptr, "NOW"},
         {"scatter", "Scatter", 0, 1, 0.35f},
         {"beam", "Beam", -1, 1, 0},
         {"bloom", "Bloom", 0, 1, 0.25f},
         {"abduct", "Abduct", 0, 1, 0, Unit::Choice, 0, kAbduct},
         {"mix", "Mix", 0, 1, 0.5f}},
        -1, "", {SIZE, BEAM, ABDUCT, MIX}, {SIZE, DENSITY, TIME, SCATTER, BEAM, BLOOM, ABDUCT, MIX},
        {{"INIT", {}},
         {"FIRST CONTACT", {{SIZE, 340}, {DENSITY, 0.65f}, {TIME, 260}, {SCATTER, 0.55f}, {BEAM, 0.35f}, {BLOOM, 0.6f}, {MIX, 0.5f}}},
         {"MOTHERSHIP", {{SIZE, 620}, {DENSITY, 0.6f}, {TIME, 90}, {SCATTER, 0.5f}, {BEAM, -0.5f}, {BLOOM, 0.5f}, {MIX, 0.45f}}},
         {"MISSING TIME", {{SIZE, 150}, {DENSITY, 0.3f}, {TIME, 620}, {SCATTER, 0.75f}, {BEAM, 0.12f}, {BLOOM, 0.45f}, {MIX, 0.42f}}}},
        -1, true};
    return s;
}

namespace
{
/* reading between the samples: eight taps, 512 places, a line in between */
struct Sinc {
    static constexpr int P = 512;
    float t[(P + 1) * 8];
    Sinc()
    {
        for (int p = 0; p <= P; p++) {
            const double f = (double)p / P; double sum = 0, v[8];
            for (int k = 0; k < 8; k++) { const double x = k - 3 - f, w = 0.5 + 0.5 * std::cos(3.141592653589793 * x / 4.0001); v[k] = (std::fabs(x) < 1e-9 ? 1 : std::sin(3.141592653589793 * x) / (3.141592653589793 * x)) * (std::fabs(x) < 4 ? w : 0); sum += v[k]; }
            for (int k = 0; k < 8; k++) t[p * 8 + k] = (float)(v[k] / sum);
        }
    }
};
const Sinc kSinc;

/* the room behind BLOOM: three diffusers a side, eight lines that slowly breathe */
struct Room {
    struct Line { std::vector<float> b; size_t at = 0; float lp = 0; };
    Line d[8], a[6];
    float len[8] = {}, turn = 0, dTurn = 0, kLp = 0; double sr = 48000;
    void prepare(double r)
    {
        sr = r; const float ms[] = {31.3f, 37.9f, 41.7f, 47.1f, 53.9f, 59.3f, 67.1f, 73.7f}, am[] = {5.3f, 9.1f, 14.7f, 6.1f, 8.3f, 15.9f};
        for (int i = 0; i < 8; i++) { len[i] = ms[i] * 0.001f * (float)sr; d[i].b.assign((size_t)(len[i] + 0.002 * sr) + 8, 0.0f); }
        for (int i = 0; i < 6; i++) a[i].b.assign((size_t)(am[i] * 0.001 * sr) + 1, 0.0f);
        dTurn = (float)(6.2831853 * 0.23 / sr); kLp = 1 - (float)std::exp(-6.2831853 * 4200 / sr); kG = 1 - (float)std::exp(-1 / (0.05 * sr)); reset();
    }
    void reset() { fresh = true; for (auto &l : d) { std::fill(l.b.begin(), l.b.end(), 0.0f); l.at = 0; l.lp = 0; } for (auto &l : a) { std::fill(l.b.begin(), l.b.end(), 0.0f); l.at = 0; } }
    float ap(Line &l, float x) { const float z = l.b[l.at], y = z - 0.62f * x; l.b[l.at] = x + 0.62f * y; if (++l.at >= l.b.size()) l.at = 0; return y; }
    void set(float t60) { for (int i = 0; i < 8; i++) to[i] = std::pow(10.0f, -3 * len[i] / ((float)sr * t60)); if (fresh) std::copy(to, to + 8, g); fresh = false; }
    void operator()(float &L, float &R)
    {
        float l = L, r = R; for (int i = 0; i < 3; i++) { l = ap(a[i], l); r = ap(a[i + 3], r); }
        turn += dTurn; if (turn > 6.2831853f) turn -= 6.2831853f;
        const float sn = std::sin(turn), cs = std::cos(turn), wob = 0.0007f * (float)sr;
        float y[8], sum = 0;
        for (int i = 0; i < 8; i++) {
            auto &q = d[i]; const float m = (i & 1 ? sn : cs) * (i & 2 ? 1.0f : -1.0f) * (i & 4 ? 0.7f : 1.0f);
            float p = (float)q.at - len[i] - wob * m; const float n = (float)q.b.size(); if (p < 0) p += n;
            size_t k = (size_t)p; const float f = p - (float)k; if (k >= q.b.size()) k = 0; const size_t k1 = k + 1 >= q.b.size() ? 0 : k + 1;
            const float v = q.b[k] + f * (q.b[k1] - q.b[k]); q.lp += kLp * (v - q.lp); g[i] += kG * (to[i] - g[i]); y[i] = q.lp * g[i]; sum += y[i];
        }
        for (int i = 0; i < 8; i++) { auto &q = d[i]; q.b[q.at] = y[i] - 0.25f * sum + (i & 1 ? r : l) * 0.35f; if (++q.at >= q.b.size()) q.at = 0; }
        L = y[0] - y[2] + y[4] - y[6]; R = y[1] - y[3] + y[5] - y[7];
    }
    float g[8] = {}, to[8] = {}, kG = 0.001f; bool fresh = true;        /* (the length of the tail glides: a thrown BLOOM must not click) */
};

struct Cloud : Engine {
    struct Grain { bool on = false, up = false; double pos = 0, inc = 1; float ph = 0, dph = 0, gl = 0, gr = 0; };
    static constexpr int MAXG = 64;
    Grain g[MAXG];
    std::vector<float> b[4];                                    /* left, right; the same without what an octave up would fold back */
    int64_t w = 0, born = 0, held = 0, mask = 0; int run = 0;  /* the write head; the first sample there is; where ABDUCT caught it */
    std::vector<float> env; float envNow = 0; int hop = 1024;  /* how loud the memory is, every hop samples */
    double sr = 48000, next = 0; float fbL = 0, fbR = 0, lim = 1, kDown = 0, kUp = 0; bool caught = false;
    Biquad half[2][3], hpF[2], lpF[2], hpW[2]; Room room; Turn frz; Smooth sBloom, sMix;
    int64_t quiet = 0; bool resting = true;                    /* nothing has come in and nothing is left: no work until the next sound */
    uint32_t seed = 1, count = 0; double drift = 0;
    float rnd() { seed = seed * 1664525u + 1013904223u; return (float)(seed >> 8) * (1.0f / 16777216.0f); }
    float bi() { return 2 * rnd() - 1; }

    double tail() const override { return m[2].load() > 0.5f ? std::numeric_limits<double>::infinity() : 30.0; }      /* (measured: 27 s with BLOOM and TIME all the way up) */
    void prepare(double r, int) override
    {
        sr = r; size_t n = 1; while ((double)n < 7.5 * sr) n <<= 1;
        for (auto &v : b) v.assign(n, 0.0f);
        mask = (int64_t)n - 1; hop = std::max(64, (int)(0.02 * sr)); env.assign(n / (size_t)hop + 2, 0.0f);
        const double fc = std::min(7000.0, 0.2 * sr), q[] = {0.5176, 0.7071, 1.9319};
        for (auto &h : half) for (int i = 0; i < 3; i++) h[i].lp(fc, q[i], sr);
        for (auto &h : hpF) h.hp(130, 0.7071, sr);
        for (auto &h : lpF) h.lp(4200, 0.6, sr);
        for (auto &h : hpW) h.hp(38, 0.7071, sr);
        room.prepare(sr); frz.prepare(sr, 14); sBloom.prepare(sr, 60); sMix.prepare(sr); w = (int64_t)n;
        kDown = 1 - coef(1.5f, sr); kUp = 1 - coef(350, sr); reset();
    }
    void reset() override
    {
        for (auto &q : g) q.on = false;
        born = w; held = w; run = 0; caught = false; frz.t = 0; envNow = 0;     /* (the old memory is not read any more: nothing to wipe) */
        for (auto &h : half) for (auto &f : h) f.reset();
        for (int c = 0; c < 2; c++) { hpF[c].reset(); lpF[c].reset(); hpW[c].reset(); }
        room.reset(); quiet = 0; resting = true; fbL = fbR = 0; lim = 1; next = 0; seed = 7; drift = 0; sBloom.first = sMix.first = true;
    }
    static float soft(float x) { const float a = std::fabs(x); return a <= 0.8f ? x : std::copysign(0.8f + 0.15f * std::tanh((a - 0.8f) / 0.15f), x); }
    float loud(int64_t at) const { return env[(size_t)((at & mask) / hop)]; }

    void spawn(const float *p)
    {
        const float sc = p[SCATTER], over = 2 * std::exp2(4 * p[DENSITY]);
        const double len = std::max(16.0, 0.001 * p[SIZE] * sr * (1 + 0.35 * sc * bi()));
        next += std::max(8.0, 0.001 * p[SIZE] * sr / over * (1 + 0.7 * std::min(1.0f, 2 * std::max(sc, std::fabs(p[BEAM]))) * bi()));
        /* octaves only: they are in every chord and every scale */
        const float pick = rnd(); const bool other = pick < std::fabs(p[BEAM]), up = other && p[BEAM] > 0;
        const double inc = (up ? 2.0 : other ? 0.5 : 1.0) * std::exp2(sc * 7.0 / 1200 * bi());
        const float place = bi(), far = rnd() * rnd();
        double at; float lift = 1;
        if (caught) {
            /* the caught moment: wander through it, and stay where something sounds */
            const double room0 = std::min((0.30 + 1.6 * sc) * sr, (double)(held - born) - len * inc - 16);
            if (room0 < 0) return;
            drift += 0.31 * (0.4 + rnd()); double best = 0; float top = 0;
            for (int k = 0; k < 4; k++) {
                const double s = 0.5 + 0.5 * std::sin(drift + k * 1.9), a = (double)held - len * inc - 8 - room0 * clamp((float)s + 0.12f * bi(), 0, 1);
                const float l = loud((int64_t)(a + 0.5 * len * inc)); if (l > top * 1.6f || k == 0) { best = a; top = std::max(top, l); }
            }
            at = best; float most = 1e-6f; for (double a = (double)held - room0 - len; a < (double)held; a += hop) if (a > (double)born) most = std::max(most, loud((int64_t)a));
            lift = clamp(0.8f * most / std::max(1e-6f, top), 0.7f, 2.2f);
        } else {
            const double back = 0.001 * p[TIME] * sr + (0.040 * (other ? 1.0f : std::min(1.0f, sc * 4)) * rnd() + 1.1 * sc * sc * far) * sr;
            at = (double)w - std::max(back, len * std::max(0.0, inc - 1) + 0.0) - 6;
        }
        if (at < (double)born + 8) return;
        Grain *q = nullptr; for (auto &c : g) if (!c.on) { q = &c; break; }
        if (!q) return;
        /* grains at the same place add up as one wave, scattered ones as noise does */
        const float t0 = clamp(sc / 0.10f, 0, 1), t = caught || other ? 1 : t0 * t0 * (3 - 2 * t0);
        const float amp = std::exp((1 - t) * std::log(2 / over) + t * -0.5f * std::log(0.375f * over)) * (up ? 0.8f : 1.0f) * lift;
        const float pan = place * 0.92f * std::sqrt(sc), an = (pan + 1) * PI / 4;
        q->on = true; q->up = up; q->pos = at; q->inc = inc; q->ph = 0; q->dph = (float)(1.0 / len);
        q->gl = amp * std::cos(an) * 1.41421356f; q->gr = amp * std::sin(an) * 1.41421356f;
        const size_t s = 8 + 4 * (size_t)(count % 24);
        m[s] = pan; m[s + 1] = up ? 1.0f : other ? -1.0f : 0.0f; m[s + 2] = caught ? rnd() : clamp((float)(((double)w - at) / (2.2 * sr)), 0, 1); m[s + 3] = (float)(len / sr);
        count = (count + 1) % 65536; m[3] = (float)count;
    }
    void process(float *L, float *R, int n, const float *p, const Host &) override
    {
        const bool want = p[ABDUCT] > 0.5f; float pkIn = 0, pkWet = 0;
        if (resting) {
            bool still = true; for (int i = 0; i < n && still; i++) still = std::fabs(L[i]) < 1e-7f && std::fabs(R[i]) < 1e-7f;
            if (still) { m[0] = 0; m[1] = 0; m[2] = want ? 1.0f : 0.0f; return; }
            const uint32_t c = count; reset(); count = c; resting = false;
        }
        room.set(1.0f + 5.5f * p[BLOOM]);
        for (int i = 0; i < n; i++) {
            const float x0 = L[i], x1 = R[i], bl = sBloom(p[BLOOM]), mx = sMix(p[MIX]);
            pkIn = std::max(pkIn, std::max(std::fabs(x0), std::fabs(x1)));
            /* the memory: ABDUCT fades the writing out, lets it run on silent for longer than any grain, then stands still */
            const float f = frz(want);
            if (want && !caught && frz.t >= 1) { caught = true; held = w; run = (int)(1.5 * sr); }
            if (!want && caught) { caught = false; if (w == held) held = w; }
            if (!caught || run > 0) {
                const float a = 1 - f, v[2] = {(x0 + fbL) * a, (x1 + fbR) * a};
                for (int c = 0; c < 2; c++) { b[c][(size_t)(w & mask)] = v[c]; b[c + 2][(size_t)(w & mask)] = half[c][2](half[c][1](half[c][0](v[c]))); }
                envNow = std::max(envNow, std::fabs(v[0]) + std::fabs(v[1]));
                if ((w & mask) % hop == hop - 1) { env[(size_t)((w & mask) / hop)] = envNow; envNow = 0; }
                w++; if (run > 0 && caught) run--;
            }
            next -= 1; int guard = 0; while (next <= 0 && guard++ < 4) spawn(p);
            float l = 0, r = 0;
            for (auto &q : g) {
                if (!q.on) continue;
                const int64_t k = (int64_t)q.pos; const float fr = (float)(q.pos - (double)k) * Sinc::P; const int ip = std::min((int)fr, Sinc::P - 1); const float ft = fr - (float)ip;
                const float *c0 = kSinc.t + ip * 8, *c1 = c0 + 8, *B0 = b[q.up ? 2 : 0].data(), *B1 = b[q.up ? 3 : 1].data();
                float s0 = 0, s1 = 0; const int64_t o = (k - 3) & mask;
                if (o + 8 <= mask) for (int j = 0; j < 8; j++) { const float c = c0[j] + ft * (c1[j] - c0[j]); s0 += c * B0[o + j]; s1 += c * B1[o + j]; }
                else for (int j = 0; j < 8; j++) { const float c = c0[j] + ft * (c1[j] - c0[j]); const size_t z = (size_t)((o + j) & mask); s0 += c * B0[z]; s1 += c * B1[z]; }
                /* a round window (sin squared) from a parabola: no clicks, no cosine per sample */
                const float u = 4 * q.ph * (1 - q.ph), win = u * u * (0.7756f + 0.2244f * u);
                l += win * q.gl * s0; r += win * q.gr * s1;
                q.pos += q.inc; q.ph += q.dph; if (q.ph >= 1) q.on = false;
            }
            l = hpW[0](l); r = hpW[1](r);
            /* BLOOM: back into the memory, darker each time round and never louder than it was; and into the room */
            const float back = 0.68f * bl;
            fbL = back * std::tanh(lpF[0](hpF[0](l))); fbR = back * std::tanh(lpF[1](hpF[1](r)));
            float a = l * bl, c = r * bl; room(a, c); l = l * (1 - 0.25f * bl) + a; r = r * (1 - 0.25f * bl) + c;
            const float pk = std::max(std::fabs(l), std::fabs(r)), to = pk > 0.8f ? 0.8f / pk : 1.0f; lim += (to < lim ? kDown : kUp) * (to - lim);
            l = soft(l * lim); r = soft(r * lim); pkWet = std::max(pkWet, std::max(std::fabs(l), std::fabs(r)));
            const float dr = std::cos(mx * PI / 2), we = mx <= 0.0001f ? 0 : std::sin(mx * PI / 2);
            L[i] = (mx <= 0.0001f ? 1 : dr) * x0 + we * l; R[i] = (mx <= 0.0001f ? 1 : dr) * x1 + we * r;
        }
        quiet = pkIn < 1e-6f && pkWet < 1e-6f ? quiet + n : 0; if ((double)quiet > 6 * sr) resting = true;      /* (longer than TIME, SCATTER and a grain together) */
        m[0] = pkWet; m[1] = pkIn; m[2] = want ? 1.0f : 0.0f;
    }
};
} // namespace
std::unique_ptr<Engine> fxMakeEngine() { return std::make_unique<Cloud>(); }
