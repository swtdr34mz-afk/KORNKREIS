/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (KORNKREIS) */
/* A field at night. With the first sound the visitors arrive; every grain lights its circle in the corn and travels along
 * the beam (up: as it is or an octave up; down: an octave down). ABDUCT takes the cow; let go, she is put back. */
#include "Display.h"
#include <cstdint>
using juce::Point;

namespace
{
/* light: 65025 is white, colours multiplied by their coverage */
struct Light {
    int w = 0, h = 0; bool cover = false; std::vector<uint16_t> p;         /* r g b (a) */
    int step() const { return cover ? 4 : 3; }
    static Light of(const juce::Image &im, bool cover)
    {
        Light l; l.w = im.getWidth(); l.h = im.getHeight(); l.cover = cover; l.p.resize((size_t)(l.w * l.h * l.step()));
        const auto a = im.convertedToFormat(juce::Image::ARGB); const juce::Image::BitmapData d(a, juce::Image::BitmapData::readOnly); auto *o = l.p.data();
        for (int y = 0; y < l.h; y++) for (int x = 0; x < l.w; x++) {
            auto q = *(const juce::PixelARGB *)d.getPixelPointer(x, y); const int al = q.getAlpha();
            if (cover) { const float k = al ? 255.0f / (float)al : 0; for (int c : {(int)q.getRed(), (int)q.getGreen(), (int)q.getBlue()}) *o++ = (uint16_t)juce::jmin(65025.0f, (float)(c * c) * k); *o++ = (uint16_t)(al * 257); }
            else for (int c : {(int)q.getRed(), (int)q.getGreen(), (int)q.getBlue()}) *o++ = (uint16_t)(c * c);
        }
        return l;
    }
};
using fx::fit; using fx::resource;

struct Pic : FxDisplay {
    struct Node { float x, z, r, e = 0; };                                  /* a circle of the pattern, on the ground (-1 .. 1), and how it glows */
    struct Spark { float x, y, t, life, size, swirl; int kind; };
    struct Crop { int x0 = 0, y0 = 0; Light l; };
    std::vector<Node> node; std::vector<Spark> spark; juce::Random rnd{51};
    float here = 0, lev = 0, run = 0, cow = 0, wait = 9, turn = 0; int count = -1; bool taken = false, still = false;
    static constexpr int ARMS = 6, STEPS = 4, ABDUCT = 6, COWS = 56, STAND = 7, LAMPS = 14;
    /* the camera of tools/design/scene.py */
    static constexpr float R = 5.6f, CY = 13.2f, CAMY = -1.8f, CAMZ = 5.2f, HOR = 40;

    int size = 0; Light night, beam, farm, cone, glass, ship, engine; std::vector<Crop> glow; std::vector<Light> cows; juce::Image cowSheet, shipPic; std::vector<float> sum;

    Pic()
    {
        node.push_back({0, 0, 0.17f});
        const float rad[] = {0.47f, 0.69f, 0.86f, 0.985f}, r[] = {0.125f, 0.088f, 0.060f, 0.038f};
        for (int a = 0; a < ARMS; a++) for (int s = 0; s < STEPS; s++) { const float t = 2 * fx::PI * (float)a / ARMS + 0.27f * (float)s; node.push_back({rad[s] * std::cos(t), rad[s] * std::sin(t), r[s]}); }
    }
    static Point<float> ground(float x, float z) { const float d = CY + z * R - CAMY; return {50 + 100 * x * R / d, HOR + 100 * CAMZ / d}; }
    float ease() const { return here * here * (3 - 2 * here); }
    Point<float> shipAt() const { const float h = ease(), a = 1 - h; return {50 + 70 * a * a + 1.3f * std::sin(run * 0.7f) * h, 17.5f - 26 * a + 0.8f * std::sin(run * 1.1f)}; }
    float lift() const { return cow * cow * (3 - 2 * cow); }
    Point<float> cowAt() const { const float c = lift(); const auto s = shipAt(); return {77.0f + (s.x + 0.5f - 77.0f) * c + 1.1f * std::sin(run * 0.9f) * c, 59.4f - 14.4f * c + 1.2f * std::sin(run * 1.3f) * c}; }

