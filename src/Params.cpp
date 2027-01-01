#include "Params.hpp"
#define OPTS(n, ...) static const char* const n[] = {__VA_ARGS__}; static const int N_##n = int(sizeof(n) / sizeof(n[0]))
OPTS(O_DRV, "Plektrum","Finger","Filzhammer","Harter Hammer","Schlägel","Metallstift","Glasklick","Luftstoß","Sägezahn","Puls","Sinus","Orgelwelle","Digitalwelle","Vokalwelle");
OPTS(O_MODE, "Einmal","Zyklus","Frei");
OPTS(O_BODY, "Aus","Kasten","Brett","Resonanzsaiten");
OPTS(O_FX, "Aus","Halle","Raum","Platte","Tunnel","Canyon","Chorus","Symphonic","Flanger","Phaser","Stereo-Echo","Ping-Pong","Rotor","Ringmodulator","Exciter","Auto-Pan");
OPTS(O_VEL, "Linear","Leicht","Schwer","Sehr schwer","Flach","Fest");
OPTS(O_MONO, "Polyphon","Mono","Mono legato");
OPTS(O_ELS, "1","2","3","4","5","6","7","8");
OPTS(O_POLY, "Original","16 Stimmen");
OPTS(O_DST, "Kein Ziel","Härte","Rauschen","Zyklusrate","Pegel","Verstimmung B","Anteil B","Kopplung","Abgriff","Ausklang","Dämpfung","Steifigkeit","Reflexion","Verzerrung","Korpus","Filterfrequenz","Filterresonanz","Filterform","Tonhöhe","Vibrato","LFO-Tempo","Effektanteil","Effektzeit","Effekttiefe");
const char* const SRC_NAMES[NSRC] = {"Mod 1","Mod 2","Ball X","Ball Y","Slider 1","Slider 2","Fußpedal","Atem","Aftertouch","Anschlag","Tastenlage","LFO"};

