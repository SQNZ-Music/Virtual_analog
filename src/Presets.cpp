#include "Params.hpp"
#define E1(x) E_##x
#define E2(x) (E_COUNT + E_##x)
#define E3(x) (2 * E_COUNT + E_##x)
#define E4(x) (3 * E_COUNT + E_##x)
#define SC(c, a, b, d) {P_S + (c) * 3, a}, {P_S + (c) * 3 + 1, b}, {P_S + (c) * 3 + 2, d}
#define RT(c, k, d, a) {P_R + (c) * 4 + (k) * 2, float(d)}, {P_R + (c) * 4 + (k) * 2 + 1, a}
// The first four are fitted to recordings (spectrum, noisiness, stereo width) and to the published scene descriptions.
const std::vector<Preset>& presets() {
  static const std::vector<Preset> P = {
#include "matched.inc"
#include "factory.inc"
  };
  return P;
}