    float lamp(int i) const override                                        /* the lamps round the porthole, running round; all together while she holds something */
    {
        const float p = (float)i / 28 * 4 - run * 0.55f, x = p - std::floor(p), chase = x < 0.5f ? 1 - 1.5f * x : 0.04f, pulse = 0.55f + 0.45f * std::sin(run * 3.2f);
        return ease() * (0.25f + 0.75f * juce::jmax(lev, 0.8f * cow)) * (chase + (pulse - chase) * cow);
    }
    bool advance(const fx::View &v) override
    {
        const float in = juce::jmax(v.meter(1), 0.0f), out = v.meter(0);
        const float x = juce::jlimit(0.0f, 1.0f, (fx::lin2db(juce::jmax(in, out)) + 50) / 42); lev += (x - lev) * (x > lev ? 0.45f : 0.07f);
        wait = x > 0.02f ? 0 : wait + v.dt; const bool on = wait < 3.0f; taken = v.value(ABDUCT) > 0.5f;
        here = juce::jlimit(0.0f, 1.0f, here + v.dt * (on ? 1.25f : -0.9f)); const bool pull = taken && here > 0.8f; cow = juce::jlimit(0.0f, 1.0f, cow + v.dt * (pull ? 0.55f : -0.7f));
        run += v.dt * (here > 0 ? 1.0f : 0.0f);
        /* she turns slowly up there; on the way down she comes round to where she stood */
        if (pull && cow > 0.35f) turn = std::fmod(turn + v.dt * 5.5f, 49.0f); else if (turn > 0) { const float to = turn > 24.5f ? 49.0f : 0.0f; turn += juce::jlimit(-v.dt * 30, v.dt * 30, to - turn); if (turn >= 49 || turn < 0.01f) turn = 0; }
        const int c = (int)v.meter(3);
        if (count < 0) count = c;
        for (int k = juce::jmin(7, (c - count) & 65535); k > 0 && on; k--) {
            const size_t s = 8 + 4 * (size_t)((c - k + 65536) % 65536 % 24); const float pan = v.meter((int)s), back = v.meter((int)s + 2), len = v.meter((int)s + 3); const int kind = juce::roundToInt(v.meter((int)s + 1));
            /* its place in the pattern: left and right as heard, further out the older it is */
            const int step = juce::jlimit(-1, STEPS - 1, (int)(back * 6.5f + rnd.nextFloat() * 1.8f) - 1); size_t best = 0;
            if (step >= 0) { float d = 99; const float want = juce::jlimit(-1.0f, 1.0f, pan * 1.3f + 0.5f * (rnd.nextFloat() - 0.5f)), side = rnd.nextBool() ? 1.0f : -1.0f; for (int a = 0; a < ARMS; a++) { const size_t i = (size_t)(1 + a * STEPS + step); const float r = std::hypot(node[i].x, node[i].z), e = std::abs(node[i].x / r - want) + (node[i].z * side < 0 ? 0.35f : 0.0f); if (e < d) { d = e; best = i; } } }
            node[best].e = juce::jmin(1.0f, node[best].e + 0.35f + 0.5f * lev);
            if (spark.size() < 80) { const auto g = ground(node[best].x, node[best].z); spark.push_back({g.x + 2 * (rnd.nextFloat() - 0.5f), g.y, 0, juce::jlimit(0.8f, 2.1f, 0.7f + 1.6f * len), 0.5f + 0.7f * std::sqrt(len), rnd.nextFloat() * 6.28f, kind}); }
        }
        count = c;
        for (auto &n : node) n.e *= std::pow(0.16f, v.dt * (1.5f - 0.9f * cow));
        for (auto &s : spark) s.t += v.dt / s.life;
        spark.erase(std::remove_if(spark.begin(), spark.end(), [](auto &s) { return s.t >= 1; }), spark.end());
        const bool go = here > 0 || !spark.empty() || cow > 0; const bool last = !go && !still; still = !go; return go || last;
    }
    void mouse(const juce::MouseEvent &e, float x, float y, int what) override
    {
        if (what != 0 || e.mods.isPopupMenu() || !edit) return;
        if (Point<float>(x, y).getDistanceFrom(cowAt()) < 7 + 6 * lift() || (here > 0.5f && Point<float>(x, y).getDistanceFrom(shipAt()) < 18)) { edit(ABDUCT, taken ? 0.0f : 1.0f, 0); edit(ABDUCT, taken ? 0.0f : 1.0f, 1); edit(ABDUCT, 0, 2); }
    }

