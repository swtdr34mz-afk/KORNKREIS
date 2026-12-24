/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (KORNKREIS) */
/* A field at night. With the first sound the visitors arrive; every grain flattens its circle in the corn and travels
 * along the beam (up: an octave up or as it is; down: an octave down). ABDUCT takes the cow; let go, she is put back. */
#include "FxCanvas.h"
using juce::Colour;
using juce::Point;

namespace
{
struct Pic : FxDisplay {
    struct Node { float x, z, r, e = 0; };                                  /* a circle of the pattern, on the ground (-1 .. 1), and how it glows */
    struct Spark { float x, y, t, life, size, swirl; int kind; };
    struct Straw { float x, z, h, lean, tone; };
    std::vector<Node> node; std::vector<Spark> spark; std::vector<Straw> straw; std::vector<Point<float>> star; juce::Random rnd{51};
    float here = 0, lev = 0, spin = 0, run = 0, cow = 0, shownCow = 0, wait = 9, blink = 0; int count = -1; bool taken = false, off = true; double now = 0;
    static constexpr int ARMS = 6, STEPS = 4, ABDUCT = 6;

    Pic()
    {
        node.push_back({0, 0, 0.17f});
        const float rad[] = {0.47f, 0.69f, 0.86f, 0.985f}, r[] = {0.125f, 0.088f, 0.060f, 0.038f};
        for (int a = 0; a < ARMS; a++) for (int s = 0; s < STEPS; s++) { const float t = 2 * fx::PI * (float)a / ARMS + 0.27f * (float)s; node.push_back({rad[s] * std::cos(t), rad[s] * std::sin(t), r[s]}); }
        juce::Random q(12);
        for (int i = 0; i < 90; i++) star.push_back({q.nextFloat() * 100, q.nextFloat() * 50});
        for (int i = 0; i < 620; i++) { const float d = 1 / (0.24f + 0.76f * q.nextFloat()); straw.push_back({(q.nextFloat() * 2 - 1) * 0.72f * d, d - 2.1f, 0.05f + 0.05f * q.nextFloat(), q.nextFloat() - 0.5f, q.nextFloat()}); }
        std::sort(straw.begin(), straw.end(), [](auto &a, auto &b) { return a.z > b.z; });
    }
    /* the ground from above and behind: far is up and small */
    static Point<float> ground(float x, float z) { const float d = 2.1f + z; return {50 + 75 * x / d, 50 + 49.4f / d}; }
    Point<float> turned(const Node &n) const { const float c = std::cos(spin), s = std::sin(spin); return {n.x * c - n.z * s, n.x * s + n.z * c}; }
    float ease() const { return here * here * (3 - 2 * here); }
    Point<float> ship() const { const float h = ease(), a = 1 - h; return {50 + 62 * a * a + 1.6f * std::sin(run * 0.7f) * h, 21 - 30 * a + 0.9f * std::sin(run * 1.1f)}; }
    Point<float> cowAt() const { const float c = cow * cow * (3 - 2 * cow); const auto s = ship(); return {78.5f + (s.x + 1.5f - 78.5f) * c + 1.2f * std::sin(run * 0.9f) * c, 70.5f - 20.5f * c + 1.3f * std::sin(run * 1.3f) * c}; }

