// Saitenwerk editor: a guitar top whose strings show the computed delay lines
#include "DistrhoUI.hpp"
#include "Plugin.hpp"
#include "Font.hpp"
#include <functional>
#include <string>
#include <vector>
START_NAMESPACE_DISTRHO
static const float W = 1200, H = 760, TOP = 58, KB = 664;
static const float NUTX = 26, BRX = 1106, SY = 218, HX = 770, HY = 218, HR = 122;
static Color rgb(uint32_t c, float a = 1) { return Color(int(c >> 16 & 255), int(c >> 8 & 255), int(c & 255), a); }
static const uint32_t CREAM = 0xfaecd0, INK = 0x24140f, EBONY = 0x21130f, EBONY2 = 0x38231b, RED = 0xd63a1e, PETROL = 0x0d5257, PETROL2 = 0x093b40, BRASS = 0xe8b95c, SPRUCE = 0xe9c183;

class SaitenwerkUI : public UI {
  enum Kind { KNOB, MENU, FADER, PAD, SCENE, BAR, BTN, KEYS, STRUM };
  struct Hit { Kind k; float x, y, w, h; int p; std::function<void()> f; };
  struct Menu { bool on = false; float x, y, w, rowh; int rows, cols; std::vector<std::string> items; int sel; std::function<void(int)> pick; } menu;
  float v[P_COUNT]; std::vector<Hit> hits; Hit drag; bool dragging = false; float dx0 = 0, dy0 = 0, dv = 0, mx = 0, my = 0; int page = 0, el = 0, cur = 0, note = -1, lastString = -1, oct = 0, hover = -1; double lastClick = 0; float lcx = 0, lcy = 0;
  float gain = 1, shp[NEL][240]; bool live[NEL] = {}; FontId reg, bold; Engine* eng = nullptr; bool dirtyName = true, edited = false; int idle = 0;
  Engine* engine() { if (!eng) if (auto* p = static_cast<SaitenwerkPlugin*>(getPluginInstancePointer())) eng = &p->e; return eng; }

  void set(int p, float x) { const ParamDef& d = params()[p]; x = std::max(d.min, std::min(d.max, x)); if (d.fmt == LIST) x = std::floor(x + .5f); if (x == v[p]) return; v[p] = x; setParameterValue(uint32_t(p), x); dirtyName = true; }
  void poke(int p, float x) { editParameter(uint32_t(p), true); set(p, x); editParameter(uint32_t(p), false); }
  void load(int k) { cur = k; for (int i = 0; i < P_COUNT; i++) { const float x = presetValue(k, i); if (x != v[i]) poke(i, x); } el = std::min(el, els() - 1); dirtyName = true; }
  void checkName() {
    if (!dirtyName) return; dirtyName = false; auto same = [&](int k) { for (int i = 0; i < P_COUNT; i++) if (i != P_SCENE && i != P_VOL && std::fabs(presetValue(k, i) - v[i]) > 2e-3f) return false; return true; };
    if (same(cur)) { edited = false; return; } for (int k = 0; k < int(presets().size()); k++) if (same(k)) { cur = k; edited = false; return; } edited = true;
  }
  int els() const { return 1 + int(v[P_ELS] + .5f); }
  float ctl(int i) const { const float* q = v + P_S + i * 3; const float p = v[P_SCENE] * 2; return p < 1 ? q[0] + (q[1] - q[0]) * p : q[1] + (q[2] - q[1]) * (p - 1); }
  // Moving a controller stores it in the nearest scene, so that the morph passes through the shown value
  void setCtl(int i, float x) { const float t = v[P_SCENE] * 2; const int k = int(t + .5f), o = t > k ? k + 1 : k - 1; const float w = 1 - std::fabs(t - k); const int q = P_S + i * 3; set(q + k, w > .999f ? x : (x - (1 - w) * v[q + o]) / w); }
  static std::string dst(int s, int k, const float* v) { const int q = P_R + s * 4 + k * 2; return int(v[q] + .5f) ? fmtParam(q, v[q]) : ""; }