    /* every picture in the size it is needed in; the glow of the field cut into its circles */
    void prepare(int s)
    {
        size = s; const auto full = [s](const char *n) { return Light::of(fit(resource(n), s, s), false); };
        night = full("night_jpg"); beam = full("beam_jpg"); farm = full("farm_jpg"); cone = full("cone_jpg"); glass = full("glass_jpg");
        const auto all = full("glow_jpg"); const int y0 = s * 55 / 100, H = s - y0; std::vector<float> rest((size_t)(s * H), 1.0f), wt((size_t)(s * H)); glow.clear();
        for (size_t n = 0; n <= node.size(); n++) {
            const bool ring = n == node.size(); int ax = s, ay = H, bx = 0, by = 0;
            for (int y = 0; y < H; y++) { const float d = 100 * CAMZ / ((float)(y + y0) * 100 / (float)s - HOR), z = (d + CAMY - CY) / R;
                for (int x = 0; x < s; x++) { auto &q = wt[(size_t)(y * s + x)]; auto &r = rest[(size_t)(y * s + x)];
                    if (ring) q = r; else { const float X = ((float)x * 100 / (float)s - 50) * d / 100 / R, k = std::hypot(X - node[n].x, z - node[n].z) / node[n].r; q = k < 1.25f ? r : k < 2.2f ? r * juce::square(1 - (k - 1.25f) / 0.95f) : 0; r -= q; }
                    if (q > 0.004f) { ax = juce::jmin(ax, x); bx = juce::jmax(bx, x + 1); ay = juce::jmin(ay, y); by = juce::jmax(by, y + 1); } } }
            Crop c; c.x0 = ax; c.y0 = ay + y0; c.l.w = juce::jmax(0, bx - ax); c.l.h = juce::jmax(0, by - ay); c.l.p.resize((size_t)(c.l.w * c.l.h * 3)); auto *o = c.l.p.data();
            for (int y = ay; y < by; y++) for (int x = ax; x < bx; x++) for (int j = 0; j < 3; j++) *o++ = (uint16_t)((float)all.p[(size_t)(((y + y0) * s + x) * 3 + j)] * wt[(size_t)(y * s + x)]);
            glow.push_back(std::move(c));
        }
        if (shipPic.isNull()) { shipPic = resource("ship_png"); cowSheet = resource("cow_png"); }
        const int w = juce::jmax(8, juce::roundToInt((float)s * SHIPW)), h = w * shipPic.getHeight() / shipPic.getWidth(); ship = Light::of(fit(shipPic, w, h), true); engine = Light::of(fit(resource("shipglow_jpg"), w, h), false);
        cows.assign(COWS, {}); sum.assign((size_t)(s * s * 3), 0.0f);
    }
    static constexpr float SHIPW = 0.50f, COWH = 0.285f;                    /* how large they are at most, as parts of the glass */
    const Light &cowAtFrame(int f)
    {
        auto &c = cows[(size_t)f]; if (c.w) return c;
        const int w = cowSheet.getWidth() / 8, h = cowSheet.getHeight() / 7, H = juce::jmax(8, juce::roundToInt((float)size * COWH)); c = Light::of(fit(cowSheet.getClippedImage({f % 8 * w, f / 8 * h, w, h}).createCopy(), H * w / h, H), true); return c;
    }