const std::vector<ParamDef>& params() {
  static const std::vector<ParamDef> T = [] {
    std::vector<ParamDef> t;
    auto num = [&](std::string s, std::string n, const char* l, float a, float b, float d, Fmt f) { t.push_back({s, n, l, a, b, d, f, nullptr, 0}); };
    auto lst = [&](std::string s, std::string n, const char* l, const char* const* o, int c, float d) { t.push_back({s, n, l, 0, float(c - 1), d, LIST, o, c}); };
    auto element = [&](int e) {
      const std::string s = "e" + std::to_string(e) + "_", n = "E" + std::to_string(e) + " ";
      lst(s + "drv", n + "Driver", "Driver", O_DRV, N_O_DRV, 0); lst(s + "mode", n + "Betriebsart", "Betriebsart", O_MODE, N_O_MODE, 0);
      num(s + "rate", n + "Zyklusrate", "Zyklusrate", 0, 1, .5f, RATE); num(s + "hard", n + "Härte", "Härte", 0, 1, .6f, PC); num(s + "noise", n + "Rauschen", "Rauschen", 0, 1, 0, PC); num(s + "level", n + "Pegel", "Pegel", 0, 1, .75f, PC);
      num(s + "tune", n + "Stimmung", "Stimmung", -24, 24, 0, HT); num(s + "split", n + "Saite B", "Saite B", -12, 19, .04f, HT); num(s + "mixb", n + "Anteil B", "Anteil B", 0, 1, .6f, PC); num(s + "cross", n + "Kopplung", "Kopplung", 0, 1, .1f, PC);
      num(s + "pos", n + "Abgriff", "Abgriff", 0, 1, .3f, PC); num(s + "width", n + "Breite", "Breite", 0, 1, .4f, PC); num(s + "decay", n + "Ausklang", "Ausklang", 0, 1, .6f, SEC_DECAY); num(s + "damp", n + "Dämpfung", "Dämpfung", 0, 1, .25f, PC);
      num(s + "stiff", n + "Steifigkeit", "Steifigkeit", 0, 1, 0, PC); num(s + "fb", n + "Reflexion", "Reflexion +", 0, 1, 0, PC); num(s + "drive", n + "Verzerrung", "Verzerrung", 0, 1, 0, PC);
      lst(s + "body", n + "Korpus", "Korpus", O_BODY, N_O_BODY, 1); num(s + "bamt", n + "Korpusanteil", "Korpusanteil", 0, 1, .4f, PC);
    };
    for (int e = 1; e <= NEL0; e++) element(e);
    lst("els", "Elemente", "Elemente", O_ELS, N_O_ELS, 0);
    num("cut", "Filterfrequenz", "Filter", 0, 1, .9f, HZ); num("res", "Filterresonanz", "Resonanz", 0, 1, .1f, PC); num("shape", "Filterform", "Form", 0, 1, 0, SHAPE); num("key", "Filter Tastenfolge", "Tastenfolge", 0, 1, .4f, PC);
    num("atk", "EG Attack", "Attack", 0, 1, 0, SEC_ATK); num("dec", "EG Decay", "Decay", 0, 1, .6f, SEC_DEC); num("sus", "EG Sustain", "Sustain", 0, 1, 1, PC); num("rel", "EG Release", "Release", 0, 1, .3f, SEC_REL);
    num("porta", "Portamento", "Portamento", 0, 1, 0, SEC_PORTA); lst("mono", "Spielweise", "Spielweise", O_MONO, N_O_MONO, 0); lst("vel", "Anschlagkurve", "Anschlagkurve", O_VEL, N_O_VEL, 0);
    num("lfo", "LFO Tempo", "LFO-Tempo", 0, 1, .55f, LFOHZ); num("ldel", "LFO Verzögerung", "LFO-Einsatz", 0, 1, 0, SEC_LFO); num("vib", "Vibrato", "Vibrato", 0, 1, 0, PC);
    lst("fx", "Effekt", "Effekt", O_FX, N_O_FX, 1); num("fxmix", "Effektanteil", "FX-Anteil", 0, 1, .25f, PC); num("fxtime", "Effektzeit", "FX-Zeit", 0, 1, .5f, PC); num("fxdep", "Effekttiefe", "FX-Tiefe", 0, 1, .5f, PC);
    num("eq1", "EQ Low", "Low", -12, 12, 0, DB); num("eq2", "EQ Lo-Mid", "Lo-Mid", -12, 12, 0, DB); num("eq3", "EQ Hi-Mid", "Hi-Mid", -12, 12, 0, DB); num("eq4", "EQ High", "High", -12, 12, 0, DB);
    num("vol", "Lautstärke", "Lautstärke", 0, 1, .7f, PC); num("scene", "Scene Controller", "Scene", 0, 1, .5f, PC);
    for (int c = 0; c < NCTL; c++) for (int s = 1; s <= 3; s++) num("s" + std::to_string(s) + "_c" + std::to_string(c + 1), std::string(SRC_NAMES[c]) + " Scene " + std::to_string(s), SRC_NAMES[c], 0, 1, 0, PC);
    for (int c = 0; c < NSRC; c++) for (int k = 1; k <= 2; k++) { const std::string q = "r" + std::to_string(c + 1) + "_" + std::to_string(k); lst(q + "d", std::string(SRC_NAMES[c]) + " Ziel " + std::to_string(k), "Ziel", O_DST, N_O_DST, 0); num(q + "a", std::string(SRC_NAMES[c]) + " Stärke " + std::to_string(k), "Stärke", -1, 1, 0, SIGNED); }
    for (int e = NEL0 + 1; e <= NEL; e++) element(e);
    lst("poly", "Stimmenzahl", "Stimmen", O_POLY, N_O_POLY, 0);
    return t;
  }();
  return T;
}
std::string fmtParam(int i, float v) {
  const ParamDef& d = params()[i]; char b[48] = "";
  switch (d.fmt) {
    case PC: case SIGNED: snprintf(b, 48, "%.0f %%", v * 100); break;
    case HT: snprintf(b, 48, "%+.2f", v); break;
    case SEC_DECAY: snprintf(b, 48, "%.1f s", .08 * std::pow(300., double(v))); break;
    case SEC_ATK: snprintf(b, 48, "%.2f s", v * v * 3); break;
    case SEC_DEC: snprintf(b, 48, "%.2f s", .02 + v * v * 8); break;
    case SEC_REL: snprintf(b, 48, "%.2f s", .03 + v * v * 6); break;
    case SEC_PORTA: if (v < .01f) return "Aus"; snprintf(b, 48, "%.2f s", v * v * 4); break;
    case SEC_LFO: snprintf(b, 48, "%.1f s", v * v * 5); break;
    case RATE: snprintf(b, 48, "%.1f Hz", 2 * std::pow(30., double(v))); break;
    case LFOHZ: snprintf(b, 48, "%.2f Hz", .05 * std::pow(400., double(v))); break;
    case HZ: { const double h = 25 * std::pow(720., double(v)); if (h > 999) snprintf(b, 48, "%.1f kHz", h / 1000); else snprintf(b, 48, "%.0f Hz", h); break; }
    case SHAPE: return v < .17f ? "Tiefpass" : v < .34f ? "TP / BP" : v < .67f ? "Bandpass" : v < .84f ? "BP / HP" : "Hochpass";
    case DB: snprintf(b, 48, "%+.1f dB", v); break;
    case LIST: { const int k = int(v + .5f); return d.opts[k < 0 ? 0 : k >= d.nopts ? d.nopts - 1 : k]; }
  }
  return b;
}
const char* const CATS[NCAT] = {"Gitarren und Gezupftes","Tasten und Orgeln","Bässe","Glocken und Metall","Stäbe und Mallets","Trommeln","Pads und Flächen","Streicher und Bögen","Bläser und Rohre","Leads und Synths","Stimmen und Chöre","Rhythmus und Bewegung","Geräusch und Effekt"};
float presetValue(int p, int i) { float v = params()[i].def; for (auto& q : presets()[p].s) if (q.first == i) v = q.second; return v; }
