#pragma once
// Hardware-style panel. Control placement follows the Trident Mk II front
// panel (owner's manual pp. 4-42): left-to-right Key Assign, Flanger,
// Synthesizer (with Programmer and Mixer strip), Brass, Strings, Output; the
// Delay Vibrato and Joystick panel sit to the left of the 61-key keyboard.
// Artwork and branding are original.

#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

namespace tdxui
{
class PanelLookAndFeel : public juce::LookAndFeel_V4
{
public:
    PanelLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
    juce::Font getPopupMenuFont() override { return juce::FontOptions (13.0f); }
    juce::Font getComboBoxFont (juce::ComboBox&) override { return juce::FontOptions (12.0f); }
};

// Cream push button with a red LED above the cap (as on the hardware switch strips).
class LedButton : public juce::Button
{
public:
    explicit LedButton (const juce::String& name) : juce::Button (name) {}
    bool lit = false;            // used when not a toggle (programmer buttons)
    juce::Colour cap { 0xffb7b5ae };   // cap colour (grey, cream, green, orange, tan...)
    void paintButton (juce::Graphics&, bool over, bool down) override;
};

// Horizontal two-position switch: PORTA (left) / GLISS (right).
class ModeSwitch : public juce::ToggleButton
{
public:
    juce::Colour accent { 0xffece8de };
    juce::String leftLabel { "PORTA" }, rightLabel { "GLISS" };
    void paintButton (juce::Graphics&, bool, bool) override;
};

// Two-position slide switch (ASSIGN MODE 1/2).
class SlideSwitch : public juce::ToggleButton
{
public:
    void paintButton (juce::Graphics&, bool, bool) override;
};

// KBD SPLIT selector: two arrow LEDs, L / L+H / H.
class SplitSelector : public juce::Component, public juce::SettableTooltipClient
{
public:
    SplitSelector (juce::RangedAudioParameter& p);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    juce::Colour colour { 0xffff3a2a };   // part colour (green / red / orange)

private:
    juce::RangedAudioParameter& param;
    juce::ParameterAttachment attachment;
    int zone = 1; // 0 L, 1 L+H, 2 H
};

// TRANSPOSE: - / + buttons with the current value (-12..+12). Double-click the value to reset.
class TransposeControl : public juce::Component, public juce::SettableTooltipClient
{
public:
    TransposeControl (juce::RangedAudioParameter& p);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;

private:
    void step (int delta);
    juce::ParameterAttachment attachment;
    int value = 0;
};

// Per-part OCTAVE: small up/down buttons beside a value display (-2..+2).
class OctaveControl : public juce::Component, public juce::SettableTooltipClient
{
public:
    OctaveControl (juce::RangedAudioParameter& p);
    void paint (juce::Graphics&) override;
    juce::Colour colour { 0xffff3a2a };   // part colour
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;

private:
    juce::ParameterAttachment attachment;
    int value = 0;
};

// Per-part split point: note name display. Click the left/right edge for -/+ a semitone,
// drag up/down for bigger moves, double-click to reset to C3 (middle C).
class SplitPointControl : public juce::Component, public juce::SettableTooltipClient
{
public:
    SplitPointControl (juce::RangedAudioParameter& p);
    void paint (juce::Graphics&) override;
    juce::Colour colour { 0xffff3a2a };   // part colour
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

private:
    void setNote (int n);
    juce::ParameterAttachment attachment;
    int note = 60, dragStartNote = 60;
    bool dragging = false;
};

// Red LED screen for any choice parameter: arrows step, click the middle for a list.
// For lists with group prefixes ("SYN CUTOFF", "BR CUTOFF" ...) the pop-up is sectioned by prefix.
// Short two-state switches (POLYPHONY, QUALITY) use cycleOnClick and their own display labels.
class ChoiceScreen : public juce::Component, public juce::SettableTooltipClient
{
public:
    ChoiceScreen (juce::RangedAudioParameter& p);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    bool sectioned = false;
    float fontSize = 11.0f;
    bool cycleOnClick = false;      // click anywhere steps to the next value; scrolling stops at the ends
    juce::StringArray labels;       // optional: shown instead of the parameter's choice names (drawn as given)

private:
    void step (int d);
    juce::RangedAudioParameter& param;
    juce::StringArray names;
    juce::ParameterAttachment attachment;
    int index = 0;
};

// Creates page controls, attaches each to its parameter and owns both. Components are created in call
// order (so z-order is the call order); attachments are destroyed before the components they watch.
class Controls
{
public:
    explicit Controls (juce::AudioProcessorValueTreeState& state) : apvts (state) {}
    juce::Slider& knob (juce::Component& owner, const juce::String& id, juce::Rectangle<int> r, const juce::String& scale = "uni");
    LedButton& led (juce::Component& owner, const juce::String& id, juce::Rectangle<int> r);
    ChoiceScreen& screen (juce::Component& owner, const juce::String& id, juce::Rectangle<int> r);
    juce::ComboBox& combo (juce::Component& owner, const juce::String& id, juce::Rectangle<int> r);
    // Any other component (custom widgets): placed, shown and owned like the rest.
    template <typename T> T& add (juce::Component& owner, std::unique_ptr<T> comp, juce::Rectangle<int> r)
    {
        comp->setBounds (r);
        owner.addAndMakeVisible (*comp);
        auto& ref = *comp;
        comps.push_back (std::move (comp));
        return ref;
    }
    juce::AudioProcessorValueTreeState& apvts;

private:
    std::vector<std::unique_ptr<juce::Component>> comps;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sAtt;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> bAtt;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>> cAtt;
};

// Assignable LFO panel: shown in place of the joystick (LFO button).
class LfoPanel : public juce::Component, private juce::Timer
{
public:
    LfoPanel (juce::AudioProcessorValueTreeState& state, std::function<float()> phase, std::function<float()> value);
    void paint (juce::Graphics&) override;
    void visibilityChanged() override { if (isVisible()) startTimerHz (30); else stopTimer(); }

private:
    void timerCallback() override { repaint (scope); }
    juce::AudioProcessorValueTreeState& apvts;
    std::function<float()> getPhase, getValue;
    Controls ctl { apvts };
    juce::Rectangle<int> scope;
};

// FX ROUTING page (Tridex II): each part's effect chain as blocks you reorder with the arrows.
class FxPage : public juce::Component, private juce::Timer
{
public:
    explicit FxPage (juce::AudioProcessorValueTreeState& state);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void visibilityChanged() override { if (isVisible()) startTimerHz (10); else stopTimer(); }

private:
    void timerCallback() override;
    juce::Rectangle<float> blockRect (int lane, int slot) const;
    bool fxActive (int lane, int fx) const;
    void setOrder (int lane, int index);
    juce::AudioProcessorValueTreeState& apvts;
    std::unique_ptr<LedButton> link, reset;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> linkAtt;
};

// SETTINGS page (Tridex II): opened/closed with the SETTINGS button in the top bar.
class SettingsPage : public juce::Component
{
public:
    explicit SettingsPage (juce::AudioProcessorValueTreeState& state);
    void paint (juce::Graphics&) override;

private:
    void addKnob (const char* id, juce::Rectangle<int> r, const juce::String& label);
    void addScreen (const char* id, juce::Rectangle<int> r, const juce::String& label, const juce::String& tip);
    juce::AudioProcessorValueTreeState& apvts;
    Controls ctl { apvts };
    ChoiceScreen* quality = nullptr;
    std::vector<std::pair<juce::Rectangle<int>, juce::String>> labels;
    juce::Rectangle<int> card;
};

// Draws each part's keyboard range (coloured bars) and split point (coloured line) over the keys.
class SplitOverlay : public juce::Component
{
public:
    SplitOverlay (juce::AudioProcessorValueTreeState& state, juce::MidiKeyboardComponent& keys);
    void paint (juce::Graphics&) override;
    void refreshIfChanged();

private:
    juce::AudioProcessorValueTreeState& apvts;
    juce::MidiKeyboardComponent& kb;
    std::array<float, 9> last {};
};

// Spring-loaded joystick: X = pitch bend, Y+ = vibrato, Y- = trill.
class Joystick : public juce::Component, public juce::SettableTooltipClient
{
public:
    Joystick (std::atomic<float>& x, std::atomic<float>& y) : jx (x), jy (y) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent& e) override { mouseDrag (e); }
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    std::atomic<float>& jx;
    std::atomic<float>& jy;
    juce::Point<float> pos;
};
// SPACE 1-4 push buttons (radio) for the chorus page.
class SpaceButtons : public juce::Component, public juce::SettableTooltipClient
{
public:
    SpaceButtons (juce::RangedAudioParameter& p);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    juce::ParameterAttachment attachment;
    int value = 1;
};