  // ---- drawing helpers
  void box(float x, float y, float w, float h, float r, const Color& c) { beginPath(); roundedRect(x, y, w, h, r); fillColor(c); fill(); }
  void grad(float x, float y, float w, float h, float r, const Color& a, const Color& b) { beginPath(); roundedRect(x, y, w, h, r); fillPaint(linearGradient(x, y, x, y + h, a, b)); fill(); }
  void line(float x0, float y0, float x1, float y1, float w, const Color& c) { beginPath(); moveTo(x0, y0); lineTo(x1, y1); strokeWidth(w); strokeColor(c); stroke(); }
  void disc(float x, float y, float r, const Color& c) { beginPath(); circle(x, y, r); fillColor(c); fill(); }
  void txt(float x, float y, const std::string& s, float size, const Color& c, int al = ALIGN_LEFT, bool b = false) { if (s.empty()) return; fontFaceId(b ? bold : reg); fontSize(size); textAlign(al | ALIGN_MIDDLE); fillColor(c); text(x, y, s.c_str(), nullptr); }
  float tw(const std::string& s, float size, bool b = false) { if (s.empty()) return 0; fontFaceId(b ? bold : reg); fontSize(size); Rectangle<float> r; textAlign(ALIGN_LEFT | ALIGN_MIDDLE); return textBounds(0, 0, s.c_str(), nullptr, r); }
  void fit(float x, float y, std::string s, float size, float w, const Color& c, int al) { while (size > 12 && tw(s, size) > w) size -= .5f; txt(x, y, s, size, c, al); }
  void hit(Kind k, float x, float y, float w, float h, int p, std::function<void()> f = nullptr) { hits.push_back({k, x, y, w, h, p, f}); }
  void button(float x, float y, float w, float h, const std::string& s, bool on, bool dark, std::function<void()> f) {
    const bool hv = !menu.on && mx >= x && mx < x + w && my >= y && my < y + h; if (on) box(x, y, w, h, 5, rgb(RED)); else { beginPath(); roundedRect(x + .75f, y + .75f, w - 1.5f, h - 1.5f, 5); fillColor(rgb(dark ? CREAM : INK, hv ? .18f : .06f)); fill(); strokeWidth(1.5f); strokeColor(rgb(dark ? CREAM : INK, .55f)); stroke(); }
    fit(x + w / 2, y + h / 2 + 1, s, 15, w - 10, rgb(on || dark ? CREAM : INK), ALIGN_CENTER); hit(BTN, x, y, w, h, -1, f);
  }
  void knob(float cx, float y, float w, int p, bool dark) {
    const ParamDef& d = params()[p]; const Color fg = rgb(dark ? CREAM : INK); const float r = 20, cy = y + 45;
    fit(cx, y + 7, d.label, 14, w - 6, rgb(dark ? CREAM : INK, .85f), ALIGN_CENTER);
    if (d.fmt == LIST) { const float bw = w - 10; beginPath(); roundedRect(cx - bw / 2, cy - 15, bw, 30, 5); fillPaint(linearGradient(0, cy - 15, 0, cy + 15, rgb(dark ? 0x120a08 : 0xfff6e2), rgb(dark ? 0x2b1a14 : 0xf3dfb8))); fill(); strokeWidth(1); strokeColor(rgb(dark ? CREAM : INK, .35f)); stroke();
      fit(cx, cy + 1, fmtParam(p, v[p]), 14.5f, bw - 8, fg, ALIGN_CENTER); hit(MENU, cx - bw / 2, cy - 15, bw, 30, p); return; }
    const float n = (v[p] - d.min) / (d.max - d.min), a0 = float(M_PI) * .75f, a1 = float(M_PI) * 2.25f, a = a0 + (a1 - a0) * n, z = d.min < 0 ? a0 + (a1 - a0) * (-d.min / (d.max - d.min)) : a0;
    strokeWidth(3.5f); lineCap(ROUND); beginPath(); arc(cx, cy, r + 5, a0, a1, CW); strokeColor(rgb(dark ? CREAM : INK, .18f)); stroke();
    if (std::fabs(a - z) > .02f) { beginPath(); arc(cx, cy, r + 5, std::min(a, z), std::max(a, z), CW); strokeColor(rgb(RED)); stroke(); }
    beginPath(); circle(cx, cy + 3, r); fillPaint(radialGradient(cx, cy + 4, r * .7f, r * 1.25f, rgb(0x000000, .45f), rgb(0x000000, 0))); fill();
    beginPath(); circle(cx, cy, r - 1); fillPaint(linearGradient(cx - r * .6f, cy - r, cx + r * .6f, cy + r, rgb(0x6a4a3b), rgb(0x1a0e0a))); fill();
    beginPath(); circle(cx, cy, r - 5); fillPaint(linearGradient(cx - r * .5f, cy - r, cx + r * .5f, cy + r, rgb(0x3b251c), rgb(0x24150f))); fill();
    line(cx + std::cos(a) * 6, cy + std::sin(a) * 6, cx + std::cos(a) * (r - 4), cy + std::sin(a) * (r - 4), 3, rgb(CREAM));
    fit(cx, y + 80, fmtParam(p, v[p]), 14.5f, w - 4, fg, ALIGN_CENTER); hit(KNOB, cx - w / 2, y + 12, w, 74, p);
  }

