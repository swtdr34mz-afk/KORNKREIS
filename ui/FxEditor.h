/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (D4WN COLLECTION) */
/* KORNKREIS's panel: a modelled ship's front (tools/design, res/), once for the few knobs and once for all of them (PRO).
 * Its lamps and light guides are rendered as light of their own, which the plugin adds where something is lit. */
#pragma once
#include "Display.h"
#include "FxLayout.h"
#include "FxProcessor.h"
#include "SwtdHelp.h"
#include "SwtdPicture.h"
#include <map>

struct FxPictures {                         /* decoded once, kept while the plugin is loaded (never in a static) */
    juce::Image panel[2], light[2], knobs, tag;     /* [1]: PRO */
    fx::Fonts fonts;
    FxPictures();
    const juce::Image &of(int which, bool pro);     /* 0 the panel, 1 its light; decoded when first needed */
    const juce::Image &knob(int frame, int size);   /* one of the 96 positions, made smaller once */
    static constexpr int FRAMES = 96;
private:
    std::map<int, std::vector<juce::Image>> sizes;
};

class FxEditor;
class FxKnob : public juce::Component
{
public:
    FxKnob(FxEditor &, int param, juce::String label, float radius, float labelY);
    ~FxKnob() override;
    void paint(juce::Graphics &) override;
    bool hitTest(int, int) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    void mouseDoubleClick(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    void poll(double now);
    juce::RangedAudioParameter *parameter() const { return prm; }
    void place(float unit, float cx, float cy, float labelWidth);
    const int index;
    const juce::String label;

private:
    void set(float v01);
    FxEditor &ed;
    juce::RangedAudioParameter *prm;
    const float R, labelY;                  /* units; the label's middle below the centre */
    float u = 1, v = -1, startV = 0, lastY = 0;
    double shownUntil = 0;
    bool open = false, showValue = false;
    juce::Image light;                      /* the well with its lit guides, made anew only when they change */
    float lightFor = -1; int lightSize = 0, knobSize = 0;
};

class FxWindow : public juce::Component     /* the display behind the glass */
{
public:
    explicit FxWindow(FxEditor &);
    void paint(juce::Graphics &) override;
    bool hitTest(int, int) override;
    void mouseDown(const juce::MouseEvent &e) override { send(e, 0); }
    void mouseDrag(const juce::MouseEvent &e) override { send(e, 1); }
    void mouseUp(const juce::MouseEvent &e) override { send(e, 2); }
    float lamp(int i) const { return pic->lamp(i); }
    bool tick(double now, bool force);
private:
    void send(const juce::MouseEvent &, int);
    juce::Path glass() const;
    FxEditor &ed;
    std::unique_ptr<FxDisplay> pic = fxMakeDisplay();
    juce::Image frame, shown;               /* the picture, and as the graphics card likes it */
    bool fresh = false;
    double last = 0;
};

class FxEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit FxEditor(FxProcessor &);
    ~FxEditor() override;
    void paint(juce::Graphics &) override;
    void resized() override;
    void setScaleFactor(float) override;
    void refresh();                         /* everything brought up to date at once (also for the pictures) */
    void setPro(bool);
    void presetMenu();
    void stepPreset(int);

    static constexpr int W = 1100, H = 601; /* 100 % */
    FxProcessor &proc;
    std::shared_ptr<FxPictures> pics;
    const fx::Layout grid;
    const juce::Colour accent;
    juce::Image back;                       /* bg as the graphics card likes it */
    juce::Image bg, glow;                   /* the panel and its light in this window's pixels (software) */
    float bgScale = 1; bool bgPro = false;
    bool built = false;                     /* the knobs that stand there now are PRO's */
    void makePanel(float pixels);
    bool pulled() const { return back.isValid() && juce::Time::getMillisecondCounter() - sizedAt < 180; }   /* the corner is being dragged: what there is gets stretched, sharp once it rests */
    juce::uint32 sizedAt = 0; bool blurred = false;
    unsigned idle = 0;                      /* ticks without audio */
    double born = juce::Time::getMillisecondCounterHiRes() * 0.001;

private:
    void timerCallback() override;
    void buildKnobs();
    void extras();
    void askName();
    struct Look : juce::LookAndFeel_V4 { Look(); void drawCornerResizer(juce::Graphics &, int, int, bool, bool) override; };
    struct Pill; struct PresetBar; struct Step; struct Bulbs;
    struct Help : swtd::HelpButton { using HelpButton::HelpButton; juce::Colour acc; void paint(juce::Graphics &) override; };
    struct Kofi : swtd::KofiButton { juce::Colour acc; void paint(juce::Graphics &) override; };
    Look look;
    FxWindow window;
    std::vector<std::unique_ptr<FxKnob>> knobs;
    std::vector<std::unique_ptr<Step>> steps;
    std::unique_ptr<Bulbs> bulbs;
    std::unique_ptr<Pill> pro;
    std::unique_ptr<PresetBar> presets;
    Help help{juce::String(fxSpec().slug)};
    Kofi kofi;
    swtd::Tips tips;
    swtd::ValueEntry values{this, tips};
    swtd::SoftWindow softWindow{*this};     /* Windows: drawn in software (SwtdPicture.h), as in the instruments */
    std::unique_ptr<juce::AlertWindow> dialog;
    std::unique_ptr<juce::FileChooser> chooser;
    unsigned seen = 0;
    bool ready = false;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FxEditor)
};
