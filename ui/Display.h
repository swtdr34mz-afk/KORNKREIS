/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (KORNKREIS) */
/* What is seen through the porthole. Every light of the modelled scene is its own picture (res/scene, tools/design), kept
 * as light, not as colour: they are added up as in the real world, and only the sum is turned into pixels. */
#pragma once
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include "FxCore.h"

namespace fx
{
struct Fonts {                              /* the collection's typeface, decoded once */
    juce::Typeface::Ptr medium, semi, bold;
    Fonts();
    static juce::Font of(const juce::Typeface::Ptr &t, float h) { return juce::Font(juce::FontOptions(t).withHeight(h)); }
};
/* what a display may read */
struct View {
    std::function<float(int)> meter, value; /* the engine's m[i]; a parameter in its unit */
    float dt;
};
juce::Image resource(const char *name);     /* a picture from the binary data */
juce::Image fit(const juce::Image &, int w, int h);     /* made smaller by averaging: no pixel is skipped */
} // namespace fx

struct FxDisplay {
    virtual ~FxDisplay() = default;
    virtual bool advance(const fx::View &) = 0;                   /* false: nothing changed, no new picture needed */
    virtual void render(juce::Image &square) = 0;                 /* a software picture, as wide as it is high */
    /* the mouse on the glass, in hundredths of its height; edit(param, value 0..1, 0 begin / 1 move / 2 end) moves a parameter */
    virtual void mouse(const juce::MouseEvent &, float x, float y, int what) = 0;
    virtual float lamp(int) const = 0;                            /* the lamps round the glass (0..1) */
    std::function<void(int, float, int)> edit;
};
std::unique_ptr<FxDisplay> fxMakeDisplay();
