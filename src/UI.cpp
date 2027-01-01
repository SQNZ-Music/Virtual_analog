// Saitenwerk editor: a field of light drawn from the computed string shapes
#include "DistrhoUI.hpp"
#include "Plugin.hpp"
#include "Font.hpp"
#include <functional>
#include <string>
#include <vector>
START_NAMESPACE_DISTRHO
static const float W = 1200, H = 760, TOP = 58, KB = 664;
static const float HX = 1014, HY = 226, HR = 130;                 // modulation orb
static const float SX = 470, SB = 352, ST = 128;                  // wave field: centre, front and back line
static const int ROWS = 18, PTS = 60;
static Color rgb(uint32_t c, float a = 1) { return Color(int(c >> 16 & 255), int(c >> 8 & 255), int(c & 255), a); }
static uint32_t mixc(uint32_t a, uint32_t b, float t) { uint32_t r = 0; for (int s = 0; s <= 16; s += 8) r |= uint32_t((a >> s & 255) * (1 - t) + (b >> s & 255) * t) << s; return r; }
static const uint32_t TXT = 0xeeedff, DIM = 0xa4a2c4, BG0 = 0x0e0d18, BG1 = 0x06060b, GLASS0 = 0x1b1a2b, GLASS1 = 0x12111d, WELL = 0x08080f;
static const uint32_t SCN[3] = {0x3fb6ff, 0x9d7bff, 0xff5a96};      // scene colours, blended while morphing
static const uint32_t ELC[NEL] = {0x54f0dc, 0x9d7bff, 0xff7a6b, 0xd6f95a, 0x4da3ff, 0xffb84d, 0xff6bd0, 0x6dff9a};

