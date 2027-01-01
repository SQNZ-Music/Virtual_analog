// Saitenwerk - struck/plucked-string physical model, up to 16 voices.
// Element = driver -> two coupled delay loops (string A, string B) -> pickup -> body.
// Loop = fractional delay + loss filter + 4 allpasses (stiffness) + gain.
#pragma once
#include "Params.hpp"
#include <vector>
#include <algorithm>
#include <cstring>
#include <cstdint>

class Engine {
  static constexpr int SIZE = 16384, MASK = SIZE - 1, BLK = 64, FXN = 1 << 18, FXM = FXN - 1;
  const std::vector<ParamDef>& PD = params();
  static constexpr double TAU = 6.283185307179586;
  static double cl(double x, double a, double b) { return x < a ? a : x > b ? b : x; }
  struct Coef { double g, a, D; int n; };
  struct Element { std::vector<float> a, b; double z[16], Da, Db, lpA, lpB, exA, exB, nenv, ph, dcA, dcB; int w, pos; bool fresh;
    Element() : a(SIZE), b(SIZE), Da(100), Db(100), w(0) { start(); }
    void start() { std::fill(a.begin(), a.end(), 0.f); std::fill(b.begin(), b.end(), 0.f); std::memset(z, 0, sizeof z); lpA = lpB = exA = exB = ph = dcA = dcB = 0; nenv = 1; w = pos = 0; fresh = true; } };
  struct Voice { bool on = false, gate = false, held = false; int note = 0; double pitch = 60, vel = 0, amp = 0, cl = 0, cr = 0, ll = 0, lr = 0, f[4] = {}; bool peak = false; double lt = 0, lph = 0; uint64_t age = 0; long quiet = 0; Element e[NEL]; };
  struct Fdn { std::vector<float> b; int i = 0, len = 0; double l = 0, o = 0; };
  struct Body { double z[20] = {}; Fdn c[4]; };
  double sr = 48000; std::vector<Voice> V; std::vector<float> tabs[8]; Body body[NEL]; Fdn fdn[8];
  std::vector<float> dl, dr; unsigned dw = 0; double lfo = 0, dt = 0, eqz[6] = {}, cs[NCTL + 1] = {}, midi[NCTL + 1], lastScene = -1, bend = 0, bs = 0, lastPitch = -1, rot[2] = {}, ring = 0, phz[2][6] = {}, hx[2] = {}, env = 0;
  double dc[2] = {}, m[D_COUNT] = {}, fxm[3] = {}, bm = 0; int fxType = -1; std::vector<int> stack;
  float s[P_COUNT], bus[NEL + 2][BLK], vl[NEL][BLK], vr[NEL][BLK]; bool pedal = false; int els = 1; uint64_t clock = 0; uint32_t seed = 1; int newest = -1;
  double rnd() { seed = seed * 1664525u + 1013904223u; return seed / 2147483648.0 - 1; }
  double ease(double ms) const { return 1 - std::exp(-BLK / (ms * .001 * sr)); }