  // ---- parts
  void top() {
    grad(0, 0, W, TOP, 0, rgb(EBONY2), rgb(EBONY)); txt(24, TOP / 2 + 1, "Saitenwerk", 31, rgb(CREAM), ALIGN_LEFT, true);
    button(200, 11, 92, 36, "Spielen", page == 0, true, [this] { page = 0; }); button(298, 11, 112, 36, "Klang bauen", page == 1, true, [this] { page = 1; });
    const int n = int(presets().size()); button(438, 11, 36, 36, "<", false, true, [this, n] { load((cur + n - 1) % n); }); button(786, 11, 36, 36, ">", false, true, [this, n] { load((cur + 1) % n); });
    box(480, 11, 300, 36, 5, rgb(CREAM)); fit(630, 30, std::string(presets()[cur].name) + (edited ? " (geändert)" : ""), 18, 280, rgb(INK), ALIGN_CENTER);
    hit(BTN, 480, 11, 300, 36, -1, [this] { std::vector<std::string> s; for (auto& p : presets()) s.push_back(p.name); open(300, TOP + 2, 210, 30, 3, s, cur, [this](int k) { load(k); }); });
    static const int mv[4] = {16, 8, 5, 4}; char b[40]; snprintf(b, 40, "%d / %d Stimmen", engine() ? eng->count() : 0, int(v[P_MONO] + .5f) ? 1 : mv[els() - 1]); txt(958, 30, b, 16, rgb(CREAM), ALIGN_RIGHT);
    txt(1012, 30, "Volume", 15, rgb(CREAM, .85f), ALIGN_CENTER); const float x = 1044, w = 130; box(x, 27, w, 5, 2, rgb(CREAM, .25f)); box(x, 27, w * v[P_VOL], 5, 2, rgb(RED)); box(x + w * v[P_VOL] - 6, 17, 12, 25, 3, rgb(CREAM)); hit(BAR, x - 6, 10, w + 12, 38, P_VOL);
  }
  void soundboard() {
    grad(0, TOP, W, 320, 0, rgb(0xf0cf97), rgb(0xd9ab62)); save(); scissor(0, TOP, W, 320);
    for (int i = 0; i < 64; i++) { const float y = TOP + i * 5.1f, q = std::sin(i * 1.7f) * 3; beginPath(); moveTo(0, y); bezierTo(W * .3f, y + q, W * .7f, y - q, W, y + q * .4f); strokeWidth(i % 4 ? .8f : 1.6f); strokeColor(rgb(0x9a6224, i % 4 ? .16f : .24f)); stroke(); }
    // rosette and hole
    disc(HX, HY, HR + 27, rgb(0x6b3a16, .35f)); disc(HX, HY, HR + 24, rgb(PETROL)); disc(HX, HY, HR + 20, rgb(CREAM));
    for (int i = 0; i < 72; i++) { const float a = i * float(M_PI) / 36; beginPath(); moveTo(HX + std::cos(a) * (HR + 6), HY + std::sin(a) * (HR + 6)); lineTo(HX + std::cos(a + .0436f) * (HR + 18), HY + std::sin(a + .0436f) * (HR + 18)); lineTo(HX + std::cos(a + .0873f) * (HR + 6), HY + std::sin(a + .0873f) * (HR + 6)); closePath(); fillColor(rgb(i % 2 ? PETROL : RED)); fill(); }
    disc(HX, HY, HR + 5, rgb(CREAM)); beginPath(); circle(HX, HY, HR + 2); fillPaint(radialGradient(HX - 20, HY - 30, 20, HR + 10, rgb(0x3a2016), rgb(0x0f0705))); fill();
    // neck
    const float ny = SY - 78, nh = 156, nx = 500; box(0, ny + 7, nx + 4, nh, 0, rgb(0x5a3010, .35f)); grad(0, ny, nx, nh, 0, rgb(0x3d271d), rgb(0x1d100c));
    for (int i = 0; i < 9; i++) { const float x = NUTX + (BRX - NUTX) * (1 - std::pow(2.f, -i / 12.f)) * .999f + (i ? 0 : 0); if (i) { box(x - 2, ny, 4, nh, 1, rgb(0xc9b28a)); box(x - 2, ny, 1.5f, nh, 0, rgb(0xfff4d6, .8f)); } if (i == 3 || i == 5 || i == 7) { const float x0 = NUTX + (BRX - NUTX) * (1 - std::pow(2.f, -(i - 1) / 12.f)); disc((x + x0) / 2, SY, 8, rgb(CREAM, .85f)); } }
    box(NUTX - 9, ny, 10, nh, 1, rgb(CREAM)); // nut
    box(BRX - 14, SY - 96 + 7, 54, 192, 8, rgb(0x5a3010, .4f)); grad(BRX - 14, SY - 96, 54, 192, 8, rgb(0x4a3024), rgb(0x1d100c)); box(BRX - 3, SY - 82, 7, 164, 2, rgb(CREAM));
    hit(STRUM, 0, TOP, W, 320, -1);
    // strings: A and B of each element
    float m = 0; for (int k = 0; k < NEL; k++) { live[k] = k < els() && engine() && eng->shape(k, shp[k], 120); if (live[k]) for (float x : shp[k]) m = std::max(m, std::fabs(x)); }
    gain += ((m > .002f ? 1 / std::max(m, .09f) : 1) - gain) * .15f; const float g = std::min(gain * m, 1.f) / std::max(m, 1e-4f);
    for (int pass = 0; pass < 2; pass++) for (int k = 0; k < NEL; k++) for (int q = 0; q < 2; q++) {
      const int s = k * 2 + q; const float y = SY - 66 + s * 18.86f, th = 1.3f + (7 - s) * .32f; const bool act = k < els(); disc(BRX + 24, y, 4.5f, rgb(CREAM));
      beginPath(); for (int i = 0; i < 120; i++) { const float x = NUTX + (BRX - NUTX) * i / 119, d = live[k] ? shp[k][q * 120 + i] * g * 19 : 0; i ? lineTo(x, y + d + (pass ? 0 : 5)) : moveTo(x, y + (pass ? 0 : 5)); } lineTo(BRX + 24, y + (pass ? 0 : 5)); lineJoin(ROUND);
      strokeWidth(pass ? th : th + 1); strokeColor(pass ? (act ? (s < 5 ? rgb(0xf2c76e) : rgb(0xfff8ea)) : rgb(0xb89a68, .8f)) : rgb(0x1c0c04, .35f)); stroke(); }
    // modulation ball
    const float r = HR - 24, bx = HX + (ctl(C_BALLX) * 2 - 1) * r * .92f, by = HY - (ctl(C_BALLY) * 2 - 1) * r * .92f; line(HX - r, by, HX + r, by, 1, rgb(CREAM, .3f)); line(bx, HY - r, bx, HY + r, 1, rgb(CREAM, .3f));
    disc(bx + 3, by + 7, 20, rgb(0, .5f)); beginPath(); circle(bx, by, 19); fillPaint(radialGradient(bx - 7, by - 8, 2, 26, rgb(0xff8a66), rgb(0x9c1c08))); fill(); disc(bx - 7, by - 8, 4, rgb(0xffffff, .6f));
    hit(PAD, HX - HR, HY - HR, 2 * HR, 2 * HR, C_BALLX);
    txt(914, TOP + 282, "Ball waagerecht: " + dst(C_BALLX, 0, v), 15, rgb(INK)); txt(914, TOP + 302, "Ball senkrecht: " + dst(C_BALLY, 0, v), 15, rgb(INK));
    txt(24, TOP + 22, "Über die Saiten streichen spielt einen Akkord", 15, rgb(INK, .8f)); restore();
  }
  void playBand() {
    const float y = 378; grad(0, y, W, KB - y, 0, rgb(PETROL), rgb(PETROL2)); const Color fg = rgb(CREAM);
    txt(28, y + 28, "Scenes", 22, fg, ALIGN_LEFT, true); const float x = 48, w = 360, sy = y + 128, t = v[P_SCENE];
    for (int s = 0; s < 3; s++) { const float cx = x + w * s / 2, d = std::fabs(t * 2 - s); button(cx - (s == 0 ? 20 : s == 1 ? 48 : 76), y + 50, 96, 36, "Scene " + std::to_string(s + 1), d < .02f, true, [this, s] { poke(P_SCENE, s / 2.f); });
      disc(cx, sy - 32, 5, rgb(d < .02f ? 0xff4a2a : d < .3f ? 0xffd24a : d < .7f ? 0x6fd28a : 0x0a2c30)); line(cx, sy - 14, cx, sy + 14, 1.5f, rgb(CREAM, .5f)); }
    box(x - 6, sy - 5, w + 12, 10, 5, rgb(0x04191c)); grad(x + w * t - 14, sy - 21, 28, 42, 5, rgb(0xfff6e2), rgb(0xd9c094)); box(x + w * t - 1.5f, sy - 15, 3, 30, 1, rgb(RED)); hit(SCENE, x - 20, sy - 24, w + 40, 48, P_SCENE);
    fontFaceId(reg); fontSize(16); textAlign(ALIGN_LEFT | ALIGN_TOP); textLineHeight(1.25f); fillColor(rgb(CREAM, .92f)); textBox(28, y + 174, 400, presets()[cur].hint, nullptr);
    txt(28, KB - 22, "Regler bewegen speichert sie in der nächstliegenden Scene.", 14, rgb(CREAM, .75f));
    static const int C[6] = {C_MOD1, C_MOD2, C_SL1, C_SL2, C_FOOT, C_BREATH};
    for (int i = 0; i < 6; i++) { const int c = C[i]; const float cx = 500 + i * 80, fy = y + 46, fh = 168, val = ctl(c), ky = fy + fh * (1 - val); txt(cx, y + 28, SRC_NAMES[c], 15, fg, ALIGN_CENTER, true);
      box(cx - 4, fy, 8, fh, 4, rgb(0x04191c)); if (c == C_MOD2) line(cx - 16, fy + fh / 2, cx + 16, fy + fh / 2, 1.5f, rgb(CREAM, .5f)); else box(cx - 4, ky, 8, fy + fh - ky, 4, rgb(BRASS));
      if (engine()) { const float l = float(eng->ctlNow(c)); if (std::fabs(l - val) > .02f) disc(cx + 24, fy + fh * (1 - l), 4, rgb(0xffd24a)); }
      disc(cx, ky + 4, 16, rgb(0, .25f)); grad(cx - 18, ky - 10, 36, 20, 4, rgb(0xfff6e2), rgb(0xd0b585)); box(cx - 14, ky - 1, 28, 2.5f, 1, rgb(RED)); hit(FADER, cx - 30, fy - 10, 60, fh + 20, c);
      fit(cx, fy + fh + 24, dst(c, 0, v), 14, 76, rgb(CREAM), ALIGN_CENTER); fit(cx, fy + fh + 42, dst(c, 1, v), 14, 76, rgb(CREAM, .75f), ALIGN_CENTER); }
    static const int Q[6] = {P_ATK, P_REL, P_PORTA, P_CUT, P_FXMIX, P_FXTIME}; txt(972, y + 28, "Quick Edit", 22, fg, ALIGN_LEFT, true); for (int i = 0; i < 6; i++) knob(1006 + i % 3 * 78, y + 52 + i / 3 * 104, 78, Q[i], true);
  }
  void editPage() {
    grad(0, TOP, W, 268, 0, rgb(0xf6dfb4), rgb(SPRUCE)); const float x0 = 24, tw10 = (W - 48) / 10;
    for (int k = 0; k < NEL; k++) { const bool on = k < els(); button(x0 + k * 116, TOP + 12, 108, 34, on ? "Element " + std::to_string(k + 1) : "+ Element " + std::to_string(k + 1), on && el == k, false, [this, k] { if (k >= els()) poke(P_ELS, float(k)); el = k; }); }
    if (els() > 1) button(500, TOP + 12, 170, 34, "Letztes Element aus", false, false, [this] { poke(P_ELS, v[P_ELS] - 1); el = std::min(el, els() - 1); });
    button(W - 24 - 190, TOP + 12, 190, 34, "Auf alle kopieren", false, false, [this] { for (int k = 0; k < els(); k++) if (k != el) for (int i = 0; i < E_COUNT; i++) poke(k * E_COUNT + i, v[el * E_COUNT + i]); });
    static const int O[19] = {E_DRV, E_MODE, E_RATE, E_HARD, E_NOISE, E_DRIVE, E_BODY, E_BAMT, E_WIDTH, E_LEVEL, E_TUNE, E_SPLIT, E_MIXB, E_CROSS, E_POS, E_DECAY, E_DAMP, E_STIFF, E_FB};
    for (int i = 0; i < 19; i++) { const int r = i / 10; const float w = r ? (W - 48) / 9 : tw10; knob(x0 + w * (i % 10 + .5f), TOP + 62 + r * 100, w, el * E_COUNT + O[i], false); }
    const float y2 = TOP + 268; grad(0, y2, W, 196, 0, rgb(EBONY2), rgb(EBONY));
    static const int G[2][12] = {{P_CUT, P_RES, P_SHAPE, P_KEY, P_ATK, P_DEC, P_SUS, P_REL, P_PORTA, P_MONO, P_VEL, P_LFO}, {P_LDEL, P_VIB, P_FX, P_FXMIX, P_FXTIME, P_FXDEP, P_EQ1, P_EQ2, P_EQ3, P_EQ4, -1, -1}};
    for (int i = 0; i < 12; i++) knob(x0 + 96 * (i + .5f), y2 + 8, 96, G[0][i], true); for (int i = 0; i < 10; i++) knob(x0 + 115.2f * (i + .5f), y2 + 102, 115, G[1][i], true);
    const float y3 = y2 + 196; grad(0, y3, W, KB - y3, 0, rgb(PETROL), rgb(PETROL2));
    for (int s = 0; s < NSRC; s++) { const float x = x0 + s / 4 * 390, y = y3 + 6 + s % 4 * 33.5f; txt(x, y + 16, SRC_NAMES[s], 15, rgb(CREAM), ALIGN_LEFT, true);
      for (int k = 0; k < 2; k++) { const int q = P_R + s * 4 + k * 2; const float bx = x + 82 + k * 148; box(bx, y + 2, 140, 28, 4, rgb(0x04191c)); const bool on = v[q] > .5f; fit(bx + (on ? 48 : 70), y + 17, fmtParam(q, v[q]), 14, on ? 86 : 130, rgb(CREAM, on ? 1 : .55f), ALIGN_CENTER); hit(MENU, bx, y + 2, on ? 94 : 140, 28, q);
        if (on) { box(bx + 97, y + 5, 40, 22, 3, rgb(CREAM, .16f)); const float a = v[q + 1]; box(a < 0 ? bx + 117 + a * 20 : bx + 117, y + 5, std::fabs(a) * 20, 22, 2, rgb(RED)); char b[12]; snprintf(b, 12, "%+.0f", a * 100); txt(bx + 117, y + 17, b, 13, rgb(0xffffff), ALIGN_CENTER); hit(KNOB, bx + 95, y + 2, 45, 28, q + 1); } } }
  }
  static bool black(int n) { const int k = n % 12; return k == 1 || k == 3 || k == 6 || k == 8 || k == 10; }
  void keyboard() {
    box(0, KB, W, H - KB, 0, rgb(0x140a07)); box(0, KB, W, 3, 0, rgb(RED)); const float kw = W / 45.f; int w = 0; hit(KEYS, 0, KB, W, H - KB, -1);
    for (int pass = 0; pass < 2; pass++) { w = 0; for (int n = 28; n <= 103; n++) { const bool b = black(n), on = engine() && eng->sounding(n); if (!b) { if (!pass) { grad(w * kw + .7f, KB + 5, kw - 1.4f, H - KB - 8, 3, rgb(on ? 0xffa084 : 0xf3e4c6), rgb(on ? 0xe2573a : 0xfffaf0)); if (n % 12 == 0) txt((w + .5f) * kw, H - 15, "C" + std::to_string(n / 12 - 1), 13, rgb(INK, .7f), ALIGN_CENTER); } w++; } else if (pass) { const float x = w * kw - kw * .31f; grad(x, KB + 3, kw * .62f, 56, 3, rgb(on ? RED : 0x0d0604), rgb(on ? 0xa02810 : 0x46302a)); } } }
  }
  int keyAt(float x, float y) const { const float kw = W / 45.f; int w = 0, r = -1; for (int n = 28; n <= 103; n++) if (!black(n)) { if (x >= w * kw && x < (w + 1) * kw) r = n; w++; } if (y < KB + 59) { w = 0; for (int n = 28; n <= 103; n++) if (!black(n)) w++; else if (std::fabs(x - w * kw) < kw * .31f) r = n; } return r; }
  void play(int n, float vel) { if (n == note) return; if (note >= 0) sendNote(0, uint8_t(note), 0); note = n; if (n >= 0) sendNote(0, uint8_t(n), uint8_t(20 + 107 * std::max(0.f, std::min(1.f, vel)))); }