class SaitenwerkUI : public UI {
  enum Kind { KNOB, MENU, FADER, PAD, SCENE, BAR, BTN, KEYS, STRUM };
  struct Hit { Kind k; float x, y, w, h; int p; std::function<void()> f; };
  struct Menu { bool on = false; float x, y, w, rowh; int rows, cols; std::vector<std::string> items; int sel; std::function<void(int)> pick; } menu;
  float v[P_COUNT]; std::vector<Hit> hits; Hit drag; bool dragging = false; float dx0 = 0, dy0 = 0, dv = 0, mx = 0, my = 0; int page = 0, last = 0, cat = 0, el = 0, cur = 0, note = -1, lastString = -1, oct = 0, hover = -1; double lastClick = 0; float lcx = 0, lcy = 0;
  float ref = .05f, lvl = 0, shp[240], hist[ROWS + 1][NEL * 2][PTS] = {}; double clock = 0; int frame = 0; uint32_t acc = SCN[1]; FontId reg, bold; Engine* eng = nullptr; bool dirtyName = true, edited = false; int idle = 0; uint32_t rng = 7;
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
  void glow(float w, uint32_t c, float a = 1) { strokeWidth(w * 5); strokeColor(rgb(c, .07f * a)); stroke(); strokeWidth(w * 2.6f); strokeColor(rgb(c, .16f * a)); stroke(); strokeWidth(w); strokeColor(rgb(c, a)); stroke(); }
  void halo(float x, float y, float r, uint32_t c, float a) { beginPath(); circle(x, y, r); fillPaint(radialGradient(x, y, 0, r, rgb(c, a), rgb(c, 0))); fill(); }
  void panel(float x, float y, float w, float h, const char* title = nullptr, uint32_t c = TXT) {
    beginPath(); roundedRect(x + .5f, y + .5f, w - 1, h - 1, 12); fillPaint(linearGradient(0, y, 0, y + h, rgb(GLASS0, .92f), rgb(GLASS1, .92f))); fill(); strokeWidth(1); strokePaint(linearGradient(0, y, 0, y + h, rgb(0xffffff, .16f), rgb(0xffffff, .03f))); stroke();
    if (title) txt(x + 16, y + 19, title, 16, rgb(c), ALIGN_LEFT, true);
  }
  bool over(float x, float y, float w, float h) const { return !menu.on && mx >= x && mx < x + w && my >= y && my < y + h; }
  void button(float x, float y, float w, float h, const std::string& s, bool on, uint32_t c, std::function<void()> f) {
    const float r = h / 2; beginPath(); roundedRect(x + 1, y + 1, w - 2, h - 2, r - 1);
    if (on) { fillColor(rgb(c, .2f)); fill(); glow(1.3f, c); } else { fillColor(rgb(0xffffff, over(x, y, w, h) ? .12f : .05f)); fill(); strokeWidth(1); strokeColor(rgb(0xffffff, .16f)); stroke(); }
    fit(x + w / 2, y + h / 2 + 1, s, 15, w - 16, rgb(on ? 0xffffff : TXT, on ? 1 : .85f), ALIGN_CENTER); hit(BTN, x, y, w, h, -1, f);
  }
  void knob(float cx, float y, float w, int p, uint32_t c) {
    const ParamDef& d = params()[p]; const float r = 23, cy = y + 43; fit(cx, y + 6, d.label, 14, w - 6, rgb(DIM), ALIGN_CENTER);
    if (d.fmt == LIST) { const float bw = std::min(w - 10, 124.f); beginPath(); roundedRect(cx - bw / 2, cy - 16, bw, 32, 9); fillColor(rgb(over(cx - bw / 2, cy - 16, bw, 32) ? 0x232238 : WELL)); fill(); strokeWidth(1.2f); strokeColor(rgb(c, .55f)); stroke(); fit(cx - 5, cy + 1, fmtParam(p, v[p]), 14.5f, bw - 28, rgb(TXT), ALIGN_CENTER);
      beginPath(); moveTo(cx + bw / 2 - 16, cy - 2); lineTo(cx + bw / 2 - 12, cy + 3); lineTo(cx + bw / 2 - 8, cy - 2); strokeWidth(1.5f); strokeColor(rgb(c)); stroke(); hit(MENU, cx - bw / 2, cy - 16, bw, 32, p); return; }
    const float n = (v[p] - d.min) / (d.max - d.min), a0 = float(M_PI) * .75f, a1 = float(M_PI) * 2.25f, a = a0 + (a1 - a0) * n, z = d.min < 0 ? (a0 + a1) / 2 : a0; const bool hot = (dragging && drag.k == KNOB && drag.p == p) || over(cx - w / 2, y + 12, w, 74);
    beginPath(); circle(cx, cy, r - 6); fillPaint(linearGradient(0, cy - r, 0, cy + r, rgb(hot ? 0x3a3858 : 0x2b2a42), rgb(0x100f1a))); fill(); strokeWidth(1); strokeColor(rgb(0xffffff, .12f)); stroke();
    lineCap(ROUND); beginPath(); arc(cx, cy, r, a0, a1, CW); strokeWidth(3); strokeColor(rgb(0xffffff, .1f)); stroke(); if (std::fabs(a - z) > .02f) { beginPath(); arc(cx, cy, r, std::min(a, z), std::max(a, z), CW); glow(3, c); }
    const float px = cx + std::cos(a) * r, py = cy + std::sin(a) * r; halo(px, py, 11, c, .55f); disc(px, py, 3.4f, rgb(0xffffff));
    fit(cx, y + 82, fmtParam(p, v[p]), 14.5f, w - 4, rgb(TXT), ALIGN_CENTER); hit(KNOB, cx - w / 2, y + 12, w, 78, p);
  }
  template <int N> void group(float x, float y, float w, const char* t, const int (&ps)[N], int off, uint32_t c) { panel(x, y, w, 128, t, c); const float cw = (w - 12) / N; for (int i = 0; i < N; i++) knob(x + 6 + cw * (i + .5f), y + 34, cw, ps[i] + off, c); }