    float lamp(int i) const override                                        /* the lights of the mothership, running round; all together while she holds something */
    {
        const float p = (float)i / 28 * 4 - run * 0.55f, x = p - std::floor(p), chase = x < 0.5f ? 1 - 1.4f * x : 0.06f, pulse = 0.55f + 0.45f * std::sin(run * 3.2f);
        return ease() * (0.22f + 0.78f * juce::jmax(lev, 0.7f * cow)) * (chase + (pulse - chase) * cow) + 0.05f;
    }
    bool advance(const fx::View &v) override
    {
        now = v.time; const float in = juce::jmax(v.meter(1), 0.0f), out = v.meter(0);
        const float x = juce::jlimit(0.0f, 1.0f, (fx::lin2db(juce::jmax(in, out)) + 50) / 42); lev += (x - lev) * (x > lev ? 0.45f : 0.07f);
        wait = x > 0.02f ? 0 : wait + v.dt; const bool on = wait < 3.0f; taken = v.value(ABDUCT) > 0.5f; off = !on;
        here = juce::jlimit(0.0f, 1.0f, here + v.dt * (on ? 1.25f : -0.9f)); cow = juce::jlimit(0.0f, 1.0f, cow + v.dt * (taken && here > 0.8f ? 0.62f : -0.75f));
        run += v.dt * (here > 0 ? 1.0f : 0.0f); spin += v.dt * (0.05f * lev + 0.35f * cow); blink = std::fmod(run, 4.3f) < 0.13f ? 1.0f : 0.0f;
        const int c = (int)v.meter(3);
        if (count < 0) count = c;
        for (int k = juce::jmin(7, (c - count) & 65535); k > 0 && on; k--) {
            const size_t s = 8 + 4 * (size_t)((c - k + 65536) % 65536 % 24); const float pan = v.meter((int)s), back = v.meter((int)s + 2), len = v.meter((int)s + 3); const int kind = juce::roundToInt(v.meter((int)s + 1));
            /* its place in the pattern: left and right as heard, further out the older it is */
            const int step = juce::jlimit(-1, STEPS - 1, (int)(back * 6.5f + rnd.nextFloat() * 1.8f) - 1); size_t best = 0;
            if (step >= 0) { float d = 99; const float want = juce::jlimit(-1.0f, 1.0f, pan * 1.3f + 0.5f * (rnd.nextFloat() - 0.5f)), side = rnd.nextBool() ? 1.0f : -1.0f; for (int a = 0; a < ARMS; a++) { const size_t i = (size_t)(1 + a * STEPS + step); const auto q = turned(node[i]); const float r = std::hypot(q.x, q.y), e = std::abs(q.x / r - want) + (q.y * side < 0 ? 0.35f : 0.0f); if (e < d) { d = e; best = i; } } }
            node[best].e = juce::jmin(1.0f, node[best].e + 0.35f + 0.5f * lev);
            if (spark.size() < 80) { const auto q = turned(node[best]); const auto g = ground(q.x, q.y); spark.push_back({g.x, g.y, 0, juce::jlimit(0.7f, 1.9f, 0.6f + 1.6f * len), 0.55f + 0.9f * std::sqrt(len), rnd.nextFloat() * 6.28f, kind}); }
        }
        count = c;
        for (auto &n : node) n.e *= std::pow(0.16f, v.dt * (1.5f - 0.9f * cow));
        for (auto &s : spark) s.t += v.dt / s.life;
        spark.erase(std::remove_if(spark.begin(), spark.end(), [](auto &s) { return s.t >= 1; }), spark.end());
        const bool go = here > 0 || !spark.empty() || cow > 0; const bool last = !go && !still; still = !go; return go || last;
    }
    bool still = false;
    void mouse(const juce::MouseEvent &e, float x, float y, int what) override
    {
        if (what != 0 || e.mods.isPopupMenu() || !edit) return;
        if (Point<float>(x, y).getDistanceFrom(cowAt()) < 9 || (here > 0.5f && Point<float>(x, y).getDistanceFrom(ship()) < 15)) { edit(ABDUCT, taken ? 0.0f : 1.0f, 0); edit(ABDUCT, taken ? 0.0f : 1.0f, 1); edit(ABDUCT, 0, 2); }
    }

