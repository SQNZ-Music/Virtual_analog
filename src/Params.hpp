// Saitenwerk - parameter table and factory sounds, shared by DSP and editor
#pragma once
#include <vector>
#include <utility>
#include <cmath>
#include <cstdio>
#include <string>

enum Fmt { PC, SIGNED, HT, SEC_DECAY, SEC_ATK, SEC_DEC, SEC_REL, SEC_PORTA, SEC_LFO, RATE, LFOHZ, HZ, SHAPE, DB, LIST };
struct ParamDef { std::string sym, name; const char* label; float min, max, def; Fmt fmt; const char* const* opts; int nopts; };

enum { NEL = 8, NEL0 = 4, NCTL = 8, NSRC = 12, NWAVE0 = 8 };
enum { E_DRV, E_MODE, E_RATE, E_HARD, E_NOISE, E_LEVEL, E_TUNE, E_SPLIT, E_MIXB, E_CROSS, E_POS, E_WIDTH, E_DECAY, E_DAMP, E_STIFF, E_FB, E_DRIVE, E_BODY, E_BAMT, E_COUNT };
enum { P_ELS = NEL0 * E_COUNT, P_CUT, P_RES, P_SHAPE, P_KEY, P_ATK, P_DEC, P_SUS, P_REL, P_PORTA, P_MONO, P_VEL, P_LFO, P_LDEL, P_VIB, P_FX, P_FXMIX, P_FXTIME, P_FXDEP, P_EQ1, P_EQ2, P_EQ3, P_EQ4, P_VOL, P_SCENE,
       P_S,                                // scene values: [controller][3]
       P_R = P_S + NCTL * 3,               // routing: [source][2]{dst, amt}
       P_X = P_R + NSRC * 4,               // elements 5 to 8 sit behind the 1.0 parameters, so old projects keep their numbering
       P_POLY = P_X + (NEL - NEL0) * E_COUNT,
       P_COUNT };
static inline int elp(int k) { return k < NEL0 ? k * E_COUNT : P_X + (k - NEL0) * E_COUNT; } // first parameter of element k
enum { C_MOD1, C_MOD2, C_BALLX, C_BALLY, C_SL1, C_SL2, C_FOOT, C_BREATH, S_AT, S_VEL, S_KEY, S_LFO };
enum { D_NONE, D_HARD, D_NOISE, D_RATE, D_LEVEL, D_DET, D_MIXB, D_CROSS, D_POS, D_DECAY, D_DAMP, D_STIFF, D_FB, D_DRIVE, D_BAMT, D_CUT, D_RES, D_SHAPE, D_PITCH, D_VIB, D_LFO, D_FXMIX, D_FXTIME, D_FXDEP, D_COUNT };
enum { FX_OFF, FX_HALL, FX_ROOM, FX_PLATE, FX_TUNNEL, FX_CANYON, FX_CHORUS, FX_SYMPH, FX_FLANGER, FX_PHASER, FX_ECHO, FX_PING, FX_ROTOR, FX_RING, FX_EXCITER, FX_PAN };

extern const char* const SRC_NAMES[NSRC];
const std::vector<ParamDef>& params();
std::string fmtParam(int i, float v);
static inline bool isDiscrete(int i) { return params()[i].fmt == LIST; }
typedef std::vector<std::pair<int, float>> Set;
enum { NCAT = 13 };
extern const char* const CATS[NCAT];
struct Preset { int cat; const char* name; const char* hint; Set s; };
const std::vector<Preset>& presets();
float presetValue(int p, int i);