// ABOUT page: opened by clicking the I Rife logo; synopsis + Instagram link.
class AboutPage : public juce::Component
{
public:
    explicit AboutPage (std::function<void()> onClose);
    void paint (juce::Graphics&) override;

private:
    juce::HyperlinkButton instagram { "www.instagram.com/irife", juce::URL ("https://www.instagram.com/irife") };
    juce::TextButton close { "CLOSE" };
    std::function<void()> closeFn;
    juce::Image logo, wordmark;   // owned per instance: never static (see TridexPanel)
};

// Clickable area over the logo in the top bar.
class LogoHotspot : public juce::Component, public juce::SettableTooltipClient
{
public:
    std::function<void()> onClick;
    LogoHotspot() { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    void mouseUp (const juce::MouseEvent& e) override { if (onClick && getLocalBounds().contains (e.getPosition())) onClick(); }
};

// TAPE page: tape / VHS processor; opened/closed with the TAPE button in the top bar.
class TapePage : public juce::Component
{
public:
    explicit TapePage (juce::AudioProcessorValueTreeState& state);
    void paint (juce::Graphics&) override;

private:
    juce::AudioProcessorValueTreeState& apvts;
    Controls ctl { apvts };
    std::vector<std::pair<juce::Component*, juce::String>> labels;
    juce::Rectangle<int> card;
};

// CHORUS page: overlays the control section; opened/closed with the CHORUS button in the top bar.
class ChorusPage : public juce::Component
{
public:
    explicit ChorusPage (juce::AudioProcessorValueTreeState& state);
    void paint (juce::Graphics&) override;

private:
    juce::AudioProcessorValueTreeState& apvts;
    Controls ctl { apvts };
    std::vector<std::pair<juce::Component*, juce::String>> labels;
    juce::Rectangle<int> card;
};

// STEP GATE grid: 8 steps x L/R lanes, click to toggle, drag to paint; current step highlighted.
class GateGrid : public juce::Component
{
public:
    GateGrid (juce::AudioProcessorValueTreeState& state, const juce::String& prefix);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    int currentStep = -1;
    juce::Colour colour { 0xffeb8a34 };   // part colour

private:
    struct Cell { std::unique_ptr<juce::ParameterAttachment> att; bool on = true; };
    juce::Rectangle<float> cellBounds (int lane, int step) const;
    bool hit (juce::Point<float>, int& lane, int& step) const;
    void set (int lane, int step, bool v);
    std::array<std::array<Cell, 8>, 2> cells;
    bool paintValue = true;
};

// ARP page: overlays the control section; opened/closed with the ARP button in the top bar.
class ArpPage : public juce::Component, private juce::Timer
{
public:
    ArpPage (juce::AudioProcessorValueTreeState& state, std::function<int (int)> gateStep);
    void paint (juce::Graphics&) override;

private:
    struct Card
    {
        juce::String name;
        juce::Rectangle<int> area;
        LedButton *on = nullptr, *sync = nullptr;          // owned by ctl
        juce::ComboBox *mode = nullptr, *rate = nullptr, *oct = nullptr;
        juce::Slider* gate = nullptr;
        LedButton *sgOn = nullptr, *sgSync = nullptr;
        juce::ComboBox* sgRate = nullptr;
        GateGrid* grid = nullptr;
    };
    void timerCallback() override;
    std::function<int (int)> gateStepFn;