  void open(float x, float y, float w, float rh, int cols, std::vector<std::string> items, int sel, std::function<void(int)> f) { menu.on = true; menu.w = w; menu.rowh = rh; menu.cols = cols; menu.items = std::move(items); menu.sel = sel; menu.pick = f; menu.rows = (int(menu.items.size()) + cols - 1) / cols; menu.x = std::max(6.f, std::min(x, W - w * cols - 16)); menu.y = std::max(TOP + 2, std::min(y, H - menu.rows * rh - 18)); }
  void drawMenu() {
    if (!menu.on) return; const float w = menu.w * menu.cols + 12, h = menu.rows * menu.rowh + 12; box(menu.x + 3, menu.y + 8, w, h, 8, rgb(0, .45f)); box(menu.x, menu.y, w, h, 8, rgb(CREAM));
    for (int i = 0; i < int(menu.items.size()); i++) { const float x = menu.x + 6 + i / menu.rows * menu.w, y = menu.y + 6 + i % menu.rows * menu.rowh; const bool hv = mx >= x && mx < x + menu.w && my >= y && my < y + menu.rowh, on = i == menu.sel; if (on || hv) box(x, y, menu.w, menu.rowh, 4, rgb(on ? RED : PETROL)); txt(x + 10, y + menu.rowh / 2 + 1, menu.items[i], 16, rgb(on || hv ? CREAM : INK)); }
  }
  void drawAll() { hits.clear(); checkName(); if (page) editPage(); else { soundboard(); playBand(); } keyboard(); top(); drawMenu(); }