  // ---- parts
  void back() {
    beginPath(); rect(0, 0, W, H); fillPaint(linearGradient(0, 0, 0, H, rgb(BG0), rgb(BG1))); fill();
    beginPath(); rect(0, 0, W, H); fillPaint(radialGradient(SX, 300, 20, 620, rgb(acc, .15f + .12f * lvl), rgb(acc, 0))); fill(); beginPath(); rect(0, 0, W, H); fillPaint(radialGradient(HX + 60, 120, 20, 460, rgb(ELC[0], .09f), rgb(ELC[0], 0))); fill();
  }
  void top() {
    static const char* const PG[3] = {"Spielen", "Klang", "Modulation"}; line(0, TOP - .5f, W, TOP - .5f, 1, rgb(0xffffff, .09f));
    for (int i = 0; i < 5; i++) { const float h = 7 + 9 * std::fabs(std::sin(float(clock) * 1.6f + i * .9f)) * (.35f + lvl); beginPath(); moveTo(28 + i * 6, 29 - h); lineTo(28 + i * 6, 29 + h); lineCap(ROUND); glow(2.4f, acc); } txt(68, 30, "Saitenwerk", 25, rgb(TXT), ALIGN_LEFT, true);
    for (int i = 0; i < 3; i++) button(226 + i * 106, 12, 100, 34, PG[i], page == i, acc, [this, i] { page = i; });
    const int n = int(presets().size()); const float x = 560, w = 290; beginPath(); roundedRect(x + 1, 13, w - 2, 32, 16); fillColor(rgb(over(x, 12, w, 34) ? 0x232238 : WELL)); fill(); strokeWidth(1); strokeColor(rgb(acc, .6f)); stroke(); fit(x + w / 2, 30, std::string(presets()[cur].name) + (edited ? " *" : ""), 17, w - 84, rgb(0xffffff), ALIGN_CENTER);
    hit(BTN, x, 12, w, 34, -1, [this] { if (page == 3) page = last; else { last = page; page = 3; cat = presets()[cur].cat; } });
    for (int q = -1; q <= 1; q += 2) { const float cx = q < 0 ? x + 20 : x + w - 20; beginPath(); moveTo(cx - q * 3, 23); lineTo(cx + q * 3, 29); lineTo(cx - q * 3, 35); strokeWidth(2); strokeColor(rgb(over(cx - 20, 12, 40, 34) ? 0xffffff : DIM)); stroke(); hit(BTN, cx - 20, 12, 40, 34, -1, [this, n, q] { load((cur + n + q) % n); cat = presets()[cur].cat; }); }
    const int act = engine() ? eng->count() : 0, mxv = int(v[P_MONO] + .5f) ? 1 : engine() ? eng->maxVoices() : 16; for (int i = 0; i < mxv; i++) box(880 + i * 7, 17, 4, 11, 2, i < act ? rgb(acc) : rgb(0xffffff, .14f)); char b[40]; snprintf(b, 40, "%d / %d Stimmen", act, mxv); txt(880, 39, b, 13, rgb(DIM));
    txt(1010, 30, "Volume", 14, rgb(DIM)); const float vx = 1078, vw = 96, t = v[P_VOL]; box(vx, 27, vw, 4, 2, rgb(0xffffff, .13f)); beginPath(); moveTo(vx, 29); lineTo(vx + vw * t, 29); glow(3, acc); halo(vx + vw * t, 29, 15, acc, .6f); disc(vx + vw * t, 29, 6, rgb(0xffffff)); hit(BAR, vx - 6, 12, vw + 12, 34, P_VOL);
  }
  // One sample of all strings per picture; older ones drift into the distance
  void capture() {
    clock += 1 / 60.; float m = 0, cur_[NEL * 2][PTS] = {}; for (int k = 0; k < els(); k++) if (engine() && eng->shape(k, shp, 120)) for (int q = 0; q < 2; q++) for (int i = 0; i < PTS; i++) { float x = 0, ws = 0; for (int j = -7; j <= 7; j++) { const int a = i * 2 + j; if (a < 0 || a > 119) continue; const float g = std::exp(-j * j / 18.f); x += g * shp[q * 120 + a]; ws += g; } const float u = i / float(PTS - 1); x = x / ws * std::min(1.f, 9 * u * (1 - u)); cur_[k * 2 + q][i] = x; m = std::max(m, std::fabs(x)); }
    ref = std::max(std::max(ref * .996f, m), .05f); lvl += (std::min(1.f, m / ref) - lvl) * (m / ref > lvl ? .4f : .05f);
    if (frame++ % 4 == 0) std::memmove(hist[1], hist[0], sizeof hist[0] * ROWS);
    for (int s = 0; s < NEL * 2; s++) for (int i = 0; i < PTS; i++) { const float u = i / float(PTS - 1), env = std::sin(float(M_PI) * u), idle = .1f * env * std::sin(u * (5 + s * 1.3f) + float(clock) * (.8f + .17f * s) + s * 1.1f) * (1 - lvl); hist[0][s][i] = cur_[s][i] / ref + idle; }
  }
  void curve(const float* h, float x0, float dx, float y, float amp, bool start = true) { float px = x0, py = y - h[0] * amp; if (start) moveTo(px, py); for (int i = 1; i < PTS; i++) { const float x = x0 + dx * i, yy = y - h[i] * amp; quadTo(px, py, (px + x) / 2, (py + yy) / 2); px = x; py = yy; } lineTo(px, py); }
  void stage() {
    save(); scissor(0, TOP, 872, 340); const float ph = (frame % 4) / 4.f; lineJoin(ROUND); lineCap(ROUND); hit(STRUM, 0, TOP, 872, 340, -1);
    for (int r = ROWS; r >= 0; r--) { const float z = r ? std::min(1.f, (r - 1 + ph) / ROWS) : 0, p = 1 / (1 + 1.5f * z), y = ST + 18 + (SB - 86 - ST) * (p - .4f) / .6f, hw = 400 * p, amp = 84 * p, al = r ? .5f * (1 - z) * (1 - z) + .025f : 1;
      for (int s = 0; s < els() * 2; s++) { if (r && els() > 3 && ((s & 1) || r > 12)) continue; const uint32_t c = s & 1 ? mixc(ELC[s / 2], acc, .85f) : ELC[s / 2]; const float x0 = SX - 20 - hw, dx = 2 * hw / (PTS - 1);
        if (!(s & 1) && r < (els() > 3 ? 2 : 7)) { beginPath(); curve(hist[r][s], x0, dx, y, amp); for (int i = PTS - 1; i >= 0; i--) lineTo(x0 + dx * i, y - hist[r][s + 1][i] * amp); closePath(); fillPaint(linearGradient(x0, 0, x0 + 2 * hw, 0, rgb(ELC[s / 2], .2f * (1 - z * 2)), rgb(acc, .26f * (1 - z * 2)))); fill(); }
        beginPath(); curve(hist[r][s], x0, dx, y, amp);
        if (r) { strokeWidth(1.5f * p + .3f); strokeColor(rgb(c, al)); stroke(); } else glow(s & 1 ? 1.8f : 2.6f, c); } 
      if (!r) for (int q = -1; q <= 1; q += 2) { halo(SX - 20 + q * hw, y, 16, acc, .7f); disc(SX - 20 + q * hw, y, 3.5f, rgb(0xffffff)); } }
    fit(32, TOP + 32, presets()[cur].name, 34, 560, rgb(0xffffff), ALIGN_LEFT); txt(32, TOP + 326, "Über das Feld wischen spielt einen Akkord", 14, rgb(DIM)); restore();
    // modulation orb
    const float bx = ctl(C_BALLX) * 2 - 1, by = ctl(C_BALLY) * 2 - 1, r = (HR - 24) * .92f, px = HX + bx * r, py = HY - by * r, ang = std::atan2(py - HY, px - HX), dist = std::min(1.f, std::hypot(bx, by));
    beginPath(); circle(HX, HY, HR); fillPaint(radialGradient(px, py, 4, HR * 1.5f, rgb(acc, .34f), rgb(WELL, .85f))); fill();
    for (int i = 0; i < 90; i++) { const float a = i * float(M_PI) / 45, d = std::cos(a - ang), q = std::max(0.f, d) * std::max(0.f, d) * dist, l = 5 + 7 * q * q; beginPath(); moveTo(HX + std::cos(a) * (HR + 5), HY + std::sin(a) * (HR + 5)); lineTo(HX + std::cos(a) * (HR + 5 + l), HY + std::sin(a) * (HR + 5 + l)); strokeWidth(1.6f); strokeColor(rgb(q > .3f ? acc : 0xffffff, .16f + .84f * q * q)); stroke(); }
    beginPath(); circle(HX, HY, HR); glow(1.3f, acc, .8f); for (int i = 1; i < 4; i++) { beginPath(); circle(HX + (px - HX) * (1 - i / 4.f) * .9f, HY + (py - HY) * (1 - i / 4.f) * .9f, HR * i / 4.f * .98f + 2); strokeWidth(1); strokeColor(rgb(0xffffff, .2f - .035f * i)); stroke(); }
    halo(px, py, 62 + 14 * lvl, acc, .6f); halo(px, py, 26, 0xffffff, .85f); disc(px, py, 9, rgb(0xffffff)); hit(PAD, HX - HR, HY - HR, 2 * HR, 2 * HR, C_BALLX);
    txt(HX - 8, 388, dst(C_BALLX, 0, v), 14, rgb(TXT), ALIGN_RIGHT); txt(HX + 8, 388, dst(C_BALLY, 0, v), 14, rgb(DIM)); 
  }
  void playBand() {
    const float y = 408, h = 246; panel(20, y, 400, h, "Scenes"); const float x = 56, w = 328, sy = y + 104, t = v[P_SCENE];
    for (int s = 0; s < 3; s++) { const float cx = x + w * s / 2, d = std::fabs(t * 2 - s); button(cx - (s == 0 ? 20 : s == 1 ? 46 : 72), y + 38, 92, 32, "Scene " + std::to_string(s + 1), d < .02f, SCN[s], [this, s] { poke(P_SCENE, s / 2.f); }); }
    beginPath(); moveTo(x, sy); lineTo(x + w, sy); strokeWidth(12); strokePaint(linearGradient(x, 0, x + w / 2, 0, rgb(SCN[0], .22f), rgb(SCN[1], .22f))); lineCap(ROUND); stroke();
    for (int s = 0; s < 2; s++) { beginPath(); moveTo(x + w * s / 2, sy); lineTo(x + w * (s + 1) / 2, sy); strokeWidth(4); strokePaint(linearGradient(x + w * s / 2, 0, x + w * (s + 1) / 2, 0, rgb(SCN[s]), rgb(SCN[s + 1]))); stroke(); } for (int s = 0; s < 3; s++) { disc(x + w * s / 2, sy, 7, rgb(BG1)); disc(x + w * s / 2, sy, 4.5f, rgb(SCN[s])); }
    halo(x + w * t, sy, 34, acc, .75f); disc(x + w * t, sy, 13, rgb(0xffffff)); disc(x + w * t, sy, 7, rgb(acc)); hit(SCENE, x - 20, sy - 24, w + 40, 48, P_SCENE);
    fontFaceId(reg); fontSize(15); textAlign(ALIGN_LEFT | ALIGN_TOP); textLineHeight(1.25f); fillColor(rgb(TXT, .9f)); textBox(36, y + 138, 368, presets()[cur].hint, nullptr); txt(36, y + h - 18, "Regler speichern in der nächsten Scene", 13, rgb(DIM));
    panel(430, y, 480, h); static const int C[6] = {C_MOD1, C_MOD2, C_SL1, C_SL2, C_FOOT, C_BREATH};
    for (int i = 0; i < 6; i++) { const int c = C[i]; const float cx = 470 + i * 80, fy = y + 44, fh = 138, val = ctl(c), ky = fy + fh * (1 - val), z = c == C_MOD2 ? fy + fh / 2 : fy + fh; txt(cx, y + 20, SRC_NAMES[c], 15, rgb(TXT), ALIGN_CENTER, true);
      box(cx - 15, fy - 8, 30, fh + 16, 15, rgb(WELL)); for (int k = 0; k < 12; k++) { const float ty = fy + fh * k / 11, on = (ty - ky) * (ty - z) <= 0; box(cx - 6, ty - 1.5f, 12, 3, 1.5f, on ? rgb(acc) : rgb(0xffffff, .1f)); }
      if (engine()) { const float l = float(eng->ctlNow(c)); if (std::fabs(l - val) > .02f) disc(cx + 22, fy + fh * (1 - l), 3.5f, rgb(ELC[0])); }
      halo(cx, ky, 24, acc, .7f); box(cx - 13, ky - 5, 26, 10, 5, rgb(0xffffff)); hit(FADER, cx - 30, fy - 10, 60, fh + 20, c); fit(cx, y + h - 42, dst(c, 0, v), 14, 76, rgb(TXT), ALIGN_CENTER); fit(cx, y + h - 22, dst(c, 1, v), 13, 76, rgb(DIM), ALIGN_CENTER); }
    panel(920, y, 260, h); static const int Q[6] = {P_ATK, P_REL, P_PORTA, P_CUT, P_FXMIX, P_FXTIME}; for (int i = 0; i < 6; i++) knob(968 + i % 3 * 82, y + 16 + i / 3 * 114, 80, Q[i], acc);
  }
  void soundPage() {
    for (int k = 0; k < NEL; k++) { const bool on = k < els(); button(20 + k * 100, TOP + 11, 94, 34, on ? "Element " + std::to_string(k + 1) : "+ " + std::to_string(k + 1), on && el == k, ELC[k], [this, k] { if (k >= els()) poke(P_ELS, float(k)); el = k; }); }
    if (els() > 1) button(836, TOP + 11, 168, 34, "Letztes Element aus", false, acc, [this] { poke(P_ELS, v[P_ELS] - 1); el = std::min(el, els() - 1); });
    button(W - 180, TOP + 11, 160, 34, "Auf alle kopieren", false, acc, [this] { for (int k = 0; k < els(); k++) if (k != el) for (int i = 0; i < E_COUNT; i++) poke(elp(k) + i, v[elp(el) + i]); });
    static const int A[5] = {E_DRV, E_MODE, E_RATE, E_HARD, E_NOISE}, B[5] = {E_DRIVE, E_BODY, E_BAMT, E_WIDTH, E_LEVEL}, C[5] = {E_TUNE, E_SPLIT, E_MIXB, E_CROSS, E_POS}, D[4] = {E_DECAY, E_DAMP, E_STIFF, E_FB};
    static const int F[4] = {P_CUT, P_RES, P_SHAPE, P_KEY}, G[4] = {P_ATK, P_DEC, P_SUS, P_REL}, S[4] = {P_PORTA, P_MONO, P_POLY, P_VEL}, L[3] = {P_LFO, P_LDEL, P_VIB}, X[4] = {P_FX, P_FXMIX, P_FXTIME, P_FXDEP}, Q[4] = {P_EQ1, P_EQ2, P_EQ3, P_EQ4};
    const int o = elp(el); const uint32_t c = ELC[el]; const float y = TOP + 54, s = 137; group(20, y, 575, "Anregung", A, o, c); group(605, y, 575, "Ausgang", B, o, c); group(20, y + s, 575, "Saiten", C, o, c); group(605, y + s, 575, "Schwingung", D, o, c);
    group(20, y + 2 * s, 362, "Filter", F, 0, acc); group(392, y + 2 * s, 362, "Hüllkurve", G, 0, acc); group(764, y + 2 * s, 416, "Spiel", S, 0, acc); group(20, y + 3 * s, 300, "LFO", L, 0, acc); group(330, y + 3 * s, 440, "Raum", X, 0, acc); group(780, y + 3 * s, 400, "Equalizer", Q, 0, acc);
  }
  void browser() {
    int cnt[NCAT] = {}; for (auto& p : presets()) cnt[p.cat]++; panel(20, TOP + 10, 286, 586);
    for (int c = 0; c < NCAT; c++) { const float y = TOP + 20 + c * 43.5f; const bool on = c == cat, hv = over(28, y, 270, 40); if (on || hv) { beginPath(); roundedRect(29, y + 1, 268, 38, 10); fillColor(on ? rgb(acc, .24f) : rgb(0xffffff, .07f)); fill(); if (on) glow(1.2f, acc); }
      txt(44, y + 21, CATS[c], 16, rgb(on ? 0xffffff : TXT), ALIGN_LEFT, on); txt(284, y + 21, std::to_string(cnt[c]), 14, rgb(DIM), ALIGN_RIGHT); hit(BTN, 28, y, 270, 42, -1, [this, c] { cat = c; }); }
    panel(316, TOP + 10, 864, 586); txt(336, TOP + 36, CATS[cat], 24, rgb(0xffffff), ALIGN_LEFT, true);
    button(1040, TOP + 20, 124, 32, "Zufall", false, acc, [this] { rng = rng * 1664525u + 1013904223u + uint32_t(frame); load(int((rng >> 8) % presets().size())); cat = presets()[cur].cat; });
    int i = 0; for (int p = 0; p < int(presets().size()); p++) { if (presets()[p].cat != cat) continue; const float x = 328 + i / 12 * 211.f, y = TOP + 66 + i % 12 * 38.5f; i++; const bool on = p == cur, hv = over(x, y, 205, 36);
      beginPath(); roundedRect(x + 1, y + 1, 203, 34, 9); fillColor(on ? rgb(acc, .3f) : rgb(0xffffff, hv ? .12f : .04f)); fill(); if (on) glow(1.3f, acc); fit(x + 14, y + 19, presets()[p].name, 15.5f, 180, rgb(on || hv ? 0xffffff : TXT, on || hv ? 1 : .92f), ALIGN_LEFT); hit(BTN, x, y, 205, 38, -1, [this, p] { load(p); }); }
    line(332, TOP + 536, 1164, TOP + 536, 1, rgb(0xffffff, .1f)); txt(336, TOP + 560, presets()[cur].name, 17, rgb(0xffffff), ALIGN_LEFT, true); fit(336, TOP + 582, presets()[cur].hint, 15, 820, rgb(DIM), ALIGN_LEFT);
  }
  void modPage() {
    for (int s = 0; s < NSRC; s++) { const float w = 380, h = 143, x = 20 + s / 4 * 390.f, y = TOP + 9 + s % 4 * 149.5f; panel(x, y, w, h, SRC_NAMES[s]);
      if (s < NCTL) for (int k = 0; k < 3; k++) { const int q = P_S + s * 3 + k; const float bx = x + 138 + k * 78, bw = 70; box(bx, y + 11, bw, 16, 8, rgb(WELL)); if (v[q] > .01f) box(bx, y + 11, std::max(16.f, bw * v[q]), 16, 8, rgb(SCN[k], .85f)); hit(BAR, bx - 6, y + 6, bw + 12, 26, q); txt(bx + bw / 2, y + 36, "Scene " + std::to_string(k + 1), 13, rgb(DIM), ALIGN_CENTER); }
      for (int k = 0; k < 2; k++) { const int q = P_R + s * 4 + k * 2; const float by = y + 52 + k * 43; const bool on = v[q] > .5f; beginPath(); roundedRect(x + 14, by, 168, 34, 9); fillColor(rgb(over(x + 14, by, 168, 34) ? 0x232238 : WELL)); fill(); strokeWidth(1); strokeColor(rgb(on ? acc : 0xffffff, on ? .7f : .12f)); stroke(); fit(x + 98, by + 18, fmtParam(q, v[q]), 15, 150, rgb(on ? TXT : DIM), ALIGN_CENTER); hit(MENU, x + 14, by, 168, 34, q);
        const float ax = x + 196, aw = 120, a = v[q + 1], cx = ax + aw / 2; box(ax, by + 15, aw, 4, 2, rgb(0xffffff, .12f)); if (on) { if (std::fabs(a) > .01f) { beginPath(); moveTo(cx, by + 17); lineTo(cx + a * aw / 2, by + 17); lineCap(ROUND); glow(3, acc); } halo(cx + a * aw / 2, by + 17, 14, acc, .6f); disc(cx + a * aw / 2, by + 17, 6, rgb(0xffffff)); hit(BAR, ax - 6, by, aw + 12, 34, q + 1); } char b[12]; snprintf(b, 12, "%+.0f", a * 100); txt(x + w - 14, by + 18, on ? b : "", 15, rgb(TXT), ALIGN_RIGHT); } }
  }
  static bool black(int n) { const int k = n % 12; return k == 1 || k == 3 || k == 6 || k == 8 || k == 10; }
  void keyboard() {
    box(0, KB, W, H - KB, 0, rgb(0x040408)); beginPath(); moveTo(0, KB + .5f); lineTo(W, KB + .5f); glow(1.4f, acc); const float kw = W / 45.f; int w = 0; hit(KEYS, 0, KB, W, H - KB, -1);
    for (int pass = 0; pass < 2; pass++) { w = 0; for (int n = 28; n <= 103; n++) { const bool b = black(n), on = engine() && eng->sounding(n); if (!b) { if (!pass) { const float x = w * kw + 1; if (on) grad(x, KB + 5, kw - 2, H - KB - 9, 4, rgb(acc, .35f), rgb(acc)); else grad(x, KB + 5, kw - 2, H - KB - 9, 4, rgb(0x4a4968), rgb(0xa9a8cb)); if (n % 12 == 0) txt((w + .5f) * kw, H - 15, "C" + std::to_string(n / 12 - 1), 13, rgb(0x0c0b16), ALIGN_CENTER, true); } w++; }
      else if (pass) { const float x = w * kw - kw * .31f; grad(x - 1, KB + 2, kw * .62f + 2, 58, 4, rgb(0x040408), rgb(0x040408)); if (on) grad(x, KB + 3, kw * .62f, 56, 4, rgb(acc, .5f), rgb(acc)); else grad(x, KB + 3, kw * .62f, 56, 4, rgb(0x0c0c15), rgb(0x242338)); } } }
  }
  int keyAt(float x, float y) const { const float kw = W / 45.f; int w = 0, r = -1; for (int n = 28; n <= 103; n++) if (!black(n)) { if (x >= w * kw && x < (w + 1) * kw) r = n; w++; } if (y < KB + 59) { w = 0; for (int n = 28; n <= 103; n++) if (!black(n)) w++; else if (std::fabs(x - w * kw) < kw * .31f) r = n; } return r; }
  void play(int n, float vel) { if (n == note) return; if (note >= 0) sendNote(0, uint8_t(note), 0); note = n; if (n >= 0) sendNote(0, uint8_t(n), uint8_t(20 + 107 * std::max(0.f, std::min(1.f, vel)))); }

