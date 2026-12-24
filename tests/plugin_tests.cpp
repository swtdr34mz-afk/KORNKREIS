/* KORNKREIS's own checks: the cloud keeps the level, scatters, goes up and down by octaves, never runs away; ABDUCT holds */
#include "fxtest.h"
#include <chrono>
enum { SIZE, DENSITY, TIME, SCATTER, BEAM, BLOOM, ABDUCT, MIX };
static Take cut(Take t, double sec) { const size_t n = (size_t)(sec * 48000); for (size_t i = n; i < t.L.size(); i++) t.L[i] = t.R[i] = 0; return t; }
/* the loudest thing above 8 kHz, against the level: clicks */
static double edge(const Buf &b, size_t from, size_t to) { fx::Biquad h[4]; for (int k = 0; k < 4; k++) h[k].hp(8000, k & 1 ? 1.31 : 0.54, 48000); double top = 0; for (size_t i = 0; i < to; i++) { float x = b[i]; for (auto &f : h) x = f(x); if (i > from) top = std::max(top, (double)std::fabs(x)); } return 20 * std::log10(top + 1e-9) - rms(b, from, to); }
void pluginTests()
{
    auto wet = [] { auto v = values(); v[MIX] = 1; v[BLOOM] = 0; return v; };
    /* nothing scattered, nothing late: the grains put the input together again */
    { auto v = wet(); v[SCATTER] = 0; v[TIME] = 0; auto in = pad(48000, 4), o = run(v, in, 48000); const double d = rms(o.L, 96000) - rms(in.L, 96000); std::printf("  put together again: %+.2f dB\n", d); CHECK(std::fabs(d) < 1, "SCATTER 0: %.1f dB", d); }
    /* the level stays with every density, size and scatter */
    { double lo = 99, hi = -99; for (float d : {0.0f, 0.5f, 1.0f}) for (float s : {40.0f, 220.0f, 900.0f}) for (float c : {0.0f, 0.1f, 0.35f, 1.0f}) for (float b : {-1.0f, 0.0f, 1.0f}) { auto v = wet(); v[DENSITY] = d; v[SIZE] = s; v[SCATTER] = c; v[BEAM] = b; auto in = pad(48000, 8), o = run(v, in, 48000); const double q = 0.5 * (rms(o.L, 4 * 48000) + rms(o.R, 4 * 48000)) - rms(in.L, 4 * 48000); if (q < -6 || q > 5) std::printf("    density %.1f size %.0f scatter %.2f beam %.0f: %+.1f dB\n", (double)d, (double)s, (double)c, (double)b, q); lo = std::min(lo, q); hi = std::max(hi, q); }
      std::printf("  level over every density, size, scatter and beam: %+.1f .. %+.1f dB\n", lo, hi); CHECK(lo > -8 && hi < 6, "the level runs away with the knobs"); }
    /* the bass does not pile up when many grains overlap */
    for (float c : {0.05f, 0.1f, 0.35f, 1.0f}) { auto v = wet(); v[DENSITY] = 1; v[SCATTER] = c; auto o = run(v, sine(48000, 8, 55, -12), 48000); const double d = rms(o.L, 96000) + 15; std::printf("  55 Hz, SCATTER %.2f: %+.1f dB\n", (double)c, d); CHECK(d < 6.5 && d > -8, "the bass piles up"); }
    /* BEAM: only octaves, never a tone that is not in the chord */
for (float b : {-1.0f, 1.0f}) { auto v = wet(); v[BEAM] = b; auto o = run(v, sine(48000, 8, 440, -12), 48000);
        const auto near = [&](double hz) { fx::Biquad f[3]; for (auto &q : f) q.bp(hz, 9, 48000); Buf x = o.L; for (auto &y : x) for (auto &q : f) y = q(y); return rms(x, 96000) - rms(o.L, 96000); };
        const double oc = near(b > 0 ? 880 : 220), fi = near(b > 0 ? 1320 : 330); std::printf("  BEAM %+.0f: the octave %.1f dB of the whole, the fifth %.0f dB\n", (double)b, oc, fi); CHECK(oc > -2 && fi < -25, "BEAM is not an octave"); }
    /* an octave up folds nothing back: 15 kHz would land at 18 kHz */
    { auto v = wet(); v[BEAM] = 1; v[SCATTER] = 0.02f; auto o = run(v, sine(48000, 4, 15000, -12), 48000); std::printf("  15 kHz an octave up: %.0f dB\n", rms(o.L, 96000)); CHECK(rms(o.L, 96000) < -50, "it folds back"); }
    /* everything up, for a minute: it must not grow */
    { auto v = wet(); v[BLOOM] = 1; v[DENSITY] = 1; for (float b : {-1.0f, 0.0f, 1.0f}) { v[BEAM] = b; auto in = drums(48000, 60); for (auto &x : in.L) x *= 1.9f; in.R = in.L; auto o = run(v, in, 48000); float pk = 0; for (float x : o.L) pk = std::max(pk, std::fabs(x)); const double a = rms(o.L, 48000 * 10, 48000 * 15), z = rms(o.L, 48000 * 55); std::printf("  BLOOM full, BEAM %+.0f: %.1f dB, a minute later %.1f dB, peak %.2f\n", (double)b, a, z, (double)pk); CHECK(z < a + 2 && pk < 1.1f, "it grows"); } }
    /* ABDUCT: the chord hangs there long after the input ended, just as loud, without holes; let go, it dies away */
    for (float sc : {0.1f, 0.35f, 1.0f}) { auto v = values(); v[MIX] = 1; v[SCATTER] = sc; auto e = fxMakeEngine(); e->prepare(48000, 256);
      auto a = run(v, pad(48000, 4), 48000, 256, e.get()); v[ABDUCT] = 1; auto b1 = run(v, pad(48000, 0.5), 48000, 256, e.get()); Take z; z.L.assign(48000 * 30, 0); z.R = z.L; auto o = run(v, z, 48000, 256, e.get());
      double lo = 0; const double lv = rms(o.L, 48000 * 2); for (size_t k = 48000; k + 12000 < o.L.size(); k += 12000) lo = std::min(lo, rms(o.L, k, k + 12000) - lv);
      const double d = lv - rms(a.L, 48000 * 2), ck = edge(o.L, 48000, o.L.size()); std::printf("  ABDUCT, SCATTER %.2f: %+.1f dB against before, quietest quarter second %.1f dB, edges %.0f dB\n", (double)sc, d, lo, ck); CHECK(std::fabs(d) < 5 && lo > -14, "ABDUCT does not hold"); CHECK(ck < -18, "ABDUCT clicks (%.0f dB)", ck);
      v[ABDUCT] = 0; Take y; y.L.assign(48000 * 9, 0); y.R = y.L; y = run(v, y, 48000, 256, e.get()); CHECK(rms(y.L, 48000 * 8) < -70, "let go, it goes on (%.0f dB)", rms(y.L, 48000 * 8)); }
    /* a struck note caught while it dies away: it is the note that hangs there, not the silence after it */
    { auto in = pad(48000, 3); for (size_t i = 0; i < in.L.size(); i++) { const float q = (float)std::exp(-(double)i / 48000 * 2.2); in.L[i] *= q; in.R[i] *= q; } auto v = wet(); auto e = fxMakeEngine(); e->prepare(48000, 256); run(v, in, 48000, 256, e.get()); v[ABDUCT] = 1; Take z; z.L.assign(48000 * 6, 0); z.R = z.L; z = run(v, z, 48000, 256, e.get()); const double q = rms(z.L, 96000) - rms(in.L, 48000, 96000); std::printf("  a dying note caught: %+.1f dB against its second second\n", q); CHECK(q > -16, "caught only the silence"); }
    /* ABDUCT on and off in the middle of a held chord: no edge */
    { auto v = values(); v[MIX] = 1; v[SCATTER] = 0.1f; auto e = fxMakeEngine(); e->prepare(48000, 256); Take all; auto in = pad(48000, 16); for (int k = 0; k < 16; k++) { Take t; t.L.assign(in.L.begin() + k * 48000, in.L.begin() + (k + 1) * 48000); t.R.assign(in.R.begin() + k * 48000, in.R.begin() + (k + 1) * 48000); v[ABDUCT] = (float)(k / 2 % 2); t = run(v, t, 48000, 256, e.get()); all.L.insert(all.L.end(), t.L.begin(), t.L.end()); }
      const double c = edge(all.L, 48000, all.L.size()), i0 = edge(in.L, 48000, in.L.size()); std::printf("  ABDUCT switched: edges %.0f dB (the input %.0f)\n", c, i0); CHECK(c < -20, "ABDUCT clicks when switched"); }
    /* every knob turned and thrown while a chord is held, in every program: no click (as GRAIN PIANO's) */
    { double worst = -200; std::string who; const auto &sp = fxSpec(); std::mt19937 g(5); std::uniform_real_distribution<float> u(0, 1);
      for (int pr = 0; pr < 4; pr++) for (int k = 0; k <= 8; k++) for (int way = 0; way < 2; way++) {       /* k 8: all of them at once */
          auto v = values(pr), from = v, to = v; auto e = fxMakeEngine(); e->prepare(48000, 128); auto t = pad(48000, 9); fx::Host h; const size_t step = 128;
          for (size_t at = 0, b = 0; at + step <= t.L.size(); at += step, b++) {
              if (at > 96000) { const size_t q = b % 75; if (q == 0) for (size_t i = 0; i < 8; i++) if (k == 8 || (int)i == k) { from[i] = v[i]; to[i] = sp.params[i].min + (sp.params[i].max - sp.params[i].min) * (i == ABDUCT ? std::round(u(g)) : u(g)); }
                  for (size_t i = 0; i < 8; i++) if (k == 8 || (int)i == k) v[i] = way || i == ABDUCT ? to[i] : from[i] + (to[i] - from[i]) * (float)(q + 1) / 75; }
              e->process(t.L.data() + at, t.R.data() + at, (int)step, v.data(), h); }
          const double c = edge(t.L, 48000, t.L.size()); if (std::getenv("KK_ALL") && c > -45) std::printf("    %s / %s %s: %.0f dB\n", sp.presets[(size_t)pr].name, k == 8 ? "all" : sp.params[(size_t)k].name, way ? "thrown" : "turned", c); if (c > worst) { worst = c; who = sp.presets[(size_t)pr].name + std::string(" / ") + (k == 8 ? "all" : sp.params[(size_t)k].name) + (way ? " thrown" : " turned"); } }
      std::printf("  72 runs with knobs turned and thrown: worst edge %.0f dB (%s)\n", worst, who.c_str()); CHECK(worst < -34, "a knob clicks: %.0f dB, %s", worst, who.c_str()); }
    /* silence: it rests, costs nothing, and the next sound starts it cleanly; ABDUCT keeps it awake and tells the host so */
    { auto v = values(1); auto e = fxMakeEngine(); e->prepare(48000, 256); CHECK(e->tail() > 5 && e->tail() < 90, "no tail for the host"); run(v, pad(48000, 3), 48000, 256, e.get()); Take z; z.L.assign(48000 * 40, 0); z.R = z.L; run(v, z, 48000, 256, e.get());
      Take q; q.L.assign(48000 * 60, 0); q.R = q.L; const auto t0 = std::chrono::steady_clock::now(); q = run(v, q, 48000, 256, e.get()); const double cpu = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() / 60 * 100; std::printf("  at rest: %.4f %% of one core\n", cpu); CHECK(cpu < 0.05 && rms(q.L) < -150, "it does not rest");
      auto o = run(v, pad(48000, 4), 48000, 256, e.get()); auto w = pad(48000, 4); CHECK(rms(o.L, 48000 * 2) > rms(w.L, 48000 * 2) - 6, "it does not wake up"); v[ABDUCT] = 1; run(v, pad(48000, 1), 48000, 256, e.get()); CHECK(std::isinf(e->tail()), "ABDUCT: the host may switch it off"); z.L.assign(48000 * 90, 0); z.R = z.L; z = run(v, z, 48000, 256, e.get()); CHECK(rms(z.L, 48000 * 80) > -45, "ABDUCT falls asleep"); }
    /* mono: a wide cloud may lose a little, not vanish */
    { auto v = wet(); v[SCATTER] = 1; auto o = run(v, pad(48000, 8, 0), 48000); Buf mo(o.L.size()); for (size_t i = 0; i < mo.size(); i++) mo[i] = 0.5f * (o.L[i] + o.R[i]); const double d = rms(mo, 96000) - rms(o.L, 96000); std::printf("  in mono: %+.1f dB\n", d); CHECK(d > -5, "gone in mono"); }
    { auto v = values(); v[DENSITY] = 1; v[BLOOM] = 1; auto e = fxMakeEngine(); e->prepare(48000, 256); (void)cut; run(v, drums(48000, 4), 48000, 256, e.get()); }
}