  static double pulse(int d, double t, double r) {
    switch (d) {
      case 0: return std::exp(-t * 1500) * (1 - 2 * std::exp(-t * 9000)) + .25 * r * std::exp(-t * 2500);
      case 1: { double q = std::sin(TAU / 2 * t / .009); return q * q * (1 - t / .006); }
      case 2: { double q = std::sin(TAU / 2 * t / .006); return q * q; }
      case 3: return std::sin(TAU / 2 * t / .002) + .15 * r;
      case 4: { double q = std::sin(TAU / 2 * t / .012); return q * q * std::cos(TAU * 180 * t); }
      case 5: return std::exp(-t * 700) * (std::sin(TAU * 3100 * t) + .6 * std::sin(TAU * 5230 * t));
      case 6: return std::exp(-t * 1200) * std::sin(TAU * 7400 * t + 3 * std::sin(TAU * 1900 * t));
      default: { double q = std::sin(TAU / 2 * t / .05); return r * q * q * .6; }
    }
  }
  double bip(int i) const { return i == C_MOD2 || i == C_BALLX || i == C_BALLY ? cs[i] * 2 - 1 : cs[i]; } // centre-detent controllers
  // All modulation for one voice: 8 scene controllers, aftertouch, velocity, key position, LFO
  void matrix(Voice& c, int n) {
    double src[NSRC]; for (int i = 0; i <= NCTL; i++) src[i] = bip(i);
    src[S_VEL] = c.vel; src[S_KEY] = (c.pitch - 60) / 36;
    c.lt += n / sr; const double del = s[P_LDEL] * s[P_LDEL] * 5., in = del < .01 ? 1 : cl((c.lt - del * .5) / (del * .5), 0, 1);
    src[S_LFO] = std::sin(c.lph) * in;
    for (double& x : m) x = 0;
    for (int i = 0; i < NSRC; i++) for (int k = 0; k < 2; k++) { const int q = P_R + i * 4 + k * 2, d = int(v[q] + .5f); if (d) m[d] += src[i] * s[q + 1]; }
    c.lph += TAU * .05 * std::pow(400., cl(s[P_LFO] + m[D_LFO], 0, 1)) * n / sr; if (c.lph > TAU) c.lph -= TAU;
    const double vd = cl(s[P_VIB] + m[D_VIB], 0, 1); m[D_PITCH] = m[D_PITCH] * 12 + src[S_LFO] * vd * vd;
  }
  double mod(int dst, double x) const { return cl(x + m[dst], 0, 1); }
  static double blep(double t, double d) { if (t < d) { t /= d; return t + t - t * t - 1; } if (t > 1 - d) { t = (t - 1) / d; return t * t + t + t + 1; } return 0; }
  // Periodic driver waves, t = phase 0..1, d = phase step
  static double wave(int w, double t, double d) {
    const double x = TAU * t;
    switch (w) {
      case 0: return 1 - 2 * t + blep(t, d);
      case 1: { double u = t + .75; if (u >= 1) u -= 1; return ((t < .25 ? 1. : -1.) + blep(t, d) - blep(u, d) + .5) * .7; }
      case 2: return std::sin(x);
      case 3: return .5 * (std::sin(x) + .7 * std::sin(2 * x) + .5 * std::sin(3 * x) + .35 * std::sin(4 * x) + (d < .05 ? .25 * std::sin(8 * x) : 0));
      case 4: return d < .03 ? std::sin(x + 2.2 * std::sin(3 * x) + .8 * std::sin(7 * x)) : std::sin(x + std::sin(2 * x));
      default: { double y = 0; const double f0 = 1 / d; (void)f0; for (int h = 1; h <= 12 && h * d < .45; h++) { const double f = h * d * 48000, g = std::exp(-std::pow((f - 700) / 260, 2)) + .7 * std::exp(-std::pow((f - 1150) / 300, 2)) + .35 * std::exp(-std::pow((f - 2800) / 500, 2)) + .12; y += g * std::sin(h * x); } return y * .5; }
    }
  }
  Coef coef(double hz, double d, double t60, double stiff) const {
    const double P = sr / hz, w = TAU / P, mag = (1 - d) / std::sqrt(1 + d * d - 2 * d * std::cos(w)); Coef c;
    c.g = std::min(std::pow(10., -3 / (hz * t60)) / mag, .99995);
    const double r = std::max(1., P / 8); c.n = P < 12 ? 0 : 4; c.a = c.n ? -std::min((1 - (1 - stiff) * (1 - stiff)) * .975, (r - 1) / (r + 1)) : 0;
    const double ap = c.n ? 4 * (w - 2 * std::atan(c.a * std::sin(w) / (1 + c.a * std::cos(w)))) / w : 0, lp = std::atan(d * std::sin(w) / (1 - d * std::cos(w))) / w;
    c.D = cl(P - ap - lp, 2.01, SIZE - 8); return c;
  }
  static double tap(const std::vector<float>& b, int w, double D) {
    const int j = int(D), o = w - j; const double r = D - j, y0 = b[(o + 1) & MASK], y1 = b[o & MASK], y2 = b[(o - 1) & MASK], y3 = b[(o - 2) & MASK];
    return y1 + .5 * r * (y2 - y0 + r * (2 * y0 - 5 * y1 + 4 * y2 - y3 + r * (3 * (y1 - y2) + y3 - y0)));
  }
  static double lin(const std::vector<float>& b, int w, double D) { const int j = int(D); const double r = D - j; return b[(w - 1 - j) & MASK] * (1 - r) + b[(w - 2 - j) & MASK] * r; }

