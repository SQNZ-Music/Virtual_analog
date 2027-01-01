#pragma once
#include "DistrhoPlugin.hpp"
#include "Engine.hpp"
START_NAMESPACE_DISTRHO
class SaitenwerkPlugin : public Plugin {
public:
  Engine e;
  SaitenwerkPlugin() : Plugin(P_COUNT, uint32_t(presets().size()), 0), e(getSampleRate()) { loadProgram(0); e.snap(); }
protected:
  const char* getLabel() const override { return "Saitenwerk"; }
  const char* getDescription() const override { return "Physical modelling synthesizer for struck, plucked and driven strings"; }
  const char* getMaker() const override { return "Saitenwerk"; }
  const char* getLicense() const override { return "ISC"; }
  uint32_t getVersion() const override { return d_version(1, 0, 0); }
  void initParameter(uint32_t i, Parameter& p) override;
  void initProgramName(uint32_t i, String& n) override { n = presets()[i].name; }
  float getParameterValue(uint32_t i) const override { return e.v[i]; }
  void setParameterValue(uint32_t i, float x) override { e.v[i] = x; }
  void loadProgram(uint32_t k) override { for (int i = 0; i < P_COUNT; i++) e.v[i] = presetValue(int(k), i); }
  void sampleRateChanged(double r) override { e.setRate(r); }
  void deactivate() override { e.panic(); }
  void midi(const uint8_t* d, int n);
  void run(const float**, float** out, uint32_t frames, const MidiEvent* ev, uint32_t count) override;
  DISTRHO_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SaitenwerkPlugin)
};
END_NAMESPACE_DISTRHO
