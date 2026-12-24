/* the tooltips and the short offline manual */
#pragma once
#include "SwtdHelp.h"
static const swtd::TipText kTips[] = {
    { "SIZE", u8"How long one grain is. Short: dust. Long: clouds." },
    { "DENSITY", u8"How many grains overlap. The level stays the same." },
    { "TIME", u8"How far back the grains reach. NOW: right behind the input." },
    { "SCATTER", u8"Spreads the grains in time, in stereo and a little in pitch." },
    { "BEAM", u8"Right: grains an octave up. Left: an octave down. Always in key." },
    { "BLOOM", u8"Feeds the cloud back into itself and into a soft room." },
    { "ABDUCT", u8"Holds the last moment. You keep playing on top of it." },
    { "MIX", u8"The input on the left, the cloud on the right." },
    { "DISPLAY", u8"Every spark is one grain. Click the cow or the UFO: ABDUCT." },
    { "PRESET", u8"Click: the list, save and folder. The arrows: the one before, the next." },
    { "PRO", u8"Every control. The same sound, only more knobs." },
};
static const swtd::ManLine kManual[] = {
    { 'P', u8"A granular cloud for anything: synths, keys, guitars, voices, drums. It cuts the sound into grains and lets them float.", u8"" },
    { 'H', u8"First contact in 10 seconds", u8"" },
    { 'R', u8"STEP 1", u8"Load it behind a synth and play a chord (maker swtdr34mz)." },
    { 'R', u8"STEP 2", u8"Turn SIZE up until it melts, then BEAM to the right for a shimmer an octave up." },
    { 'R', u8"STEP 3", u8"ABDUCT: the chord hangs in the air. Play over it." },
    { 'H', u8"How it works", u8"" },
    { 'P', u8"The last seconds are always in memory. Up to 64 grains read them, each from its own place. BEAM uses octaves only, so nothing is ever out of key. ABDUCT stops the memory and wanders through the part where something sounds.", u8"" },
    { 'H', u8"Good to know", u8"" },
    { 'P', u8"The cow is fine. Click it (or the UFO) to switch ABDUCT.", u8"" },
    { 'P', u8"Right-click a knob for MIDI Learn. Double-click: back to the default. Cmd/Ctrl-click: type a value. Shift while turning: fine.", u8"" },
    { 0, nullptr, nullptr },
};