    juce::AudioProcessorValueTreeState& apvts;
    Controls ctl { apvts };
    std::array<Card, 3> cards;
    juce::Slider* tempo = nullptr;
};
} // namespace tdxui

//==============================================================================
class TridexPanel : public juce::Component, private juce::Timer
{
public:
    static constexpr int kW = 1240, kH = 834;

    explicit TridexPanel (TridexProcessor&);
    ~TridexPanel() override;
    void paint (juce::Graphics&) override;

private:
    struct Text { juce::Rectangle<float> r; juce::String s; float size; bool bold; juce::Justification j; juce::Colour col; };
    struct Bar  { float x1, x2, y; juce::String s; };

    juce::Slider& knob (const char* id, int cx, int cy, const juce::String& label, bool white, int size = 38);
    juce::Slider& switchKnob (const char* id, int cx, int cy, const juce::String& label, bool white);
    tdxui::LedButton& led (const char* id, int cx, int y, const juce::String& label);
    void octave (const char* id, int cx, int y);
    void modeSwitch (const char* id, int cx, int cy, bool orangeLegend, const juce::String& left = "PORTA", const juce::String& right = "GLISS");
    tdxui::LedButton& progButton (const juce::String& label, int cx, int y, std::function<void()> onClick);
    void text (juce::Rectangle<float> r, const juce::String& s, float size = 9.5f, bool bold = false,
               juce::Justification j = juce::Justification::centred, juce::Colour col = {});
    void moduleLabel (float x1, float x2, float y, const juce::String& s, juce::Colour c = {}) { text ({ x1, y, x2 - x1, 12 }, s, 9.5f, true, juce::Justification::centred, c); }
    void sectionBar (float x1, float x2, float y, const juce::String& s) { bars.push_back ({ x1, x2, y, s }); }