  // ---- input
  void apply(const Hit& h, float x, float y, bool fine) {
    switch (h.k) {
      case KNOB: { const ParamDef& d = params()[h.p]; dv += (dy0 - y + (x - dx0)) / (fine ? 1400.f : 190.f) * (d.max - d.min); dx0 = x; dy0 = y; dv = std::max(d.min, std::min(d.max, dv)); set(h.p, dv); break; }
      case BAR: set(h.p, (x - h.x - 6) / (h.w - 12)); break;
      case SCENE: { float t = std::max(0.f, std::min(1.f, (x - h.x - 20) / (h.w - 40))); if (std::fabs(t - .5f) < .018f) t = .5f; set(h.p, t); break; }
      case FADER: { float t = std::max(0.f, std::min(1.f, 1 - (y - h.y - 10) / (h.h - 20))); if (h.p == C_MOD2 && std::fabs(t - .5f) < .03f) t = .5f; setCtl(h.p, t); break; }
      case PAD: { const float r = (HR - 24) * .92f; setCtl(C_BALLX, std::max(0.f, std::min(1.f, (x - HX) / r * .5f + .5f))); setCtl(C_BALLY, std::max(0.f, std::min(1.f, (HY - y) / r * .5f + .5f))); break; }
      case KEYS: play(y > KB - 30 ? keyAt(x, std::max(y, KB + 1.f)) : -1, (y - KB) / (H - KB)); break;
      case STRUM: { const int s = int((y - (SY - 75.4f)) / 18.86f); if (y > SY - 76 && y < SY + 76 && s != lastString) { static const int ch[8] = {40, 47, 52, 56, 59, 64, 68, 71}; lastString = s; note = -1; if (s >= 0 && s < 8) { sendNote(0, uint8_t(ch[s]), 90); strummed.push_back({ch[s], 50}); } } break; }
      default: break;
    }
  }
  struct Ring { int n, t; }; std::vector<Ring> strummed;
  void gesture(const Hit& h, bool on) { if (h.k == KNOB || h.k == BAR || h.k == SCENE) editParameter(uint32_t(h.p), on); else if (h.k == FADER || h.k == PAD) for (int c = h.p; c <= h.p + (h.k == PAD); c++) for (int s = 0; s < 3; s++) editParameter(uint32_t(P_S + c * 3 + s), on); }
  float scale() const { return std::min(getWidth() / W, getHeight() / H); }
  const Hit* find(float x, float y) const { for (int i = int(hits.size()) - 1; i >= 0; i--) { const Hit& h = hits[i]; if (x >= h.x && x < h.x + h.w && y >= h.y && y < h.y + h.h && !(h.k == PAD && std::hypot(x - HX, y - HY) > HR)) return &h; } return nullptr; }
public:
  SaitenwerkUI() : UI(DISTRHO_UI_DEFAULT_WIDTH, DISTRHO_UI_DEFAULT_HEIGHT) {
    for (int i = 0; i < P_COUNT; i++) v[i] = presetValue(0, i);
    reg = createFontFromMemory("r", fontReg, sizeof fontReg, false); bold = createFontFromMemory("b", fontBold, sizeof fontBold, false);
    const double sf = getScaleFactor(); if (d_isNotEqual(sf, 1.0)) setSize(uint(W * sf), uint(H * sf)); setGeometryConstraints(uint(W * .6), uint(H * .6), true);
  }
  ~SaitenwerkUI() override { }
protected:
  void parameterChanged(uint32_t i, float x) override { if (i < P_COUNT) { v[i] = x; dirtyName = true; if (i == P_ELS) el = std::min(el, els() - 1); } }
  void programLoaded(uint32_t k) override { cur = int(k); for (int i = 0; i < P_COUNT; i++) v[i] = presetValue(cur, i); el = 0; dirtyName = true; }
  void uiIdle() override { for (size_t i = 0; i < strummed.size();) if (--strummed[i].t <= 0) { sendNote(0, uint8_t(strummed[i].n), 0); strummed.erase(strummed.begin() + i); } else i++; repaint(); }
  void onNanoDisplay() override { const float s = scale(); beginPath(); rect(0, 0, getWidth(), getHeight()); fillColor(rgb(EBONY)); fill(); save(); Graphics_scale(s); drawAll(); restore(); }
  void Graphics_scale(float s) { NanoVG::scale(s, s); }
  bool onMouse(const MouseEvent& ev) override {
    const float s = scale(), x = float(ev.pos.getX()) / s, y = float(ev.pos.getY()) / s; mx = x; my = y; if (ev.button != 1) return false;
    if (!ev.press) { if (dragging) { if (drag.k == KEYS) play(-1, 0); else gesture(drag, false); dragging = false; } return true; }
    if (menu.on) { const float rx = x - menu.x - 6, ry = y - menu.y - 6; menu.on = false; if (rx >= 0 && ry >= 0 && rx < menu.w * menu.cols && ry < menu.rows * menu.rowh) { const int i = int(rx / menu.w) * menu.rows + int(ry / menu.rowh); if (i < int(menu.items.size())) { auto f = menu.pick; f(i); } } return true; }
    const Hit* q = find(x, y); if (!q) return false; const Hit h = *q; const double now = ev.time; const bool dbl = (now - lastClick) < 350 && now > lastClick && std::fabs(x - lcx) < 5 && std::fabs(y - lcy) < 5; lastClick = now; lcx = x; lcy = y;
    if (h.k == BTN) { h.f(); return true; }
    if (h.k == MENU) { const ParamDef& d = params()[h.p]; const int p = h.p; open(h.x, h.y + h.h + 2, 156, 28, d.nopts > 12 ? 2 : 1, std::vector<std::string>(d.opts, d.opts + d.nopts), int(v[p] + .5f), [this, p](int i) { poke(p, float(i)); }); return true; }
    if (dbl && (h.k == KNOB || h.k == BAR)) { poke(h.p, presetValue(cur, h.p)); return true; }
    drag = h; dragging = true; dx0 = x; dy0 = y; dv = h.p >= 0 ? v[h.p] : 0; lastString = -1; gesture(h, true); apply(h, x, y, ev.mod & kModifierShift); return true;
  }
  bool onMotion(const MotionEvent& ev) override { const float s = scale(); mx = float(ev.pos.getX()) / s; my = float(ev.pos.getY()) / s; if (dragging) apply(drag, mx, my, ev.mod & kModifierShift); return dragging; }
  bool onScroll(const ScrollEvent& ev) override { const float s = scale(); if (menu.on) return true; const Hit* h = find(float(ev.pos.getX()) / s, float(ev.pos.getY()) / s); if (!h) return false; const float d = ev.delta.getY() > 0 ? 1.f : -1.f;
    if (h->k == KNOB || h->k == BAR || h->k == SCENE) { const ParamDef& p = params()[h->p]; poke(h->p, v[h->p] + d * (p.fmt == HT ? 1.f : (p.max - p.min) * (ev.mod & kModifierShift ? .004f : .02f))); } else if (h->k == MENU) poke(h->p, v[h->p] - d); else if (h->k == FADER) setCtl(h->p, std::max(0.f, std::min(1.f, ctl(h->p) + d * .03f))); return true; }
  DISTRHO_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SaitenwerkUI)
};
UI* createUI() { return new SaitenwerkUI(); }
END_NAMESPACE_DISTRHO