    void add(const Light &l, float k) { if (k < 0.003f) return; const auto *a = l.p.data(); auto *o = sum.data(); const size_t n = sum.size(); for (size_t i = 0; i < n; i++) o[i] += k * (float)a[i]; }
    void add(const Crop &c, float k) { if (k < 0.003f) return; const auto *a = c.l.p.data(); for (int y = 0; y < c.l.h; y++) { auto *o = &sum[(size_t)(((y + c.y0) * size + c.x0) * 3)]; for (int i = 0; i < c.l.w * 3; i++) o[i] += k * (float)a[i]; a += c.l.w * 3; } }
    /* the beam follows the ship: moved sideways, a line of pixels in between */
    void addMoved(const Light &l, float k, float dx)
    {
        if (k < 0.003f) return; const float px = dx * (float)size / 100; const int d = (int)std::floor(px); const float f = px - (float)d;
        for (int y = 0; y < size; y++) { const auto *a = &l.p[(size_t)(y * size * 3)]; auto *o = &sum[(size_t)(y * size * 3)]; for (int x = juce::jmax(1, d + 1); x < juce::jmin(size, size + d); x++) for (int j = 0; j < 3; j++) o[x * 3 + j] += k * ((1 - f) * (float)a[(x - d) * 3 + j] + f * (float)a[(x - d - 1) * 3 + j]); }
    }
    /* a picture put down turned and scaled; low: how much of its lowest part stands hidden in the corn */
    void put(const Light &l, Point<float> at, float k, float angle, float gain, float g2, float low = 0)
    {
        const float S = (float)size / 100, cx = at.x * S, cy = at.y * S, c = std::cos(angle) / k, s = std::sin(angle) / k, hw = 0.5f * (float)l.w, hh = 0.5f * (float)l.h, reach = k * std::hypot(hw, hh); const int st = l.step();
        for (int y = juce::jmax(0, (int)(cy - reach)); y < juce::jmin(size, (int)(cy + reach) + 1); y++) for (int x = juce::jmax(0, (int)(cx - reach)); x < juce::jmin(size, (int)(cx + reach) + 1); x++) {
            const float dx = (float)x + 0.5f - cx, dy = (float)y + 0.5f - cy, u = c * dx + s * dy + hw - 0.5f, v = -s * dx + c * dy + hh - 0.5f; if (u < 0 || v < 0 || u >= (float)(l.w - 1) || v >= (float)(l.h - 1)) continue;
            const int iu = (int)u, iv = (int)v; const float fu = u - (float)iu, fv = v - (float)iv; const auto *a = &l.p[(size_t)((iv * l.w + iu) * st)], *b = a + l.w * st; float q[4] = {};
            for (int j = 0; j < st; j++) { const float t = (float)a[j] + fu * (float)(a[j + st] - a[j]), w = (float)b[j] + fu * (float)(b[j + st] - b[j]); q[j] = t + fv * (w - t); }
            auto *o = &sum[(size_t)((y * size + x) * 3)]; float al = q[3] / 65535.0f, m = 1;
            if (low > 0) { const float e = v / (float)l.h, edge = 0.80f + 0.022f * std::sin((float)x * 1.9f) + 0.016f * std::sin((float)x * 0.83f + 1); m = 1 - low * juce::jlimit(0.0f, 1.0f, (e - edge) * 40); al *= m; }
            o[0] = o[0] * (1 - al) + m * gain * g2 * q[0]; o[1] = o[1] * (1 - al) + m * gain * q[1]; o[2] = o[2] * (1 - al) + m * gain * g2 * q[2];
        }
    }
    /* a point of light, longer along its way */
    void spot(Point<float> at, float r, float len, float angle, float red, float green, float blue)
    {
        const float S = (float)size / 100, cx = at.x * S, cy = at.y * S, rr = juce::jmax(0.6f, r * S), ll = juce::jmax(rr, len * S), c = std::cos(angle), s = std::sin(angle), m = 2.6f * ll;
        for (int y = juce::jmax(0, (int)(cy - m)); y < juce::jmin(size, (int)(cy + m) + 1); y++) for (int x = juce::jmax(0, (int)(cx - m)); x < juce::jmin(size, (int)(cx + m) + 1); x++) {
            const float dx = (float)x + 0.5f - cx, dy = (float)y + 0.5f - cy, u = (c * dx + s * dy) / rr, v = (-s * dx + c * dy) / ll, d = u * u + v * v; if (d > 6.5f) continue; const float e = 65025 * (1.0f / (1 + 2.6f * d * d) - 0.009f); if (e <= 0) continue;
            auto *o = &sum[(size_t)((y * size + x) * 3)]; o[0] += red * e; o[1] += green * e; o[2] += blue * e;
        }
    }
    void render(juce::Image &im) override
    {
        if (im.getWidth() != size) prepare(im.getWidth());
        const float h = ease(), up = lift(), on = h * h * (0.34f + 0.66f * juce::jmax(lev, 0.85f * cow)); const auto s = shipAt(); const float sway = s.x - 50;
        std::fill(sum.begin(), sum.end(), 0.0f);
        /* the farm's light does not like visitors */
        const float lampOn = here > 0.3f && (up > 0.2f || (lev > 0.5f && std::fmod(run * 7.3f, 5.1f) < 0.4f)) ? 0.0f : 1.0f;
        add(night, 1.0f); add(farm, lampOn); add(beam, 0.68f * on);
        for (size_t i = 0; i < node.size(); i++) add(glow[i], h * juce::jmin(1.25f, 0.07f + 1.05f * node[i].e));
        add(glow.back(), h * juce::jmax(0.10f, 0.36f * lev, 0.62f * up));
        if (h > 0.35f) addMoved(cone, on * (h - 0.35f) / 0.65f, sway);
        {   /* the cow */
            const int f = cow < 0.35f && turn <= 0 ? juce::jlimit(0, STAND, juce::roundToInt(cow / 0.35f * STAND)) : juce::jmin(COWS - 1, STAND + (int)turn);
            const float small = 0.42f; if (up < 0.4f) spot({cowAt().x, 63.6f}, 0.7f * (1 - up), 3.0f * (1 - up), 1.5708f, -0.012f * (1 - up), -0.016f * (1 - up), -0.014f * (1 - up));
            put(cowAtFrame(f), cowAt(), small + (1 - small) * up, 0.10f * std::sin(run * 0.8f) * up, 0.16f + 0.10f * lev * h + 0.95f * up, 1.0f, juce::jlimit(0.0f, 1.0f, 1 - up * 12));
        }
        if (h > 0.35f && up > 0.05f) addMoved(cone, 0.35f * up * on, sway);
        for (auto &q : spark) {     /* the grains on their way */
            const float t = q.kind < 0 ? 1 - q.t : q.t, e = q.kind > 0 ? std::pow(t, 1.35f) : t * t * (3 - 2 * t), fade = h * std::sin(fx::PI * juce::jlimit(0.0f, 1.0f, q.t));
            const auto at = [&](float w) { const float reach = (1 - w) * (1 - w * 0.35f); return Point<float>(s.x + (q.x - s.x) * reach + 9 * std::sin(q.swirl + run * 2.2f + w * 5) * w * (1 - w), q.y + (s.y + 6 - q.y) * w); };
            const auto p = at(e), n = at(juce::jmin(1.0f, e + 0.03f)); const float r = q.size * (1 - 0.4f * e), k = q.kind > 0 ? 1.0f : 0.55f, way = std::atan2(n.y - p.y, n.x - p.x) + 1.5708f;
            spot(p, 0.34f * r, 0.75f * r, way, fade * (0.45f + 0.45f * k), fade * 1.25f, fade * (0.18f + 0.35f * k)); spot(p, 1.5f * r, 1.9f * r, way, 0.05f * fade, 0.24f * fade, 0.03f * fade);
        }
        if (h > 0.01f) {
            const float k = 0.10f + 0.90f * h, tilt = 0.5f * (1 - h) + 0.030f * std::sin(run * 0.8f); put(ship, s, k, tilt, 0.85f + 0.25f * on, 1.0f);
            const float unit = SHIPW * 100 / 7.2f * k, ce = std::cos(0.12217f), se = std::sin(0.12217f), c = std::cos(tilt), sn = std::sin(tilt);
            const auto place = [&](float x, float y, float z) { const float u = x * unit, v = -((-se * y + ce * z) - 0.5f * ce) * unit; return Point<float>(s.x + c * u - sn * v, s.y + sn * u + c * v); };
            put(engine, s, k, tilt, 0.9f * on, 1.0f);
            for (int i = 0; i < LAMPS; i++) { const float a = 2 * fx::PI * ((float)i + 0.5f) / LAMPS, y = 2.66f * std::sin(a); if (y > 0.9f) continue; const float b = h * (0.18f + 0.82f * std::pow(0.5f + 0.5f * std::sin(run * 5 - a * 2), 2.0f) * (0.35f + 0.65f * lev)); const auto p = place(2.70f * std::cos(a), y, -0.27f); spot(p, 0.13f * unit, 0.13f * unit, 0, 0.75f * b, 1.5f * b, 0.5f * b); spot(p, 0.42f * unit, 0.42f * unit, 0, 0.05f * b, 0.28f * b, 0.025f * b); }
            const auto m = place(0, 0, -0.66f); spot(m, 0.16f * unit, 1.0f * unit, tilt + 1.5708f, 0.9f * on, 2.0f * on, 0.6f * on); spot(m, 0.7f * unit, 2.0f * unit, tilt + 1.5708f, 0.05f * on, 0.30f * on, 0.03f * on);
        }
        add(glass, 1.0f);
        juce::Image::BitmapData d(im, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < size; y++) { const float *a = &sum[(size_t)(y * size * 3)]; auto *p = (juce::PixelARGB *)d.getLinePointer(y);
            for (int x = 0; x < size; x++, a += 3) { juce::uint8 o[3]; for (int j = 0; j < 3; j++) { float t = juce::jmax(0.0f, a[j]) * (1 / 65025.0f); if (t > 0.55f) t = 0.55f + 0.45f * (1 - 1 / (1 + (t - 0.55f) / 0.45f)); o[j] = (juce::uint8)(255 * std::sqrt(t) + 0.5f); } p[x].setARGB(255, o[0], o[1], o[2]); } }
    }
};
} // namespace
std::unique_ptr<FxDisplay> fxMakeDisplay() { return std::make_unique<Pic>(); }