    void timerCallback() override;
    void bankPressed (int bank);
    void programPressed (int number);

    TridexProcessor& proc;
    tdxui::PanelLookAndFeel lnf;

    std::vector<std::unique_ptr<juce::Component>> owned;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sAtt;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> bAtt;
    std::vector<Text> texts;
    std::vector<Bar> bars;

    tdxui::LedButton* writeBtn = nullptr;
    tdxui::LedButton* manualBtn = nullptr;
    std::unique_ptr<tdxui::ChorusPage> chorusPage;
    std::unique_ptr<tdxui::AboutPage> aboutPage;
    std::unique_ptr<tdxui::TapePage> tapePage;
    std::unique_ptr<tdxui::FxPage> fxPage;
    std::unique_ptr<tdxui::SettingsPage> settingsPage;
    // Overlay pages: added with addPage (optionally with a top-bar button at lcd.getRight() + x).
    void addPage (juce::Component& page, const char* button = nullptr, int x = 0, int labelW = 0, const juce::String& tip = {});
    void togglePage (juce::Component* page);   // show one overlay page (or hide it if open); closes the others
    std::vector<juce::Component*> pages;
    std::vector<std::pair<tdxui::LedButton*, juce::Component*>> pageButtons;
    std::unique_ptr<tdxui::LfoPanel> lfoPanel;
    tdxui::LedButton* lfoBtn = nullptr;
    std::unique_ptr<tdxui::LogoHotspot> logoHotspot;
    std::unique_ptr<tdxui::ArpPage> arpPage;
    std::unique_ptr<tdxui::SplitOverlay> splitOverlay;
    std::array<tdxui::LedButton*, 4> bankBtns {};
    std::array<tdxui::LedButton*, 8> progBtns {};
    bool writeArmed = false;
    int pendingBank = 0;
    juce::Rectangle<int> lcd;
    juce::String lcdText;
    // Logos are loaded per editor, never held in function statics: a static juce::Image outlives
    // JUCE's GUI shutdown and is destroyed when the host unloads the plug-in, which crashes hosts
    // (on Windows the image is a Direct2D resource by then torn down).
    juce::Image logo, wordmark;

    juce::MidiKeyboardComponent keyboard { proc.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard };
};

class TridexEditor : public juce::AudioProcessorEditor
{
public:
    explicit TridexEditor (TridexProcessor&);
    void resized() override;

private:
    TridexPanel panel;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TridexEditor)
};