    static void drawCow(juce::Graphics &g, Point<float> at, float k, float turn, float lit, float walk)
    {
        juce::Graphics::ScopedSaveState keep(g); g.addTransform(juce::AffineTransform::scale(k).rotated(turn).translated(at));
        const Colour hide = Colour(0xff7d8c80).interpolatedWith(Colour(0xffe9ffe0), lit), dark = Colour(0xff0b100d), pink = Colour(0xff6d5550).interpolatedWith(Colour(0xffe8b9a8), lit);
        g.setColour(hide.darker(0.35f)); for (float x : {-2.7f, 2.4f}) g.fillRoundedRectangle(x + walk, 1.2f, 0.95f, 3.5f, 0.3f);
        g.setGradientFill({hide.darker(0.15f), 0, 1.4f, hide.darker(0.8f), 0, 4.9f, false}); for (float x : {-4.2f, 4.0f}) g.fillRoundedRectangle(x - walk, 1.2f, 1.0f, 3.7f, 0.3f);
        g.setColour(pink); g.fillEllipse(1.6f, 1.5f, 2.3f, 1.6f);
        juce::Path tail; tail.startNewSubPath(5.0f, -2.0f); tail.quadraticTo(6.8f, -1.2f, 6.1f, 1.6f + walk); g.setColour(hide.darker(0.2f)); g.strokePath(tail, juce::PathStrokeType(0.4f)); g.setColour(dark); g.fillEllipse(5.7f, 1.3f + walk, 0.9f, 1.2f);
        juce::Path body; body.startNewSubPath(-4.6f, -2.3f); body.cubicTo(-2.0f, -3.0f, 3.0f, -2.7f, 5.0f, -2.4f); body.cubicTo(5.9f, -1.6f, 5.6f, 1.6f, 4.8f, 2.0f); body.cubicTo(1.5f, 2.7f, -2.5f, 2.5f, -4.4f, 1.9f); body.cubicTo(-5.5f, 1.0f, -5.6f, -1.6f, -4.6f, -2.3f); body.closeSubPath();
        g.setGradientFill({hide.brighter(0.25f), 0, -3.0f, hide.darker(0.75f), 0, 2.7f, false}); g.fillPath(body);
        { juce::Graphics::ScopedSaveState s(g); g.reduceClipRegion(body); g.setColour(dark); g.fillEllipse(-3.4f, -3.6f, 3.4f, 3.3f); g.fillEllipse(1.2f, -2.2f, 3.0f, 2.6f); g.fillEllipse(-2.2f, 1.0f, 2.2f, 2.0f); g.fillEllipse(4.0f, 0.2f, 2.4f, 2.6f); g.setGradientFill({juce::Colours::white.withAlpha(0.10f + 0.25f * lit), 0, -2.9f, juce::Colours::white.withAlpha(0.0f), 0, -1.5f, false}); g.fillRect(-6.0f, -3.2f, 12.5f, 2.0f); g.setGradientFill({Colour(0x00000000), 0, 0.2f, Colour(0x78020a05), 0, 2.6f, false}); g.fillRect(-6.0f, 0.2f, 12.5f, 2.8f); }
        g.setColour(hide); juce::Path neck; neck.startNewSubPath(-4.0f, -2.3f); neck.lineTo(-6.3f, -4.2f); neck.lineTo(-6.0f, -1.4f); neck.lineTo(-4.4f, 0.8f); neck.closeSubPath(); g.setGradientFill({hide.brighter(0.15f), -6, -4, hide.darker(0.5f), -4.6f, 0.8f, false}); g.fillPath(neck);
        g.setColour(dark); g.fillEllipse(-6.0f, -5.1f, 1.7f, 0.9f);                                                          /* ear */
        g.setColour(Colour(0xffb9b48e)); juce::Path horn; horn.startNewSubPath(-6.7f, -4.7f); horn.quadraticTo(-7.4f, -5.9f, -6.6f, -6.4f); g.strokePath(horn, juce::PathStrokeType(0.42f));
        g.setColour(hide); juce::Path head; head.startNewSubPath(-5.6f, -5.0f); head.lineTo(-7.3f, -5.0f); head.lineTo(-9.1f, -2.9f); head.quadraticTo(-9.2f, -1.7f, -7.9f, -1.8f); head.lineTo(-5.6f, -2.8f); head.closeSubPath(); g.setGradientFill({hide.brighter(0.3f), -7, -5, hide.darker(0.45f), -7.4f, -1.8f, false}); g.fillPath(head);
        g.setColour(pink); g.fillEllipse(-9.4f, -3.2f, 1.9f, 1.6f); g.setColour(dark); g.fillEllipse(-9.0f, -2.8f, 0.35f, 0.4f); g.fillEllipse(-7.4f, -4.5f, 0.62f, 0.7f); g.setColour(juce::Colours::white); g.fillEllipse(-7.3f, -4.45f, 0.24f, 0.24f);
    }
    void draw(const fx::View &, const fx::Layer &layer) override
    {
        const auto s = ship(); const float h = ease(), beam = h * h * (0.30f + 0.70f * juce::jmax(lev, 0.8f * cow));
        layer([&](fx::Canvas &c) {                                          /* the sky, the hills, a farm */
            juce::ColourGradient sky(Colour(0xff010507), 0, 0, Colour(0xff14402f), 0, 58, false); sky.addColour(0.55, Colour(0xff051a1a)); c.g.setGradientFill(sky); c.g.fillAll();
            c.g.setGradientFill({c.a.withAlpha(0.13f * h), s.x, s.y, c.a.withAlpha(0.0f), s.x + 48, s.y, true}); c.g.fillAll();
            for (size_t i = 0; i < star.size(); i++) c.dot(star[i].x, star[i].y, 0.14f + 0.20f * (float)(i % 5) / 5, juce::Colours::white.withAlpha((0.25f + 0.6f * (float)(i % 7) / 7) * (0.75f + 0.25f * std::sin(run * (1 + (float)(i % 4)) + (float)i))));
            juce::Path a, b; a.startNewSubPath(0, 70); b.startNewSubPath(0, 72);
            for (int i = 0; i <= 50; i++) { const float x = 2.0f * (float)i; a.lineTo(x, 55.5f - 3.4f * std::sin(x * 0.055f + 0.6f) - 1.1f * std::sin(x * 0.17f)); b.lineTo(x, 60.0f - 1.6f * std::sin(x * 0.06f + 3.4f) - 0.5f * std::sin(x * 0.7f) - 0.35f * std::sin(x * 1.9f)); }
            a.lineTo(100, 70); a.closeSubPath(); b.lineTo(100, 72); b.closeSubPath(); c.fill(a, Colour(0xff071a16)); c.fill(b, Colour(0xff030c0a));
            juce::Path barn; barn.startNewSubPath(17, 60.5f); barn.lineTo(17, 55.4f); barn.lineTo(18.6f, 53.0f); barn.lineTo(21.5f, 51.8f); barn.lineTo(24.4f, 53.0f); barn.lineTo(26, 55.4f); barn.lineTo(26, 60.5f); barn.closeSubPath(); c.fill(barn, Colour(0xff020706)); c.rect(27.6f, 50.2f, 2.5f, 10.4f, Colour(0xff020706)); c.dot(28.85f, 50.2f, 1.25f, Colour(0xff020706));
        }, 0);
        const bool dark = here > 0.3f && (cow > 0.25f || (lev > 0.5f && std::fmod(run * 7.3f, 5.1f) < 0.5f));      /* the farm's light does not like visitors */
        layer([&](fx::Canvas &c) { if (!dark) { c.rect(20.7f, 55.8f, 1.7f, 1.7f, Colour(0xffffc46b)); } }, 0.5f);
        layer([&](fx::Canvas &c) {                                          /* the corn */
            juce::ColourGradient f(Colour(0xff0b2a18), 0, 61, Colour(0xff06140b), 0, 100, false); c.g.setGradientFill(f); c.g.fillRect(juce::Rectangle<float>(0, 61.4f, c.A, 40));
            for (auto &q : straw) { const auto p = ground(q.x, q.z); const float d = 2.1f + q.z, k = 75 / d, near = juce::jmax(0.0f, 1 - std::hypot(q.x, q.z)) * beam, sway = 0.25f * std::sin(run * 2.0f + q.x * 5) * h; const Colour col = Colour(0xff123d22).interpolatedWith(Colour(0xff4d6b2c), q.tone).interpolatedWith(c.a, 0.45f * near).withAlpha(0.35f + 0.5f / d); c.line(p.x, p.y, p.x + (q.lean + sway) * q.h * k * 0.6f, p.y - q.h * k * 0.75f, 0.42f / d + 0.08f, col); }
        }, 0);
        const auto disc = [&](fx::Canvas &c, float x, float z, float r, bool full, float w, Colour col) {
            juce::Path p; for (int i = 0; i < 40; i++) { const float t = 2 * fx::PI * (float)i / 40; const auto q = ground(x + r * std::cos(t), z + r * std::sin(t)); i ? p.lineTo(q) : p.startNewSubPath(q); } p.closeSubPath();
            if (full) c.fill(p, col); else c.stroke(p, w, col); };
        layer([&](fx::Canvas &c) {                                          /* the pattern, as pressed into the field */
            const Colour flat = Colour(0xff2a5230).interpolatedWith(c.a, 0.22f * beam); const float w = 0.75f;
            disc(c, 0, 0, 0.29f, false, w * 1.3f, flat); disc(c, 0, 0, 1.09f, false, w, flat.withAlpha(0.8f));
            for (int a = 0; a < ARMS; a++) { juce::Path p; for (int i = 0; i <= 16; i++) { const float q = (float)i / 16, r = 0.29f + 0.72f * q, t = spin + 2 * fx::PI * (float)a / ARMS + 0.27f * juce::jmax(0.0f, (r - 0.47f) * 5.2f); const auto g = ground(r * std::cos(t), r * std::sin(t)); i ? p.lineTo(g) : p.startNewSubPath(g); } c.stroke(p, 0.55f, flat.withAlpha(0.8f)); }
            for (auto &n : node) { const auto q = turned(n); disc(c, q.x, q.y, n.r, true, 0, flat); }
        }, 0);
        layer([&](fx::Canvas &c) {                                          /* and as it glows with every grain */
            for (auto &n : node) if (n.e > 0.02f) { const auto q = turned(n); disc(c, q.x, q.y, n.r, true, 0, c.a.interpolatedWith(juce::Colours::white, 0.35f * n.e * n.e).withAlpha(0.92f * n.e)); disc(c, q.x, q.y, n.r * 1.35f, false, 0.45f, c.a.withAlpha(0.5f * n.e)); }
            const float q = juce::jmax(0.6f * lev, 0.8f * cow) * h; if (q > 0.02f) { disc(c, 0, 0, 0.29f, false, 0.6f, c.a.withAlpha(q)); disc(c, 0, 0, 1.09f, false, 0.4f, c.a.withAlpha(0.7f * q)); }
        }, 0.75f);
        if (cow < 0.02f) layer([&](fx::Canvas &c) { drawCow(c.g, cowAt(), 0.82f, 0, 0.12f + 0.35f * lev * h, 0); }, 0);
        if (beam > 0.01f) layer([&](fx::Canvas &c) {                        /* the beam: soft at its edges, brightest at the ship */
            const auto m = ground(0, 0); const float yb = m.y + 3;
            for (int i = 0; i < 22; i++) { const float k = 1.06f - (float)i * 0.041f; juce::Path p; p.startNewSubPath(s.x - 6.5f * k, s.y + 3); p.lineTo(s.x + 6.5f * k, s.y + 3); p.lineTo(m.x + 33 * k, yb); p.quadraticTo(m.x, yb + 13 * k, m.x - 33 * k, yb); p.closeSubPath(); c.g.setGradientFill({c.a.withAlpha(0.041f * beam), s.x, s.y + 3, c.a.withAlpha(0.0085f * beam), s.x, yb + 6, false}); c.g.fillPath(p); }
        }, 0);
        layer([&](fx::Canvas &c) {                                          /* the grains on their way */
            for (auto &q : spark) { const float t = q.kind < 0 ? 1 - q.t : q.t, e = q.kind > 0 ? std::pow(t, 1.3f) : t * t * (3 - 2 * t), fade = std::sin(fx::PI * juce::jlimit(0.0f, 1.0f, q.t));
                const float reach = (1 - e) * (1 - e * 0.35f), x = s.x + (q.x - s.x) * reach + 2.4f * std::sin(q.swirl + run * 3 + e * 5) * e * (1 - e) * 4, y = q.y + (s.y + 5 - q.y) * e, r = q.size * (1 - 0.45f * e);
                const Colour col = (q.kind > 0 ? c.hi : c.a).withAlpha(h * fade); juce::Path p; p.addEllipse(-0.55f * r, -1.15f * r, 1.1f * r, 2.3f * r); p.applyTransform(juce::AffineTransform::rotation(0.5f * std::sin(q.swirl + run * 2)).translated(x, y)); c.fill(p, col);
                if (q.kind != 0) c.line(x, y, x, y + (q.kind > 0 ? 3.6f : -3.6f), 0.35f, col.withMultipliedAlpha(0.45f)); }
        }, 0.7f);
        if (cow >= 0.02f) layer([&](fx::Canvas &c) { drawCow(c.g, cowAt(), 0.82f + 0.42f * cow, 0.42f * std::sin(run * 0.8f) * cow - 0.18f * cow, 0.15f + 0.85f * cow, 0.55f * std::sin(run * 7) * cow); }, 0.12f);
        if (h > 0.01f) {
            const float k = 0.25f + 0.85f * h, tilt = 0.55f * (1 - h) + 0.035f * std::sin(run * 0.8f); const auto place = juce::AffineTransform::rotation(tilt).scaled(k).translated(s);
            layer([&](fx::Canvas &c) {                                      /* the pilot, the dome, the hull */
                juce::Graphics::ScopedSaveState keep(c.g); c.g.addTransform(place);
                juce::Path dome; dome.startNewSubPath(-7.2f, -1.2f); dome.cubicTo(-7.0f, -10.6f, 7.0f, -10.6f, 7.2f, -1.2f); dome.closeSubPath();
                c.g.setGradientFill({c.a.withAlpha(0.55f), 0, -1, c.a.withAlpha(0.13f), 0, -9, false}); c.g.fillPath(dome);
                juce::Path skull; skull.startNewSubPath(0, -1.6f); skull.cubicTo(-1.1f, -1.7f, -2.7f, -4.2f, -2.5f, -5.6f); skull.cubicTo(-2.3f, -8.1f, 2.3f, -8.1f, 2.5f, -5.6f); skull.cubicTo(2.7f, -4.2f, 1.1f, -1.7f, 0, -1.6f); skull.closeSubPath();
                c.fill(skull, Colour(0xff98b89a)); c.rect(-0.45f, -1.9f, 0.9f, 1.2f, Colour(0xff7f9d82));
                for (float d : {-1.0f, 1.0f}) { juce::Path eye; const float o = blink > 0.5f ? 0.12f : 1.0f; eye.addEllipse(-0.62f, -1.12f * o, 1.24f, 2.24f * o); eye.applyTransform(juce::AffineTransform::rotation(d * 0.55f).translated(d * 1.18f, -4.7f)); c.fill(eye, Colour(0xff050807)); if (blink < 0.5f) c.dot(d * 1.18f + 0.2f, -5.35f, 0.17f, juce::Colours::white.withAlpha(0.9f)); }
                c.g.setGradientFill({juce::Colours::white.withAlpha(0.35f), -4.5f, -7, juce::Colours::white.withAlpha(0.0f), -1.5f, -3, false}); juce::Path shine; shine.startNewSubPath(-6.2f, -2.4f); shine.cubicTo(-5.8f, -6.8f, -3.4f, -8.2f, -1.0f, -8.2f); shine.cubicTo(-3.2f, -7.4f, -4.6f, -5.6f, -5.0f, -2.4f); shine.closeSubPath(); c.g.fillPath(shine);
                c.stroke(dome, 0.28f, c.a.interpolatedWith(juce::Colours::white, 0.4f).withAlpha(0.6f));
                juce::Path hull; hull.startNewSubPath(-18.5f, 1.4f); hull.cubicTo(-12, -2.4f, -8, -2.9f, 0, -2.9f); hull.cubicTo(8, -2.9f, 12, -2.4f, 18.5f, 1.4f); hull.cubicTo(12, 4.6f, 7, 5.4f, 0, 5.4f); hull.cubicTo(-7, 5.4f, -12, 4.6f, -18.5f, 1.4f); hull.closeSubPath();
                juce::ColourGradient metal(Colour(0xffa9b8b4), -6, -3, Colour(0xff0d1513), 3, 5.6f, false); metal.addColour(0.34, Colour(0xff55645f)); metal.addColour(0.60, Colour(0xff222d2a)); c.g.setGradientFill(metal); c.g.fillPath(hull);
                { juce::Graphics::ScopedSaveState clip(c.g); c.g.reduceClipRegion(hull); { juce::Graphics::ScopedSaveState wide(c.g); c.g.addTransform(juce::AffineTransform::scale(3.4f, 1).translated(0, 0)); c.g.setGradientFill({c.a.withAlpha(0.75f * beam), 0, 6, c.a.withAlpha(0.0f), 0, 1.4f, true}); c.g.fillRect(juce::Rectangle<float>(-6, 0, 12, 7)); } c.g.setGradientFill({juce::Colours::white.withAlpha(0.30f), -9, -1.6f, juce::Colours::white.withAlpha(0.0f), -1, -0.6f, true}); c.g.fillEllipse(-16, -2.6f, 14, 2.4f); }
                juce::Path edge; edge.startNewSubPath(-18.5f, 1.4f); edge.cubicTo(-12, 3.0f, -7, 3.4f, 0, 3.4f); edge.cubicTo(7, 3.4f, 12, 3.0f, 18.5f, 1.4f); c.stroke(edge, 0.22f, Colour(0xff050908)); juce::Path rim; rim.startNewSubPath(-18.5f, 1.4f); rim.cubicTo(-12, -2.4f, -8, -2.9f, 0, -2.9f); c.stroke(rim, 0.22f, juce::Colours::white.withAlpha(0.45f));
            }, 0.10f);
            layer([&](fx::Canvas &c) {                                      /* its lights */
                juce::Graphics::ScopedSaveState keep(c.g); c.g.addTransform(place);
                for (int i = 0; i < 9; i++) { const float q = -1 + (float)i / 4, x = 15.2f * q, y = 0.55f + 1.35f * (1 - q * q) * 0.9f, on = 0.30f + 0.70f * std::pow(0.5f + 0.5f * std::sin(run * 5 - (float)i * 0.9f), 2.0f) * (0.4f + 0.6f * lev); c.dot(x, y, 0.82f, c.a.interpolatedWith(juce::Colours::white, 0.55f * on).withAlpha(on)); }
                c.g.setColour(c.hi.withAlpha(0.35f + 0.65f * beam)); c.g.fillEllipse(-5.2f, 4.2f, 10.4f, 1.5f);
            }, 0.85f);
        }
    }
};
} // namespace
std::unique_ptr<FxDisplay> fxMakeDisplay() { return std::make_unique<Pic>(); }