  void element(Voice& vc, int k, double relT, int n) {
    const float* q = s + elp(k); const float* qd = v + elp(k); Element& e = vc.e[k]; const int drv = int(qd[E_DRV] + .5f), mode = int(qd[E_MODE] + .5f), wv = drv - NWAVE0;
    const std::vector<float>& tab = tabs[wv >= 0 ? 0 : drv];
    const double hz = cl(440 * std::pow(2., (vc.pitch - 69 + q[E_TUNE] + bs * 2 + m[D_PITCH]) / 12), 8, sr / 8), hzB = cl(hz * std::pow(2., (q[E_SPLIT] + m[D_DET] * 2) / 12), 8, sr / 6);
    const double damp = std::pow(mod(D_DAMP, q[E_DAMP]), 1.5) * .93, st = mod(D_STIFF, q[E_STIFF]), fb = mod(D_FB, q[E_FB]);
    double t60 = .08 * std::pow(300., mod(D_DECAY, q[E_DECAY])) * std::pow(2., (60 - vc.pitch) / 24); if (!vc.gate) t60 = std::min(t60, relT);
    Coef A = coef(hz, damp, t60, st), B = coef(hzB, damp, t60, st); const double cross = mod(D_CROSS, q[E_CROSS]) * .5;
    const double fr = std::sqrt(1 - A.g * A.g) * 2.6, res = (1 - A.g) * 1.3 + .0025;
    const bool hot = fb > .005 && vc.gate; if (hot) { const double f = std::sqrt(fb); A.g += (1.02 / (1 - damp * .25) - A.g) * f; B.g += (1.02 / (1 - damp * .25) - B.g) * f; }
    if (e.fresh) { e.Da = A.D; e.Db = B.D; e.fresh = false; }
    const double dDa = (A.D - e.Da) / n, dDb = (B.D - e.Db) / n, pos = .03 + mod(D_POS, q[E_POS]) * .47;
    const double hard = 1 - std::pow(1 - cl(mod(D_HARD, q[E_HARD]) * .85 + vc.vel * .25, .03, .98), .6) * .97, noise = mod(D_NOISE, q[E_NOISE]), ng = std::exp(-1 / (.02 * sr)), dck = TAU * 6 / sr;
    const double period = sr / (2 * std::pow(30., mod(D_RATE, q[E_RATE]))), lev = mod(D_LEVEL, q[E_LEVEL]) * 1.1, mixB = mod(D_MIXB, q[E_MIXB]), wd = q[E_WIDTH], dr = mod(D_DRIVE, q[E_DRIVE]), dg = 1 + dr * dr * 60, dn = 1 / std::pow(dg, .62);
    const double ga = (1 - mixB * .5), gb = mixB, aL = (.7 + .25 * wd) * lev, aR = (.7 - .65 * wd) * lev, dph = hz / sr, four = 4 / dph;
    for (int i = 0; i < n; i++) {
      double x = 0, xb = 0;
      if (vc.gate || mode == 0) {
        if (wv >= 0) { if (mode == 2 || e.pos < four) { x = wave(wv, e.ph, dph) * (mode == 2 ? res * (1 - noise * .8) : .5); e.ph += dph; if (e.ph >= 1) e.ph -= 1; } }
        else if (e.pos < int(tab.size())) x = tab[e.pos];
        if (e.pos < 0x3fffffff) e.pos++;
        if (mode == 1 && e.pos >= period) { e.pos = 0; e.nenv = 1; e.ph = 0; }
        if (mode == 2) { const double nz = fr * (wv >= 0 ? noise : .35 + noise); if (wv < 0) x *= .25; xb = x + rnd() * nz; x += rnd() * nz; }
        else { xb = x + rnd() * noise * e.nenv * .7; x += rnd() * noise * e.nenv * .7; e.nenv *= ng; }
      }
      x = e.exA += hard * (x * vc.vel - e.exA); xb = e.exB += hard * (xb * vc.vel - e.exB);
      e.Da += dDa; e.Db += dDb;
      double sa = tap(e.a, e.w, e.Da), sb = tap(e.b, e.w, e.Db);
      double pa = (sa - lin(e.a, e.w, pos * e.Da)) * ga, pb = (sb - lin(e.b, e.w, pos * e.Db)) * gb;
      e.lpA = sa = (1 - damp) * sa + damp * e.lpA; e.lpB = sb = (1 - damp) * sb + damp * e.lpB;
      for (int j = 0; j < A.n; j++) { const double y = A.a * sa + e.z[j]; e.z[j] = sa - A.a * y; sa = y; }
      for (int j = 0; j < B.n; j++) { const double y = B.a * sb + e.z[8 + j]; e.z[8 + j] = sb - B.a * y; sb = y; }
      sa *= A.g; sb *= B.g;
      if (hot) { e.dcA += dck * (sa - e.dcA); e.dcB += dck * (sb - e.dcB); sa = .7 * std::tanh((sa - e.dcA) * 1.43); sb = .7 * std::tanh((sb - e.dcB) * 1.43); }
      e.a[e.w & MASK] = float(sa + cross * (sb - sa) + x + 1e-18); e.b[e.w & MASK] = float(sb + cross * (sa - sb) + xb + 1e-18); e.w = (e.w + 1) & 0x3fffffff;
      if (dr > .004) { pa = std::tanh(pa * dg) * dn; pb = std::tanh(pb * dg) * dn; }
      vl[k][i] = float(pa * aL + pb * aR); vr[k][i] = float(pa * aR + pb * aL);
    }
  }
  void voice(Voice& c, int n) {
    const double pt = v[P_PORTA] < .01f ? 0 : v[P_PORTA] * v[P_PORTA] * 4.;
    if (pt <= 0) c.pitch = c.note; else { const double k = 1 - std::exp(-n * 4 / (pt * sr)); c.pitch += (c.note - c.pitch) * k; if (std::fabs(c.note - c.pitch) < .001) c.pitch = c.note; }
    if (&c == &V[std::max(0, newest)]) lastPitch = c.pitch;
    matrix(c, n); if (&c == &V[std::max(0, newest)]) { fxm[0] = m[D_FXMIX]; fxm[1] = m[D_FXTIME]; fxm[2] = m[D_FXDEP]; }
    const double atk = 1 / std::max(32., s[P_ATK] * s[P_ATK] * 3. * sr), relT = .03 + s[P_REL] * s[P_REL] * 6., relK = std::pow(10., -3 / (relT * sr)), sus = s[P_SUS], decK = std::pow(10., -3 / ((.02 + s[P_DEC] * s[P_DEC] * 8) * sr));
    for (int k = 0; k < els; k++) element(c, k, relT, n);
    const double fk = cl(mod(D_CUT, s[P_CUT]) + (c.pitch - 60) / 120 * s[P_KEY] * .9 + (c.vel - .7) * .15, 0, 1), fc = std::min(25 * std::pow(720., fk), sr * .45);
    const double G = std::tan(TAU / 2 * fc / sr), K = 2 - 1.93 * mod(D_RES, s[P_RES]), a1 = 1 / (1 + G * (G + K)), a2 = G * a1, a3 = G * a2, sh = mod(D_SHAPE, s[P_SHAPE]) * 2;
    const double lp = std::max(0., 1 - sh), bp = (1 - std::fabs(1 - sh)) * K, hp = std::max(0., sh - 1); double* f = c.f; double en = 0;
    for (int i = 0; i < n; i++) {
      if (!c.gate) c.amp *= relK; else if (!c.peak) { c.amp += atk; if (c.amp >= 1) { c.amp = 1; c.peak = true; } } else c.amp = sus + (c.amp - sus) * decK;
      double l = 0, r = 0;
      for (int k = 0; k < els; k++) { l += vl[k][i]; r += vr[k][i]; bus[k][i] += float((vl[k][i] + vr[k][i]) * c.amp); }
      en += l * l + r * r;
      double v3 = l - f[1], v1 = a1 * f[0] + a2 * v3, v2 = f[1] + a2 * f[0] + a3 * v3; f[0] = 2 * v1 - f[0]; f[1] = 2 * v2 - f[1]; c.ll = (lp * v2 + bp * v1 + hp * (l - K * v1 - v2)) * c.amp;
      v3 = r - f[3]; v1 = a1 * f[2] + a2 * v3; v2 = f[3] + a2 * f[2] + a3 * v3; f[2] = 2 * v1 - f[2]; f[3] = 2 * v2 - f[3]; c.lr = (lp * v2 + bp * v1 + hp * (r - K * v1 - v2)) * c.amp;
      bus[NEL][i] += float(c.ll); bus[NEL + 1][i] += float(c.lr);
    }
    c.quiet = en / n < 1e-9 ? c.quiet + n : 0;
    if ((!c.gate && c.amp < 1e-4) || c.quiet > sr * .7) c.on = false;
  }
  void bodies(int k, int n) {
    static const double M[2][5][3] = {{{104, 9, 1}, {232, 11, .9}, {392, 9, .5}, {587, 9, .5}, {1760, 10, .25}}, {{86, 6, .8}, {238, 8, .9}, {515, 9, .8}, {1160, 10, .6}, {2350, 10, .4}}};
    const int t = int(v[elp(k) + E_BODY] + .5f); const double g = cl(s[elp(k) + E_BAMT] + bm, 0, 1); if (!t || g <= 0) return;
    const float* x = bus[k]; Body& b = body[k];
    if (t == 3) { for (Fdn& c : b.c) for (int i = 0; i < n; i++) { const double y = c.b[c.i]; c.l += .45 * (y - c.l); c.b[c.i] = float(x[i] * .05 + c.l * .988 + 1e-18); if (++c.i == int(c.b.size())) c.i = 0; const float o = float(y * g * 1.2); bus[NEL][i] += o; bus[NEL + 1][i] += o; } return; }
    for (int m = 0; m < 5; m++) {
      const double w = TAU * M[t - 1][m][0] / sr, al = std::sin(w) / (2 * M[t - 1][m][1]), q = 1 / (1 + al), b0 = al * q, c1 = -2 * std::cos(w) * q, c2 = (1 - al) * q, ga = M[t - 1][m][2] * g * 2.4; double* z = b.z + m * 2;
      for (int i = 0; i < n; i++) { const double y = b0 * x[i] + z[0]; z[0] = z[1] - c1 * y; z[1] = -b0 * x[i] - c2 * y + 1e-18; const float o = float(y * ga); bus[NEL][i] += o; bus[NEL + 1][i] += o; }
    }
  }
  void setReverb(int type) {
    static const int fl[8] = {1116, 1356, 1491, 1617, 1853, 2137, 2389, 2777}; static const double sz[6] = {1, 1.35, .55, .8, 1.1, 2.3};
    for (int i = 0; i < 8; i++) { Fdn& d = fdn[i]; d.len = std::min(int(d.b.size()), int(fl[i] * sz[type] * sr / 44100)); d.i = 0; d.l = 0; std::fill(d.b.begin(), d.b.end(), 0.f); }
  }
  void fx(float* L, float* R, int n) {
    const int type = int(v[P_FX] + .5f); const double mix = cl(s[P_FXMIX] + fxm[0], 0, 1), tm = cl(s[P_FXTIME] + fxm[1], 0, 1), dep = cl(s[P_FXDEP] + fxm[2], 0, 1);
    if (type != fxType) { if (type >= FX_HALL && type <= FX_CANYON) setReverb(type); fxType = type; }
    if (!type) return;
    if (type <= FX_CANYON) {
      static const double ba[6] = {0, .72, .5, .7, .86, .8}, br[6] = {0, .25, .4, .55, .12, .18}; const double gain = ba[type] + tm * (.985 - ba[type]), lp = br[type] + dep * (.92 - br[type]);
      for (int i = 0; i < n; i++) {
        double q = 0; for (Fdn& d : fdn) { d.o = d.b[d.i]; d.l += lp * (d.o - d.l); q += d.l; } q *= .25;
        for (int k = 0; k < 8; k++) { Fdn& d = fdn[k]; d.b[d.i] = float((d.l - q) * gain + (k & 1 ? R[i] : L[i]) * .4 + 1e-18); if (++d.i == d.len) d.i = 0; }
        L[i] = float(L[i] * (1 - mix * .4) + (fdn[0].o + fdn[2].o - fdn[4].o + fdn[6].o) * mix * .8); R[i] = float(R[i] * (1 - mix * .4) + (fdn[1].o - fdn[3].o + fdn[5].o + fdn[7].o) * mix * .8);
      }
      return;
    }
    const double hz = type == FX_FLANGER || type == FX_PHASER ? .05 * std::pow(40., tm) : type == FX_ROTOR ? .6 * std::pow(12., tm) : .12 * std::pow(50., tm), rate = hz * TAU / sr;
    const double tgt = (.06 + tm * .74) * sr, fb = dep * .82, glide = 1 - std::exp(-1 / (.1 * sr)), rinc = 20 * std::pow(150., tm) * TAU / sr;
    auto rd = [&](const std::vector<float>& b, double d) { const unsigned j = unsigned(d); const double r = d - j; return b[(dw - j) & FXM] * (1 - r) + b[(dw - j - 1) & FXM] * r; };
    for (int i = 0; i < n; i++, dw++) {
      lfo += rate; if (lfo > TAU) lfo -= TAU; const double si = std::sin(lfo), co = std::cos(lfo); double l = L[i], r = R[i], a = 0, b = 0, dry = 1 - mix * .5, wet = mix * .7;
      switch (type) {
        case FX_PAN: a = l * (1 - .9 * (.5 + .5 * si)); b = r * (1 - .9 * (.5 + .5 * si * (1 - 2 * dep))); dry = 1 - mix; wet = mix; break;
        case FX_RING: ring += rinc; if (ring > TAU) ring -= TAU; a = l * std::sin(ring) * 1.4; b = r * std::sin(ring + dep * TAU / 4) * 1.4; dry = 1 - mix; wet = mix; break;
        case FX_EXCITER: { const double k = .1 + .5 * tm; for (int c = 0; c < 2; c++) { const double x = c ? r : l; hx[c] += k * (x - hx[c]); const double h = x - hx[c]; (c ? b : a) = std::tanh(h * (2 + 14 * dep)) * .5; } dry = 1; wet = mix; break; }
        case FX_PHASER: for (int c = 0; c < 2; c++) { double x = c ? r : l, y = x + phz[c][5] * dep * .6; const double w = .12 + .8 * (.5 + .5 * (c ? co : si)), g = (1 - w) / (1 + w); for (int k = 0; k < 4; k++) { const double o = -g * y + phz[c][k]; phz[c][k] = y + g * o; y = o; } phz[c][5] = y; (c ? b : a) = y; } wet = mix * .6; break;
        case FX_CHORUS: case FX_FLANGER: case FX_ROTOR: {
          const double ba = (type == FX_CHORUS ? .014 : type == FX_ROTOR ? .004 : .003) * sr, de = (type == FX_CHORUS ? .005 : type == FX_ROTOR ? .0012 : .0025) * sr * (type == FX_ROTOR ? .4 + .6 * dep : dep), f = type == FX_FLANGER ? .7 : 0;
          dl[dw & FXM] = float(l); dr[dw & FXM] = float(r); a = rd(dl, ba + de * si); b = rd(dr, ba + de * (type == FX_ROTOR ? -si : co)); dl[dw & FXM] = float(l + a * f); dr[dw & FXM] = float(r + b * f);
          if (type == FX_ROTOR) { a *= .7 + .3 * co; b *= .7 - .3 * co; dry = 1 - mix; wet = mix * 1.2; } break; }
        case FX_SYMPH: { dl[dw & FXM] = float(l); dr[dw & FXM] = float(r); const double B = .012 * sr, E = .004 * sr * dep, s2 = std::sin(lfo + 2.09), s3 = std::sin(lfo + 4.19), t = std::sin(2 * lfo) * .15;
          a = .6 * (rd(dl, B + E * (si + t)) + rd(dr, B * 1.4 + E * (s2 - t)) * .8 + rd(dl, B * 1.9 + E * s3)); b = .6 * (rd(dr, B + E * (s3 + t)) + rd(dl, B * 1.5 + E * (si - t)) * .8 + rd(dr, B * 2.1 + E * s2)); break; }
        default: dt += (tgt - dt) * glide; a = rd(dl, dt); b = rd(dr, dt); if (type == FX_ECHO) { dl[dw & FXM] = float(l + a * fb); dr[dw & FXM] = float(r + b * fb); } else { dl[dw & FXM] = float((l + r) * .6 + b * fb); dr[dw & FXM] = float(a * fb); } dry = 1; wet = mix;
      }
      L[i] = float(l * dry + a * wet); R[i] = float(r * dry + b * wet);
    }
  }
  void setEls() { const int t = 1 + int(v[P_ELS] + .5f); if (t != els) { for (Voice& c : V) { if (c.on) { c.cl += c.ll; c.cr += c.lr; } c.on = false; } els = t; } }
  double sceneValue(int i) const { const float* q = v + P_S + i * 3; const double p = v[P_SCENE] * 2; return p < 1 ? q[0] + (q[1] - q[0]) * p : q[1] + (q[2] - q[1]) * (p - 1); }
  void block(float* L, float* R, int n) {
    const double k = ease(15), kc = ease(25), kb = ease(5);
    for (int i = 0; i < P_COUNT; i++) s[i] += float((v[i] - s[i]) * k);
    if (std::fabs(v[P_SCENE] - lastScene) > 1e-4) { for (int i = 0; i < NCTL; i++) midi[i] = -1; lastScene = v[P_SCENE]; }
    for (int i = 0; i <= NCTL; i++) cs[i] += ((i == NCTL ? std::max(0., midi[i]) : midi[i] >= 0 ? midi[i] : sceneValue(i)) - cs[i]) * kc;
    bs += (bend - bs) * kb; setEls(); std::memset(bus, 0, sizeof bus);
    const double ck = std::exp(-1 / (.0015 * sr));
    for (Voice& c : V) { if (c.on) voice(c, n); if (std::fabs(c.cl) + std::fabs(c.cr) > 1e-6) for (int i = 0; i < n; i++) { bus[NEL][i] += float(c.cl); bus[NEL + 1][i] += float(c.cr); c.cl *= ck; c.cr *= ck; } else c.cl = c.cr = 0; }
    bm = 0; for (int i = 0; i <= NCTL; i++) for (int q = 0; q < 2; q++) if (int(v[P_R + i * 4 + q * 2] + .5f) == D_BAMT) bm += bip(i) * s[P_R + i * 4 + q * 2 + 1];
    for (int e = 0; e < els; e++) bodies(e, n);
    std::memcpy(L, bus[NEL], n * sizeof(float)); std::memcpy(R, bus[NEL + 1], n * sizeof(float)); fx(L, R, n);
    const double f0 = TAU * 5 / sr, f1 = 1 - std::exp(-TAU * 160 / sr), f2 = 1 - std::exp(-TAU * 900 / sr), f3 = 1 - std::exp(-TAU * 4500 / sr), g1 = std::pow(10., s[P_EQ1] / 20), g2 = std::pow(10., s[P_EQ2] / 20), g3 = std::pow(10., s[P_EQ3] / 20), g4 = std::pow(10., s[P_EQ4] / 20), vol = s[P_VOL] * s[P_VOL] * 2.2;
    for (int c = 0; c < 2; c++) { float* o = c ? R : L; double* z = eqz + c * 3; for (int i = 0; i < n; i++) { dc[c] += f0 * (o[i] - dc[c]); const double x = o[i] - dc[c]; z[0] += f1 * (x - z[0]); z[1] += f2 * (x - z[1]); z[2] += f3 * (x - z[2]); o[i] = float(std::tanh((z[0] * g1 + (z[1] - z[0]) * g2 + (z[2] - z[1]) * g3 + (x - z[2]) * g4) * vol)); } }
  }
  void start(Voice& c, int n, double vel) {
    if (c.on) { c.cl += c.ll; c.cr += c.lr; }
    switch (int(v[P_VEL] + .5f)) { case 1: vel = std::sqrt(vel); break; case 2: vel *= vel; break; case 3: vel = vel * vel * vel; break; case 4: vel = .35 + .65 * vel; break; case 5: vel = .8; break; }
    c.on = c.gate = true; c.held = c.peak = false; c.note = n; c.vel = vel; c.age = ++clock; c.amp = c.ll = c.lr = c.lt = c.lph = 0; c.quiet = 0; std::memset(c.f, 0, sizeof c.f);
    c.pitch = v[P_PORTA] >= .01f && lastPitch >= 0 ? lastPitch : n; for (int k = 0; k < els; k++) c.e[k].start(); newest = int(&c - V.data());
  }
public:
  float v[P_COUNT];
  explicit Engine(double rate) : V(16), dl(FXN), dr(FXN) { for (int i = 0; i < P_COUNT; i++) v[i] = s[i] = PD[i].def; for (double& x : midi) x = -1; stack.reserve(128); setRate(rate); }
  void setRate(double rate) {
    sr = rate; static const double len[8] = {.004, .009, .006, .002, .012, .008, .005, .05};
    for (int d = 0; d < 8; d++) { const int n = int(std::ceil(len[d] * sr)); tabs[d].resize(n); double e = 0; for (int i = 0; i < n; i++) { const double x = pulse(d, i / sr, rnd()); tabs[d][i] = float(x); e += x * x; } const float g = float(.495 / std::pow(e / (sr / 1000), .35)); for (float& x : tabs[d]) x *= g; }
    static const double cf[4] = {110, 146.83, 196, 329.63}; for (Body& b : body) { std::memset(b.z, 0, sizeof b.z); for (int i = 0; i < 4; i++) { b.c[i].b.assign(size_t(sr / cf[i] + .5), 0.f); b.c[i].i = 0; b.c[i].l = 0; } }
    for (Fdn& d : fdn) { d.b.assign(size_t(2777 * 2.31 * sr / 44100), 0.f); d.len = int(d.b.size()); } fxType = -1;
    dt = .3 * sr; panic(); std::fill(dl.begin(), dl.end(), 0.f); std::fill(dr.begin(), dr.end(), 0.f);
  }
  void snap() { std::memcpy(s, v, sizeof s); for (int i = 0; i < NCTL; i++) cs[i] = sceneValue(i); setEls(); }
  int maxVoices() const { static const int q[4] = {16, 8, 5, 4}; return v[P_POLY] > .5f ? 16 : q[std::min(els, 4) - 1]; }
  void noteOn(int n, double vel) {
    setEls(); vel = cl(vel, .02, 1); const int mono = int(v[P_MONO] + .5f);
    if (mono) {
      for (size_t i = 0; i < stack.size(); i++) if (stack[i] == n) { stack.erase(stack.begin() + i); break; }
      const bool legato = !stack.empty(); if (stack.size() < 128) stack.push_back(n); Voice& c = V[0];
      for (int i = 1; i < 16; i++) V[i].gate = false;
      if (mono == 2 && legato && c.on && c.gate) { c.note = n; c.held = false; return; }
      start(c, n, vel); return;
    }
    const int max = maxVoices(); Voice* b = nullptr; double best = 1e300;
    for (int i = 0; i < max; i++) { Voice& c = V[i]; if (c.on && c.note == n) { c.gate = false; c.held = false; } const double sc = !c.on ? -1 : (c.gate ? 1e15 : 0) + double(c.age); if (sc < best) { best = sc; b = &c; } }
    start(*b, n, vel);
  }
  void noteOff(int n) {
    if (v[P_MONO] > .5f) {
      const bool top = !stack.empty() && stack.back() == n; for (size_t i = 0; i < stack.size(); i++) if (stack[i] == n) { stack.erase(stack.begin() + i); break; }
      if (top && !stack.empty()) { if (v[P_MONO] > 1.5f) V[0].note = stack.back(); else start(V[0], stack.back(), V[0].vel); return; }
      if (!stack.empty()) return;
    }
    for (Voice& c : V) if (c.on && c.gate && c.note == n) { if (pedal) c.held = true; else c.gate = false; }
  }
  void sustain(bool d) { pedal = d; if (!d) for (Voice& c : V) if (c.held) { c.held = false; c.gate = false; } }
  void control(int i, double x) { midi[i] = x; }
  void pitchBend(double x) { bend = x; }
  void allOff() { pedal = false; stack.clear(); for (Voice& c : V) c.gate = c.held = false; }
  void panic() { pedal = false; stack.clear(); for (Voice& c : V) { c.on = c.gate = c.held = false; c.cl = c.cr = 0; } lastPitch = -1; }
  void render(float* L, float* R, int n) { while (n > 0) { const int k = std::min(n, int(BLK)); block(L, R, k); L += k; R += k; n -= k; } }
  double ctlNow(int i) const { return cs[i]; }
  bool sounding(int n) const { for (const Voice& x : V) if (x.on && x.gate && x.note == n) return true; return false; }
  int elements() const { return els; }
  int count() const { int c = 0; for (const Voice& x : V) c += x.on; return c; }
  // Shape of both strings of the newest voice, for the editor (read only)
  bool shape(int k, float* out, int N) const {
    if (newest < 0 || !V[newest].on) return false; const Voice& c = V[newest]; const Element& e = c.e[k < els ? k : 0]; const int w = e.w;
    for (int q = 0; q < 2; q++) { const std::vector<float>& b = q ? e.b : e.a; const double D = q ? e.Db : e.Da; for (int i = 0; i < N; i++) { const double h = double(i) / (N - 1) * D / 2; out[q * N + i] = float((b[(w - 1 - int(h)) & MASK] - b[(w - 1 - int(D - h)) & MASK]) * c.amp); } }
    return true;
  }
};
