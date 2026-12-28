// The window. One page for whichever house is on, built from its Info: change a control there and it changes here.
#pragma once
#include "Processor.h"

/** What each house looks like around the edges. */
struct Theme
{
    juce::Colour ground, panel, deep, line, ink, soft, faded, gold, good, hot, person[4]; int face;     // face: 0 pixels and Rubik, 1 old type, 2 Rubik throughout
    juce::Font text (float size, bool bold = false) const; juce::Font head (float size) const; static juce::Font pixel (float size);
    static const Theme& of (int house);
};

struct Look : juce::LookAndFeel_V4
{
    explicit Look (const Theme&); const Theme& t;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override; void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
    void drawComboBox (juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override; juce::Font getComboBoxFont (juce::ComboBox&) override { return t.text (13.5f); } void positionComboBoxText (juce::ComboBox&, juce::Label&) override; juce::Font getPopupMenuFont() override { return t.text (15); }
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override; void drawLinearSlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider::SliderStyle, juce::Slider&) override; int getSliderThumbRadius (juce::Slider&) override { return 6; }
    void drawTooltip (juce::Graphics&, const juce::String&, int, int) override; juce::Rectangle<int> getTooltipBounds (const juce::String&, juce::Point<int>, juce::Rectangle<int>) override;
};

/** The house itself, drawn small and blown up, with the words laid over it at full size. */
class HouseView : public juce::Component, public juce::SettableTooltipClient
{
public:
    HouseView (MusicProcessor&, int house); void frame(); mp::Picture& picture() const { return *pic; }
    std::function<void (int)> onPick, onAsk; std::function<void (int, int)> onGive; int chosen = 4;              // 4 = everyone
    void paint (juce::Graphics&) override; void mouseUp (const juce::MouseEvent&) override;
private:
    MusicProcessor& proc; const int which; const Theme& t; std::unique_ptr<mp::Picture> pic; uint32_t serial = 0; juce::Image image { juce::Image::ARGB, 410, 246, true, juce::SoftwareImageType() };
};

class MusicEditor : public juce::AudioProcessorEditor, public juce::DragAndDropContainer, private juce::Timer
{
public:
    explicit MusicEditor (MusicProcessor&); ~MusicEditor() override;
    void paint (juce::Graphics& g) override { g.fillAll (Theme::of (proc.style()).ground); } void resized() override; void tick() { timerCallback(); }
private:
    struct Keys : juce::Component, juce::SettableTooltipClient { const Theme& t; explicit Keys (const Theme& x) : t (x) {} std::function<void (int)> hit; int down = -1; int noteAt (juce::Point<float>) const; void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override { down = -1; repaint(); } };
    struct Capture : juce::TextButton { std::function<void (bool)> go; bool dragging = false; void mouseDrag (const juce::MouseEvent& m) override { if (! dragging && m.getDistanceFromDragStart() > 8) { dragging = true; go (true); } } void mouseUp (const juce::MouseEvent& m) override { if (! dragging && contains (m.getPosition())) go (false); dragging = false; setState (buttonNormal); } };
    struct RelayPage : juce::Component { MusicEditor& e; const Theme& t; juce::TextButton who[5], back; juce::ComboBox from; int style = -1; RelayPage (MusicEditor&, const Theme&); void paint (juce::Graphics&) override; void refresh(); };
    /** Everything in the window for one house. Made again when the house changes. */
    struct Page : juce::Component
    {
        Page (MusicEditor&, int house); ~Page() override; void paint (juce::Graphics&) override; void tick();
        void choose (int); void say (const juce::String&); void ask (int kind, int note = 0, int who = -1); void capture (bool drag); void showNight(); void pieces();
        MusicEditor& e; MusicProcessor& proc; const int which; const mp::Info& info; const Theme& t; Look look; HouseView view; Keys keys; Capture grab;
        struct Knob { juce::Slider s; const mp::Setting* what = nullptr; }; struct Label { juce::String text; juce::Rectangle<int> at; }; std::vector<Label> labels; juce::Rectangle<int> asideAt;
        juce::TextButton style[mp::kHouses], play, dice, night, who[5], mute[4], split, freely, midi, forget, relay; juce::OwnedArray<juce::TextButton> asks, wants, flags; juce::OwnedArray<juce::ComboBox> picks; juce::OwnedArray<Knob> knobs; juce::ComboBox preset, send, ch[5], *music = nullptr, *piece = nullptr; juce::Slider level[4], firm, bpm; juce::Label seed;
        juce::OwnedArray<juce::AudioProcessorValueTreeState::SliderAttachment> sa; juce::OwnedArray<juce::AudioProcessorValueTreeState::ButtonAttachment> ba; juce::OwnedArray<juce::AudioProcessorValueTreeState::ComboBoxAttachment> ca;
        int chosen = 4, shownMusic = -1; juce::String message; juce::uint32 messageUntil = 0;
    };
    void timerCallback() override; void build();
    MusicProcessor& proc; std::unique_ptr<Page> page; std::unique_ptr<RelayPage> relayPage; std::unique_ptr<Look> look; std::unique_ptr<juce::TooltipWindow> tips; juce::Image logo; int built = -1;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MusicEditor)
};
