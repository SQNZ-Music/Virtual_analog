#include "Plugin.hpp"
#include "extra/ScopedDenormalDisable.hpp"
START_NAMESPACE_DISTRHO
void SaitenwerkPlugin::initParameter(uint32_t i, Parameter& p) {
  const ParamDef& d = params()[i];
  p.hints = kParameterIsAutomatable; p.name = d.name.c_str(); p.symbol = d.sym.c_str(); p.ranges.def = d.def; p.ranges.min = d.min; p.ranges.max = d.max;
  if (d.fmt == DB) p.unit = "dB"; if (d.fmt == HT) p.unit = "HT";
  if (d.fmt == LIST) { p.hints |= kParameterIsInteger; p.enumValues.count = uint8_t(d.nopts); p.enumValues.restrictedMode = true; auto* v = new ParameterEnumerationValue[d.nopts]; for (int k = 0; k < d.nopts; k++) { v[k].value = float(k); v[k].label = d.opts[k]; } p.enumValues.values = v; }
}
void SaitenwerkPlugin::midi(const uint8_t* d, int n) {
  if (n < 2) return; const int st = d[0] & 0xf0; const double x = n > 2 ? d[2] / 127. : 0;
  if (st == 0x90 && n > 2 && d[2]) e.noteOn(d[1], x); else if (st == 0x80 || st == 0x90) e.noteOff(d[1]);
  else if (st == 0xd0) e.control(NCTL, d[1] / 127.); else if (st == 0xe0 && n > 2) { const int b = d[1] | d[2] << 7; e.pitchBend(b >= 8192 ? (b - 8192) / 8191. : (b - 8192) / 8192.); }
  else if (st == 0xb0 && n > 2) switch (d[1]) {
    case 1: e.control(C_MOD1, x); break; case 13: e.control(C_MOD2, x); break; case 16: e.control(C_BALLX, x); break; case 17: e.control(C_BALLY, x); break;
    case 18: e.control(C_SL1, x); break; case 19: e.control(C_SL2, x); break; case 4: e.control(C_FOOT, x); break; case 2: e.control(C_BREATH, x); break;
    case 64: e.sustain(d[2] >= 64); break; case 120: e.panic(); break; case 123: e.allOff(); break; }
}
void SaitenwerkPlugin::run(const float**, float** out, uint32_t frames, const MidiEvent* ev, uint32_t count) {
  const ScopedDenormalDisable sdd; uint32_t p = 0;
  for (uint32_t i = 0; i <= count; i++) {
    const uint32_t t = i < count ? std::min(ev[i].frame, frames) : frames; if (t > p) { e.render(out[0] + p, out[1] + p, int(t - p)); p = t; }
    if (i < count) midi(ev[i].size > MidiEvent::kDataSize ? ev[i].dataExt : ev[i].data, int(ev[i].size));
  }
}
Plugin* createPlugin() { return new SaitenwerkPlugin(); }
END_NAMESPACE_DISTRHO