  void open(float x, float y, float w, float rh, int cols, std::vector<std::string> items, int sel, std::function<void(int)> f) { menu.on = true; menu.w = w; menu.rowh = rh; menu.cols = cols; menu.items = std::move(items); menu.sel = sel; menu.pick = f; menu.rows = (int(menu.items.size()) + cols - 1) / cols; menu.x = std::max(6.f, std::min(x, W - w * cols - 16)); menu.y = std::max(TOP + 2, std::min(y, H - menu.rows * rh - 18)); }
  void drawMenu() {
    if (!menu.on) return; const float w = menu.w * menu.cols + 12, h = menu.rows * menu.rowh + 12; box(0, 0, W, H, 0, rgb(0x040408, .55f)); beginPath(); roundedRect(menu.x, menu.y, w, h, 12); fillColor(rgb(0x181727)); fill(); glow(1.2f, acc, .8f);
    for (int i = 0; i < int(menu.items.size()); i++) { const float x = menu.x + 6 + i / menu.rows * menu.w, y = menu.y + 6 + i % menu.rows * menu.rowh; const bool hv = mx >= x && mx < x + menu.w && my >= y && my < y + menu.rowh, on = i == menu.sel; if (on || hv) box(x, y + 1, menu.w, menu.rowh - 2, 8, on ? rgb(acc, .45f) : rgb(0xffffff, .1f)); txt(x + 12, y + menu.rowh / 2 + 1, menu.items[i], 16, rgb(on || hv ? 0xffffff : TXT)); }
  }
  void drawAll() {
    hits.clear(); checkName(); capture(); const float t = v[P_SCENE] * 2; acc = t < 1 ? mixc(SCN[0], SCN[1], t) : mixc(SCN[1], SCN[2], t - 1);
    back(); if (page == 0) { stage(); playBand(); } else if (page == 1) soundPage(); else if (page == 2) modPage(); else browser(); keyboard(); top(); drawMenu();
  }

  // ---- input
  void apply(const Hit& h, float x, float y, bool fine) {
    switch (h.k) {
      case KNOB: { const ParamDef& d = params()[h.p]; dv += (dy0 - y + (x - dx0)) / (fine ? 1400.f : 190.f) * (d.max - d.min); dx0 = x; dy0 = y; dv = std::max(d.min, std::min(d.max, dv)); set(h.p, dv); break; }
      case BAR: { const ParamDef& d = params()[h.p]; float t = std::max(0.f, std::min(1.f, (x - h.x - 6) / (h.w - 12))); if (d.min < 0 && std::fabs(t - .5f) < .03f) t = .5f; set(h.p, d.min + t * (d.max - d.min)); break; }
      case SCENE: { float t = std::max(0.f, std::min(1.f, (x - h.x - 20) / (h.w - 40))); if (std::fabs(t - .5f) < .018f) t = .5f; set(h.p, t); break; }
      case FADER: { float t = std::max(0.f, std::min(1.f, 1 - (y - h.y - 10) / (h.h - 20))); if (h.p == C_MOD2 && std::fabs(t - .5f) < .03f) t = .5f; setCtl(h.p, t); break; }
      case PAD: { const float r = (HR - 24) * .92f; setCtl(C_BALLX, std::max(0.f, std::min(1.f, (x - HX) / r * .5f + .5f))); setCtl(C_BALLY, std::max(0.f, std::min(1.f, (HY - y) / r * .5f + .5f))); break; }
      case KEYS: play(y > KB - 30 ? keyAt(x, std::max(y, KB + 1.f)) : -1, (y - KB) / (H - KB)); break;
      case STRUM: { const int s = int(x / 109); if (s != lastString && s >= 0 && s < 8) { static const int ch[8] = {40, 47, 52, 56, 59, 64, 68, 71}; lastString = s; sendNote(0, uint8_t(ch[s]), uint8_t(50 + 70 * std::max(0.f, std::min(1.f, (y - TOP) / 340)))); strummed.push_back({ch[s], 50}); } break; }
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
  void onNanoDisplay() override { const float s = scale(); beginPath(); rect(0, 0, getWidth(), getHeight()); fillColor(rgb(BG1)); fill(); save(); Graphics_scale(s); drawAll(); restore(); }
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
