#include "Editor.h"
#include <BinaryData.h>
static constexpr int kW = 1180, kH = 878, kTop = 134, kLow = 634;
static juce::String str (const pix::String& s) { return juce::String::fromUTF8 (s.c_str()); } static juce::String str (const std::string& s) { return juce::String::fromUTF8 (s.c_str()); }
static float widthOf (const juce::Font& f, const juce::String& s) { return juce::GlyphArrangement::getStringWidth (f, s); }

// ---------------------------------------------------------------- look
static juce::Font face (int i, float s)
{
    static const juce::Typeface::Ptr f[6] = { juce::Typeface::createSystemTypefaceFor (BinaryData::pixelify_ttf, BinaryData::pixelify_ttfSize), juce::Typeface::createSystemTypefaceFor (BinaryData::rubik_ttf, BinaryData::rubik_ttfSize), juce::Typeface::createSystemTypefaceFor (BinaryData::rubikmedium_ttf, BinaryData::rubikmedium_ttfSize),
                                              juce::Typeface::createSystemTypefaceFor (BinaryData::fell_ttf, BinaryData::fell_ttfSize), juce::Typeface::createSystemTypefaceFor (BinaryData::alegreya_ttf, BinaryData::alegreya_ttfSize), juce::Typeface::createSystemTypefaceFor (BinaryData::alegreyabold_ttf, BinaryData::alegreyabold_ttfSize) };
    return juce::Font (juce::FontOptions (f[i]).withHeight (s).withKerningFactor (i == 0 ? 0.0005f : 0.0f));      // any at all turns the pixel font's joined-up fi off, which looks like an A
}
juce::Font Theme::pixel (float s) { return ::face (0, s); }
juce::Font Theme::text (float s, bool b) const { return face == 1 ? ::face (b ? 5 : 4, s * 1.12f) : ::face (b ? 2 : 1, s); }
juce::Font Theme::head (float s) const { return face == 1 ? ::face (3, s * 1.12f) : face == 0 ? ::face (0, s) : ::face (2, s * 0.92f); }
const Theme& Theme::of (int house)
{
    auto c = [] (juce::uint32 v) { return juce::Colour (0xff000000u | v); };
    static const Theme all[mp::kHouses] = {
        { c (0x25227d), c (0x37339c), c (0x1a1860), c (0x706deb), c (0xf1f0ff), c (0xdedcff), c (0xb9b6ff), c (0xedf171), c (0x75cec8), c (0xff8f86), { c (0xffb3a8), c (0x8fe6df), c (0xf0b6f7), c (0xb6ffad) }, 0 },
        { c (0x2a1913), c (0x40291d), c (0x190d09), c (0x9a7446), c (0xf8eed8), c (0xe4d3b2), c (0xcbb185), c (0xecbd4f), c (0x9fc79c), c (0xf58a68), { c (0xf5a98f), c (0x9dc8ea), c (0xb9d88c), c (0xddb0e4) }, 1 },
        { c (0x17323a), c (0x24474f), c (0x0d2026), c (0x5b8f93), c (0xf1f5ee), c (0xcfdfd8), c (0x9cbcb8), c (0xf6bf8b), c (0x9ad6b4), c (0xff9179), { c (0xf2cd73), c (0x8ed8d0), c (0xf7a793), c (0xa9c4ef) }, 2 },
        { c (0x3a1b4a), c (0x542a68), c (0x230e2f), c (0x9d6cba), c (0xfff3e2), c (0xecd6e6), c (0xcda9cd), c (0xffb84a), c (0x8fd8b0), c (0xff8d7a), { c (0xff9f80), c (0xffc46b), c (0xff9cc4), c (0x86dcd4) }, 2 },
        { c (0x3a1219), c (0x561e27), c (0x240a0f), c (0xb0646a), c (0xfbf0df), c (0xecd2c4), c (0xd1a69c), c (0xefc063), c (0x93cfa6), c (0xff8f78), { c (0xc7b0ee), c (0x83d6cc), c (0xff9f7a), c (0xa9cbea) }, 2 },
        { c (0x123a2c), c (0x1f5743), c (0x0a241b), c (0x5f9f83), c (0xf6f0e0), c (0xd5e2cf), c (0xa5c4b0), c (0xefc260), c (0x9ed98a), c (0xff9578), { c (0xffab85), c (0xa9d4ea), c (0xf5a9bd), c (0xecd98a) }, 2 },
        { c (0x2a1040), c (0x45206a), c (0x180726), c (0xa05cc4), c (0xfdeefb), c (0xe8cdf0), c (0xc39dd2), c (0xff8fd0), c (0x8fe0c0), c (0xff9a6a), { c (0x7fe0d8), c (0xffb06a), c (0xff9ad6), c (0xa8e07c) }, 2 },
        { c (0x242029), c (0x3b3543), c (0x151218), c (0x8b7d6c), c (0xf5ecdb), c (0xdccfba), c (0xb0a491), c (0xe9b43c), c (0x8fc7a6), c (0xff8466), { c (0xf2bd5e), c (0x86c9d8), c (0xf0977c), c (0xbcd38a) }, 2 },
        { c (0x17323c), c (0x24505a), c (0x0c1f27), c (0x6fa3a3), c (0xeefaf2), c (0xc9e4da), c (0x95bab4), c (0xffc04d), c (0x8ff0b0), c (0xff8a70), { c (0xd3b8f2), c (0xffa95c), c (0xa4e87a), c (0x7fe0e6) }, 2 },
        { c (0x33221a), c (0x533a2a), c (0x1c110c), c (0xa5774f), c (0xfbeed6), c (0xe6cfae), c (0xc4a482), c (0xffc861), c (0x9fd6b0), c (0xff8c68), { c (0x8fd0d8), c (0xffb464), c (0xff9f94), c (0xc4d98a) }, 2 },
        { c (0x1c191f), c (0x38323c), c (0x0e0c10), c (0x86798a), c (0xf2eeee), c (0xd6ced4), c (0xaba0ab), c (0xff6f61), c (0xa5d48a), c (0xffb04a), { c (0xff9a90), c (0xc9b4f2), c (0x8fcfc0), c (0xe6c878) }, 2 } };
    return all[juce::jlimit (0, mp::kHouses - 1, house)];
}
Look::Look (const Theme& x) : t (x)
{
    setColour (juce::PopupMenu::backgroundColourId, t.deep); setColour (juce::PopupMenu::textColourId, t.ink); setColour (juce::PopupMenu::highlightedBackgroundColourId, t.gold); setColour (juce::PopupMenu::highlightedTextColourId, t.ground); setColour (juce::PopupMenu::headerTextColourId, t.gold);
    setColour (juce::ComboBox::textColourId, t.ink); setColour (juce::Label::textColourId, t.ink); setColour (juce::TextEditor::textColourId, t.ink); setColour (juce::TextEditor::backgroundColourId, t.deep); setColour (juce::TextEditor::highlightColourId, t.line); setColour (juce::TextEditor::focusedOutlineColourId, t.gold); setColour (juce::CaretComponent::caretColourId, t.gold);
    setColour (juce::Slider::textBoxTextColourId, t.ink); setColour (juce::Slider::textBoxBackgroundColourId, t.deep); setColour (juce::Slider::textBoxOutlineColourId, t.line);
}
void Look::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    if (b.getProperties()["link"]) { if (over || down) { g.setColour (t.ground); g.fillRoundedRectangle (b.getLocalBounds().toFloat(), 3); } return; }
    const auto r = b.getLocalBounds().toFloat().reduced (0.5f); const bool on = b.getToggleState(); g.setColour (on ? t.gold : down ? t.line : over ? t.ground.brighter (0.15f) : t.ground); g.fillRoundedRectangle (r, 3); g.setColour (on ? t.gold : b.isEnabled() ? t.line : t.line.withAlpha (0.4f)); g.drawRoundedRectangle (r, 3, 1);
}
void Look::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    if (b.getProperties()["link"])
    {
        const auto f = t.text (15); const float w = juce::jmin (b.getWidth() - 20.0f, widthOf (f, b.getButtonText()) + 1), y = b.getHeight() / 2.0f; const juce::Colour c ((juce::uint32) (int) b.getProperties()["ink"]); g.setColour (c); g.setFont (f); g.drawText (b.getButtonText(), juce::Rectangle<float> (4, 0, w, (float) b.getHeight()), juce::Justification::left, true);
        juce::Path p; p.addTriangle (w + 8, y - 2, w + 15, y - 2, w + 11.5f, y + 2.5f); g.fillPath (p); return;
    }
    const auto lines = juce::StringArray::fromLines (b.getButtonText()); g.setColour ((b.getToggleState() ? t.ground : t.ink).withAlpha (b.isEnabled() ? 1.0f : 0.5f)); g.setFont (t.text (lines.size() > 1 ? 13.5f : 14.5f, true)); auto r = b.getLocalBounds().reduced (2, 0);
    if (lines.size() < 2) { g.drawFittedText (b.getButtonText(), r, juce::Justification::centred, 1, 0.75f); return; }
    r = r.withSizeKeepingCentre (r.getWidth(), 31); g.drawFittedText (lines[0], r.removeFromTop (16), juce::Justification::centred, 1, 0.75f); if (! b.getToggleState()) g.setColour (t.faded); g.setFont (t.text (12.5f)); g.drawText (lines[1], r, juce::Justification::centred, false);
}
void Look::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& c) { juce::Rectangle<float> r (0.5f, 0.5f, w - 1.0f, h - 1.0f); g.setColour (t.deep); g.fillRoundedRectangle (r, 3); g.setColour (c.hasKeyboardFocus (true) ? t.gold : t.line); g.drawRoundedRectangle (r, 3, 1); juce::Path p; p.addTriangle (w - 14.0f, h / 2.0f - 2, w - 6.0f, h / 2.0f - 2, w - 10.0f, h / 2.0f + 3); g.setColour (t.ink); g.fillPath (p); }
void Look::positionComboBoxText (juce::ComboBox& c, juce::Label& l) { l.setBounds (4, 1, c.getWidth() - 18, c.getHeight() - 2); l.setFont (getComboBoxFont (c)); l.setBorderSize ({ 0, 2, 0, 0 }); l.setMinimumHorizontalScale (0.75f); }
void Look::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s)
{
    const float r = juce::jmin (w, h) / 2.0f - 2, cx = x + w / 2.0f, cy = y + h / 2.0f, a = a0 + pos * (a1 - a0); juce::Path back, v; back.addCentredArc (cx, cy, r, r, 0, a0, a1, true); v.addCentredArc (cx, cy, r, r, 0, a0, a, true); g.setColour (t.deep); g.strokePath (back, juce::PathStrokeType (4)); g.fillEllipse (juce::Rectangle<float> (r * 1.2f, r * 1.2f).withCentre ({ cx, cy }));
    g.setColour (t.gold); g.strokePath (v, juce::PathStrokeType (4)); g.setColour (s.isMouseOverOrDragging() ? t.gold : t.ink); g.drawLine (cx + std::sin (a) * r * 0.3f, cy - std::cos (a) * r * 0.3f, cx + std::sin (a) * r * 0.85f, cy - std::cos (a) * r * 0.85f, 3);
}
void Look::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider::SliderStyle style, juce::Slider& s) { if (style == juce::Slider::LinearBar) { const auto b = s.getLocalBounds().toFloat().reduced (0.5f); g.setColour (t.deep); g.fillRoundedRectangle (b, 3); g.setColour (t.line); g.drawRoundedRectangle (b, 3, 1); return; } const float cy = y + h / 2.0f; g.setColour (t.deep); g.fillRect ((float) x, cy - 2.5f, (float) w, 5.0f); g.setColour (s.isEnabled() ? t.gold : t.line); g.fillRect ((float) x, cy - 2.5f, pos - x, 5.0f); g.fillRect (pos - 3.5f, cy - 6.5f, 7.0f, 13.0f); }
static juce::TextLayout tipText (const Theme& t, const juce::String& s) { juce::AttributedString a; a.append (s, t.text (15), t.ground); juce::TextLayout l; l.createLayout (a, 330); return l; }
juce::Rectangle<int> Look::getTooltipBounds (const juce::String& s, juce::Point<int> at, juce::Rectangle<int> area) { const auto l = tipText (t, s); const int w = (int) std::ceil (l.getWidth()) + 18, h = (int) std::ceil (l.getHeight()) + 12; return juce::Rectangle<int> (at.x + 12, at.y + 18, w, h).constrainedWithin (area); }
void Look::drawTooltip (juce::Graphics& g, const juce::String& s, int w, int h) { g.fillAll (t.gold); tipText (t, s).draw (g, { 9, 6, w - 18.0f, h - 12.0f }); }

// ---------------------------------------------------------------- the house
HouseView::HouseView (MusicProcessor& p, int house) : proc (p), which (house), t (Theme::of (house)), pic (mp::pictureOf (house)) { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
void HouseView::frame()
{
    proc.player().look (pic->house(), serial); pic->running = proc.runs(); pic->beats = proc.beat(); if (which == 1) pic->pace = juce::roundToInt (proc.value ("pace")); for (int i = 0; i < mp::kParts; ++i) pic->glows[i] = juce::jmax (pic->glows[i], proc.glow (i)); pic->frame (juce::Time::getMillisecondCounterHiRes());
    juce::Image::BitmapData d (image, juce::Image::BitmapData::writeOnly); const auto* s = pic->lo.d.data(); for (int y = 0; y < 246; ++y) { auto* o = reinterpret_cast<juce::PixelARGB*> (d.getLinePointer (y)); for (int x = 0; x < 410; ++x, s += 4) o[x] = juce::PixelARGB (255, s[0], s[1], s[2]); } repaint();
}
void HouseView::paint (juce::Graphics& g)
{
    const auto& info = mp::infoOf (which); const auto dark = t.deep.darker (0.4f); g.setImageResamplingQuality (juce::Graphics::lowResamplingQuality); g.drawImage (image, getLocalBounds().toFloat());
    const auto cf = t.face == 0 ? Theme::pixel (16) : t.text (13, true); auto cap = [&] (const juce::String& s, float x, float y, int side) { const float w = widthOf (cf, s) + 10; juce::Rectangle<float> r (side == 1 ? x - w : side == 2 ? x - w / 2 : x, y - 8.5f, w, 17); g.setColour (dark.withAlpha (0.76f)); g.fillRect (r); g.setColour (t.ink); g.setFont (cf); g.drawText (s, r, juce::Justification::centred, false); };
    static constexpr int floorY[6] = { 98, 98, 164, 164, 230, 230 }; for (int i = 0; i < 6; ++i) cap (info.rooms[i], i % 2 ? 772.0f : 48.0f, (floorY[i] - 62) * 2 + 11.0f, i % 2);
    { const juce::String a = "Bar " + juce::String (juce::jmax (1, pic->bar())), b = str (pic->key()); const auto f = t.face == 0 ? Theme::pixel (19) : t.text (16, true); g.setFont (f); const float w = juce::jmax (widthOf (f, a), widthOf (f, b)); g.setColour (dark.withAlpha (0.55f)); g.fillRoundedRectangle (6, 5, w + 12, 41, 3); g.setColour (juce::Colours::white); g.drawText (a, 12, 7, 160, 18, juce::Justification::left); g.setColour (t.gold); g.drawText (b, 12, 25, 160, 18, juce::Justification::left); }
    juce::String title = str (pic->title()); if (which == 0) { const double q = proc.hostHasTempo() ? proc.houseTempo() / juce::jmax (1.0, proc.tempo()) : 1.0; title << ", " << juce::roundToInt (proc.houseTempo()) << " BPM" << (q > 1.9 ? " (2:1)" : q > 1.2 ? " (4:3)" : q > 0.9 ? "" : q > 0.6 ? " (2:3)" : " (1:2)"); }
    if (title.isNotEmpty()) cap (title, 410, 58, 2); if (! pic->running) cap ("Start the DAW, or press Play", 410, 36, 2);
    if (chosen < 4) { const auto f = pic->figure (chosen); const float x = std::round (f.x) * 2, y = (f.y - f.head) * 2 - 14; g.setColour (t.gold); g.fillRect (x - 6, y, 12.0f, 4.0f); g.fillRect (x - 2, y + 4, 4.0f, 4.0f); }
    std::vector<juce::Rectangle<float>> used; const auto bf = Theme::pixel (17);
    for (int i = 0; i < pic->figures(); ++i)
    {
        const auto f = pic->figure (i); if (! f.here || ! f.talks) continue; const auto s = str (f.say); const float w = widthOf (bf, s) + 16; juce::Rectangle<float> b (juce::jlimit (4.0f, 816.0f - w, f.x * 2 - w / 2), juce::jmax (4.0f, (f.y - f.head) * 2 - 34), w, 21);
        for (int k = 0; k < 6; ++k) for (auto& q : used) if (q.expanded (3).intersects (b)) b.setY (q.getY() - 26); b.setY (juce::jmax (3.0f, b.getY())); used.push_back (b);
        g.setColour (dark); g.fillRect (b.expanded (2)); g.setColour (f.mad ? juce::Colour (0xffffd2c6) : f.kind == 2 || f.kind == 3 ? t.gold : f.kind == 1 ? juce::Colour (0xffd9f3ff) : juce::Colours::white); g.fillRect (b); g.fillRect (juce::jlimit (b.getX() + 4, b.getRight() - 8, f.x * 2 - 2), b.getBottom(), 4.0f, 6.0f); g.setColour (dark); g.setFont (bf); g.drawText (s, b, juce::Justification::centred, false);
    }
    if (const auto o = str (pic->offered()); o.isNotEmpty() && pic->running) { cap (o, 410, 450, 2); cap ("Click someone to give them this card", 410, 470, 2); }
    if (const auto c = pic->card(); c.on && pic->running)
    {   // a card that's just been turned over: out of somebody's hand, round, and large enough to read from across the room
        const float W = 350, H = 124, sx = juce::jmax (0.02f, std::abs (c.turn)) * c.size, x = c.x * 2, y = c.y * 2; const auto paper = juce::Colour (0xfffbfaf4);
        if (c.size > 0.3f) { juce::Path tail; const float side = c.fy > c.y ? 1.0f : -1.0f, ex = juce::jlimit (x - W * sx * 0.38f, x + W * sx * 0.38f, c.fx * 2); tail.addTriangle (ex - 11, y + side * (H * c.size / 2 - 3), ex + 11, y + side * (H * c.size / 2 - 3), c.fx * 2, c.fy * 2); g.setColour (paper.withAlpha (0.92f)); g.fillPath (tail); }
        juce::Graphics::ScopedSaveState keep (g); g.addTransform (juce::AffineTransform::scale (sx, c.size).translated (x, y)); const juce::Rectangle<float> r (-W / 2, -H / 2, W, H); g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillRoundedRectangle (r.translated (5, 6), 9);
        if (c.turn < 0) { g.setColour (juce::Colour (0xff15191c)); g.fillRoundedRectangle (r, 9); g.setColour (paper); g.drawRoundedRectangle (r.reduced (9), 5, 3); g.drawEllipse (r.withSizeKeepingCentre (46, 46), 4); }
        else { g.setColour (paper); g.fillRoundedRectangle (r, 9); g.setColour (juce::Colour (0xff2f7a76)); g.setFont (t.text (16, true)); g.drawText (str (c.head), r.withHeight (30).translated (0, 6), juce::Justification::centred, false); g.fillRect (-30.0f, -H / 2 + 35, 60.0f, 1.5f); g.setColour (juce::Colour (0xff15191c)); g.setFont (t.text (23)); g.drawFittedText (str (c.text), r.withTrimmedTop (36).reduced (22, 6).toNearestInt(), juce::Justification::centred, 3, 0.9f); }
    }
}
void HouseView::mouseUp (const juce::MouseEvent& e)
{
    const float x = e.position.x / 2, y = e.position.y / 2; if (const int k = pic->click (x, y); k >= 0) { if (onAsk) onAsk (k); return; }
    int best = 4; float d = 24; for (int i = 0; i < 4; ++i) { const auto f = pic->figure (i); const float q = std::hypot (f.x - x, f.y - 16 - y); if (q < d) { d = q; best = i; } } if (const int k = pic->offer(); k >= 0 && best < 4 && pic->running) { if (onGive) onGive (k, best); return; } if (onPick) onPick (best == chosen ? 4 : best);
}

// ---------------------------------------------------------------- on-screen keys, C2 to B3
static constexpr int kWhite[7] = { 0, 2, 4, 5, 7, 9, 11 };
int MusicEditor::Keys::noteAt (juce::Point<float> p) const
{
    const float w = getWidth() / 14.0f; if (p.y < getHeight() * 0.6f) for (int o = 0; o < 2; ++o) for (int i : { 0, 1, 3, 4, 5 }) { const float x = (o * 7 + i + 1) * w; if (std::abs (p.x - x) < w * 0.33f) return 48 + o * 12 + kWhite[i] + 1; }
    const int i = juce::jlimit (0, 13, (int) (p.x / w)); return 48 + i / 7 * 12 + kWhite[i % 7];
}
void MusicEditor::Keys::paint (juce::Graphics& g)
{
    const float w = getWidth() / 14.0f, h = (float) getHeight();
    for (int i = 0; i < 14; ++i) { const int n = 48 + i / 7 * 12 + kWhite[i % 7]; g.setColour (n == down ? t.gold : t.ink); g.fillRect (i * w, 0.0f, w - 1, h); if (i % 7 == 0) { g.setColour (t.ground); g.setFont (t.text (12, true)); g.drawText ("C" + juce::String (2 + i / 7), juce::Rectangle<float> (i * w, h - 18, w, 16), juce::Justification::centred, false); } }
    for (int o = 0; o < 2; ++o) for (int i : { 0, 1, 3, 4, 5 }) { const int n = 48 + o * 12 + kWhite[i] + 1; g.setColour (juce::Colours::black); const juce::Rectangle<float> r ((o * 7 + i + 1) * w - w * 0.33f, 0, w * 0.66f, h * 0.6f); g.fillRect (r); g.setColour (n == down ? t.gold : t.deep.brighter (0.06f)); g.fillRect (r.reduced (1.5f, 0).withTrimmedBottom (2)); }
}
void MusicEditor::Keys::mouseDown (const juce::MouseEvent& e) { down = noteAt (e.position); hit (down); repaint(); }
void MusicEditor::Keys::mouseDrag (const juce::MouseEvent& e) { if (! getLocalBounds().toFloat().contains (e.position)) return; const int n = noteAt (e.position); if (n != down) { down = n; hit (n); repaint(); } }

// ---------------------------------------------------------------- relay
MusicEditor::RelayPage::RelayPage (MusicEditor& x, const Theme& th) : e (x), t (th), from()
{
    for (int i = 0; i < 5; ++i) { addChildComponent (who[i]); who[i].onClick = [this, i] { e.proc.setRelay (true, i, e.proc.relayHouse()); refresh(); }; who[i].setBounds (210 + i * 153, 300, 144, 64); }
    addAndMakeVisible (from); from.setTooltip ("Which house to listen to, if this project has more than one."); from.setBounds (210, 412, 372, 34); from.onChange = [this] { if (from.getSelectedId() > 0) e.proc.setRelay (true, e.proc.relayWho(), from.getSelectedId() == 1000 ? 0 : from.getSelectedId()); refresh(); };
    addAndMakeVisible (back); back.setButtonText ("Be a house again"); back.setTooltip ("Turn this copy back into a normal house with its own people."); back.setBounds (786, 412, 180, 34); back.onClick = [this] { e.proc.setRelay (false, 0, 0); e.timerCallback(); }; refresh();
}
void MusicEditor::RelayPage::refresh()
{
    style = e.proc.heardStyle(); const auto& info = mp::infoOf (style); for (int i = 0; i < 5; ++i) { const bool has = i < 4 || style == 0; who[i].setVisible (has); if (has) { who[i].setButtonText (i < 4 ? juce::String (info.people[i]) + "\n" + info.plays[i] : juce::String ("Mic\nA note for each word")); who[i].setTooltip ("Send only " + MusicProcessor::partName (style, i) + "'s notes from this copy."); } who[i].setToggleState (e.proc.relayWho() == i, juce::dontSendNotification); }
    from.clear (juce::dontSendNotification); from.addItem ("The first house it finds", 1000); for (int i : HouseBus::list()) from.addItem ("House " + juce::String (i), i); from.setSelectedId (e.proc.relayHouse() ? e.proc.relayHouse() : 1000, juce::dontSendNotification); if (from.getSelectedId() == 0) from.setText ("House " + juce::String (e.proc.relayHouse()) + " (not open)", juce::dontSendNotification); repaint();
}
void MusicEditor::RelayPage::paint (juce::Graphics& g)
{
    g.fillAll (t.ground); g.setColour (t.panel); g.fillRoundedRectangle (170, 120, 840, 480, 6); g.setColour (t.gold); g.setFont (t.head (36)); g.drawText ("Relay", 210, 146, 400, 40, juce::Justification::left); g.setColour (t.soft); g.setFont (t.text (15)); g.drawText ("Music People " MUSIC_VERSION, 766, 146, 200, 40, juce::Justification::right);
    g.setColour (t.ink); g.setFont (t.text (18)); g.drawMultiLineText ("This copy makes no sound. It listens to a house on another track and sends one person's notes on, so they can drive any instrument.", 210, 214, 750, juce::Justification::left, 4); g.setFont (t.text (16, true)); g.drawText ("Who to pass on", 210, 272, 300, 22, juce::Justification::left); g.drawText ("Listening to", 210, 386, 300, 22, juce::Justification::left);
    const auto n = HouseBus::list().size(); g.setColour (n ? t.soft : t.hot); g.setFont (t.text (16)); g.drawMultiLineText (n ? "In Live: on the track with your synth, set MIDI From to this track, pick " JucePlugin_Name " in the box below it, and set Monitor to In." : "There's no house open in this project yet. Add " JucePlugin_Name " to another track.", 210, 490, 750, juce::Justification::left, 4);
}

// ---------------------------------------------------------------- the page
MusicEditor::Page::Page (MusicEditor& x, int house) : e (x), proc (x.proc), which (house), info (mp::infoOf (house)), t (Theme::of (house)), look (t), view (x.proc, house), keys (t)
{
    setLookAndFeel (&look); setBounds (0, 0, kW, kH);
    auto add = [this] (juce::Component& c, int px, int y, int w, int h) { addAndMakeVisible (c); c.setBounds (px, y, w, h); };
    auto button = [&] (juce::TextButton& b, const juce::String& text, const juce::String& tip, int px, int y, int w, int h) { b.setButtonText (text); b.setTooltip (tip); add (b, px, y, w, h); };
    auto combo = [&] (juce::ComboBox& c, const juce::String& id, const juce::String& tip, int px, int y, int w, int h) { if (auto* q = dynamic_cast<juce::AudioParameterChoice*> (proc.params.getParameter (id))) c.addItemList (q->choices, 1); c.setTooltip (tip); add (c, px, y, w, h); ca.add (new juce::AudioProcessorValueTreeState::ComboBoxAttachment (proc.params, id, c)); };
    auto toggle = [&] (juce::TextButton& b, const juce::String& id) { b.setClickingTogglesState (true); ba.add (new juce::AudioProcessorValueTreeState::ButtonAttachment (proc.params, id, b)); };
    auto mine = [this] (const char* id) { return MusicProcessor::paramId (which, id); }; auto setting = [this] (const char* id) -> const mp::Setting& { return info.settings[(size_t) info.find (id)]; }; const juce::String nightly = juce::String (info.night).toLowerCase();

    // ---- top line: which house, playing, what kind of night
    { int px = 352; static constexpr int wide[mp::kHouses] = { 64, 82, 74, 56, 56, 74, 66, 76, 72, 54, 64 }; for (int i = 0; i < mp::kHouses; ++i) { button (style[i], juce::String::fromUTF8 (mp::infoOf (i).name), mp::infoOf (i).line, px, 11, wide[i], 32); px += wide[i] + (i < mp::kHouses - 1 ? -1 : 0); style[i].setConnectedEdges ((i > 0 ? juce::Button::ConnectedOnLeft : 0) | (i < mp::kHouses - 1 ? juce::Button::ConnectedOnRight : 0)); style[i].setToggleState (i == which, juce::dontSendNotification); style[i].onClick = [this, i] { proc.setStyle (i); }; } }
    button (play, "Play", "Runs the house when the DAW is stopped. When the DAW plays, the house follows it.", 16, 51, 62, 32); play.onClick = [this] { proc.setPlaying (! proc.isSelfPlaying()); };
    bpm.setSliderStyle (juce::Slider::LinearBar); bpm.setTextValueSuffix (" BPM"); bpm.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack); bpm.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack); bpm.setTooltip (juce::String (setting ("bpm").tip) + " Drag it, or double-click to type."); add (bpm, 84, 51, 92, 32); sa.add (new juce::AudioProcessorValueTreeState::SliderAttachment (proc.params, mine ("bpm"), bpm)); bpm.setNumDecimalPlacesToDisplay (0);
    for (int i = 0; i < (int) info.presets.size(); ++i) preset.addItem (info.presets[(size_t) i].name, i + 1); preset.setTooltip (info.presetTip); add (preset, 252, 51, 250, 32); preset.setSelectedId (1 + juce::roundToInt (proc.value ("house")), juce::dontSendNotification); preset.onChange = [this] { proc.setPreset (preset.getSelectedId() - 1); };
    combo (*picks.add (new juce::ComboBox()), mine ("key"), setting ("key").tip, 556, 51, 110, 32);
    seed.setEditable (false, true); seed.setFont (t.text (15)); seed.setJustificationType (juce::Justification::centred); seed.setColour (juce::Label::backgroundColourId, t.deep); seed.setColour (juce::Label::outlineColourId, t.line); seed.setTooltip ("The seed. The same seed always gives the same " + nightly + ", so a bounce matches what you heard. Double-click to type one."); add (seed, 720, 51, 76, 32); seed.onTextChange = [this] { const int v = seed.getText().retainCharacters ("0123456789").getIntValue(); if (v > 0) proc.setSeed ((uint32_t) v); };
    button (dice, "New", "Rolls a new seed: a different " + nightly + " with the same people, memories and requests.", 802, 51, 56, 32); dice.onClick = [this] { proc.setSeed ((uint32_t) juce::Random::getSystemRandom().nextInt (juce::Range<int> (1, 100000))); };
    button (night, info.night, "What they remember. Go on to the next " + nightly + ", see who gets on with whom, or wipe their memories.", 1000, 51, 164, 32); night.onClick = [this] { showNight(); };

    // ---- the row under it: what they're playing
    int px = 16; const auto lf = t.text (14, true); auto label = [&] (const juce::String& s) { const int w = (int) std::ceil (widthOf (lf, s)) + 8; labels.push_back ({ s, { px, 91, w, 30 } }); px += w; }; labels.push_back ({ juce::String ("Kind"), { 206, 51, 44, 32 } }); labels.push_back ({ juce::String (setting ("key").name), { 516, 51, 40, 32 } }); labels.push_back ({ juce::String ("Seed"), { 680, 51, 40, 32 } });
    for (auto& s : info.settings)
    {
        if (s.place != mp::inTop || std::strcmp (s.id, "key") == 0 || std::strcmp (s.id, "bpm") == 0) continue; const juce::String id (s.id);
        if (s.kind == mp::kFlag) { auto* b = flags.add (new juce::TextButton()); button (*b, s.name, s.tip, px, 91, 100, 30); toggle (*b, mine (s.id)); px += 110; continue; }
        label (s.name); auto* c = picks.add (new juce::ComboBox()); const int w = id == "canon" ? 330 : id == "music" ? 172 : id == "genre" ? 116 : 140;
        if (id == "music" || id == "canon")
        {   // number 6 of one collection has nothing to do with number 6 of the next, so these two are filled in by hand
            add (*c, px, 91, w, 30); c->setTooltip (s.tip); if (id == "music") { music = c; for (auto& m : mp::split (s.words)) c->addItem (str (m), c->getNumItems() + 1); c->onChange = [this] { proc.set (MusicProcessor::paramId (which, "canon"), 0); proc.set (MusicProcessor::paramId (which, "music"), (float) (music->getSelectedId() - 1)); pieces(); }; } else { piece = c; c->onChange = [this] { proc.set (MusicProcessor::paramId (which, "canon"), (float) (piece->getSelectedId() - 1)); }; }
        }
        else combo (*c, mine (s.id), s.tip, px, 91, w, 30);
        px += w + 12;
    }
    if (! info.wants.empty()) { label ("Ask for"); const int n = (int) info.wants.size(), w = (1164 - px + 4) / n; for (int i = 0; i < n; ++i) { auto* b = wants.add (new juce::TextButton()); button (*b, info.wants[(size_t) i].brief, juce::String ("Ask for ") + info.wants[(size_t) i].name + ". " + info.wantTip + " MIDI note " + juce::MidiMessage::getMidiNoteName (12 + i, true, true, 3) + ".", px + i * w, 91, w - 4, 30); b->onClick = [this, i] { ask (info.wantKind, i); }; } } else asideAt = { px + 4, 90, 1164 - px - 4, 32 };

    // ---- the house, and a card for each of them
    add (view, 16, kTop, 820, 492); view.setTooltip ("Click someone to talk to just them. Click them again to talk to everyone."); view.onPick = [this] (int i) { choose (i); }; view.onAsk = [this] (int k) { ask (k, 0, 15); }; view.onGive = [this] (int k, int i) { ask (k, 0, 1 << i); };
    for (int i = 0; i < 4; ++i)
    {
        const int y = kTop + i * 94; const juce::String n (info.people[i]), k (i); level[i].setSliderStyle (juce::Slider::LinearHorizontal); level[i].setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0); level[i].setTooltip (n + "'s level in the sound. It doesn't change the MIDI."); add (level[i], 1056, y + 6, 72, 20); sa.add (new juce::AudioProcessorValueTreeState::SliderAttachment (proc.params, mine (("lev" + k).toRawUTF8()), level[i])); level[i].setDoubleClickReturnValue (true, 72);
        button (mute[i], "M", "Mutes " + n + "'s own sound. The MIDI still goes out, so another instrument can take over.", 1132, y + 6, 24, 20); toggle (mute[i], mine (("mute" + k).toRawUTF8()));
    }

    // ---- ask
    for (int i = 0; i < 5; ++i) { button (who[i], i ? info.people[i - 1] : "Everyone", i ? "Requests go to " + juce::String (info.people[i - 1]) + ". From the DAW, that's MIDI channel " + juce::String (i + 1) + "." : juce::String ("Requests go to the whole house. From the DAW, that's MIDI channel 1."), i ? 198 + (i - 1) * 58 : 116, kLow + 8, i ? 55 : 79, 28); who[i].onClick = [this, i] { choose (i ? i - 1 : 4); }; }
    firm.setSliderStyle (juce::Slider::LinearHorizontal); firm.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0); firm.setRange (1, 127, 1); firm.setValue (80); firm.setTooltip ("How firmly you ask. Over 95 gets more of a yes, but it makes them cross."); add (firm, 502, kLow + 12, 62, 20);
    add (keys, 28, kLow + 50, 262, 112); keys.setTooltip (info.keysTip); keys.hit = [this] (int n) { ask (0, n); };
    for (int i = 0; i < (int) info.asks.size(); ++i) { const auto& a = info.asks[(size_t) i]; const auto n = juce::MidiMessage::getMidiNoteName (a.key, true, true, 3); auto* b = asks.add (new juce::TextButton()); button (*b, juce::String (a.name) + "\n" + n, juce::String (a.tip) + " MIDI note " + n + ".", 298 + (i < 8 ? i % 4 : 4) * 54, kLow + 50 + (i < 8 ? i / 4 : i - 8) * 58, 51, 54); b->onClick = [this, k = a.kind] { ask (k); }; }

    // ---- house rules: knobs first, then whatever isn't a knob
    int at = 0; for (auto& s : info.settings) if (s.place == mp::inRules && s.kind == mp::kKnob) { auto* k = knobs.add (new Knob()); k->what = &s; k->s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag); k->s.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0); k->s.setTooltip (s.tip); add (k->s, 594 + at % 4 * 67, kLow + 50 + at / 4 * 62, 63, 32); sa.add (new juce::AudioProcessorValueTreeState::SliderAttachment (proc.params, mine (s.id), k->s)); k->s.setDoubleClickReturnValue (true, s.def); k->s.onValueChange = [this] { repaint (584, kLow, 284, 232); }; ++at; }
    at = 0; for (auto& s : info.settings) if (s.place == mp::inRules && s.kind != mp::kKnob) { const int bx = 594 + at % 2 * 134, by = kLow + 166 + at / 2 * 31; if (s.kind == mp::kFlag) { auto* b = flags.add (new juce::TextButton()); button (*b, s.name, s.tip, bx, by, 130, 26); toggle (*b, mine (s.id)); } else combo (*picks.add (new juce::ComboBox()), mine (s.id), s.tip, bx, by, 130, 26); ++at; }

    // ---- out
    button (midi, "MIDI out", which >= 3 && which != 5 && which != 7 && which != 10 ? "Sends what they play as MIDI, on a channel for each person. Notes that lie between the piano's are sent with pitch bend, so set your synth's bend range to 2 semitones." : "Sends what they play as MIDI, on a channel for each person.", 888, kLow + 8, 80, 28); toggle (midi, "midi"); combo (send, "send", "Live squashes every channel into one. To drive a single synth there, choose one person here, or use a Relay for each.", 974, kLow + 8, 104, 28); for (int i = 0; i < 5; ++i) send.changeItemText (i + 2, "Only " + (i < 4 || which == 0 ? MusicProcessor::partName (which, i) : juce::String ("the mic"))); if (which != 0) send.setItemEnabled (6, false); send.setText (send.getItemText (send.getSelectedItemIndex()), juce::dontSendNotification);
    button (relay, "Relay...", "Turns this copy into a Relay: a silent copy on another track that passes on one person's MIDI. Made for Ableton Live.", 1084, kLow + 8, 68, 28); relay.onClick = [this] { proc.setRelay (true, 0, 0); };
    const int parts = which == 0 ? 5 : 4, step = parts == 5 ? 53 : 67; for (int i = 0; i < parts; ++i) { labels.push_back ({ MusicProcessor::partName (which, i), { 888 + i * step, kLow + 41, step - 2, 17 } }); combo (ch[i], "ch" + juce::String (i), MusicProcessor::partName (which, i) + "'s MIDI out channel." + (i == 4 ? " Each word has its own note, from C3 up." : ""), 888 + i * step, kLow + 60, step - 3, 26); }
    button (grab, "Last 64 bars as MIDI: drag, or click", "Drag onto a track for a MIDI file of the last 64 bars, one track each. Click to save it in Documents instead.", 888, kLow + 96, 264, 28); grab.go = [this] (bool d) { capture (d); };
    button (split, "Separate outs", "Sends each person to their own output and takes them out of the main mix, which keeps the echo and the room.", 888, kLow + 130, 128, 26); toggle (split, "split"); button (freely, "Run on freely", "Off: bar 33 is always the same bar 33. On: they carry on when the DAW loops or stops, so loops keep evolving, but a bounce won't repeat.", 1024, kLow + 130, 128, 26); toggle (freely, "free");
    button (forget, "Forget requests", "Everything you asked for is kept, so it happens again at the same bar. This clears it.", 888, kLow + 162, 264, 26); forget.onClick = [this] { proc.forgetRequests(); };
    choose (4); pieces();
}
MusicEditor::Page::~Page()
{
    setLookAndFeel (nullptr);
}
/** The second box lists whatever is in the collection the first one shows. */
void MusicEditor::Page::pieces()
{
    if (music == nullptr || piece == nullptr) return; const int m = juce::roundToInt (proc.value ("music")); const auto list = mp::goldbergPieces (m); const bool open = list.size() > 1;
    if (m != shownMusic) { shownMusic = m; music->setSelectedId (m + 1, juce::dontSendNotification); piece->clear (juce::dontSendNotification); for (auto& s : list) piece->addItem (str (s), piece->getNumItems() + 1); piece->setEnabled (open); }
    const int n = juce::roundToInt (proc.value ("canon")), id = open && n < (int) list.size() ? n + 1 : 1; if (piece->getSelectedId() != id) piece->setSelectedId (id, juce::dontSendNotification);
}
void MusicEditor::Page::choose (int i) { chosen = view.chosen = i; for (int j = 0; j < 5; ++j) who[j].setToggleState (j == (i == 4 ? 0 : i + 1), juce::dontSendNotification); repaint(); }
void MusicEditor::Page::say (const juce::String& s) { message = s; messageUntil = juce::Time::getMillisecondCounter() + 6000; repaint(); }
void MusicEditor::Page::ask (int kind, int note, int to) { if (! proc.runs()) { say (info.asleep); return; } proc.ask (kind, to >= 0 ? to : chosen == 4 ? 15 : 1 << chosen, note, (int) firm.getValue()); }
void MusicEditor::Page::showNight()
{
    const juce::String n = juce::String (info.night).toLowerCase(); juce::PopupMenu m; m.addSectionHeader (juce::String (info.night) + " " + juce::String (proc.player().night.load()));
    for (int i = 0; i < 4; ++i) for (int j = i + 1; j < 4; ++j) m.addItem (juce::String (info.people[i]) + " and " + info.people[j] + ": " + mp::feeling (view.picture().bond (i, j)), false, false, nullptr);
    m.addSeparator(); m.addItem ("Next " + n + ": new seed, same memories", [this, n] { proc.nextNight(); say ("A new " + n + ". They remember the last one."); }); m.addItem ("Wipe their memories", [this] { proc.forgetEverything(); say ("They've just met."); }); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (night).withParentComponent (&e));
}
void MusicEditor::Page::capture (bool drag)
{
    const auto folder = drag ? juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("Music People") : juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Strange Loop").getChildFile ("Music People"); const auto f = proc.writeCapture (folder);
    if (f == juce::File()) { say ("Nothing to save yet. Let them play first."); return; } if (drag) e.performExternalDragDropOfFiles ({ f.getFullPathName() }, false, &grab); else say ("Saved in Documents, Strange Loop, Music People");
}
void MusicEditor::Page::tick()
{
    view.frame(); auto& p = proc.player(); auto& pic = view.picture(); const bool host = proc.hostRuns(), own = proc.isSelfPlaying(), ownTempo = which == 0 && ! proc.hostHasTempo() && proc.value ("speed") > 0.5f; play.setButtonText (own ? "Stop" : "Play"); play.setToggleState (own, juce::dontSendNotification); play.setEnabled (! host); bpm.setEnabled (! proc.hostHasTempo() && ! ownTempo); bpm.setAlpha (bpm.isEnabled() ? 1.0f : 0.5f);
    if (! seed.isBeingEdited()) seed.setText (juce::String (p.seed.load()), juce::dontSendNotification); night.setButtonText (juce::String (info.night) + " " + juce::String (p.night.load())); const int kept = p.requests; forget.setButtonText (kept ? "Forget " + juce::String (kept) + (kept == 1 ? " request" : " requests") : "No requests kept"); forget.setEnabled (kept > 0);
    if (const int hs = 1 + juce::roundToInt (proc.value ("house")); preset.getSelectedId() != hs) preset.setSelectedId (hs, juce::dontSendNotification); const bool out = midi.getToggleState(); send.setEnabled (out); for (auto& c : ch) c.setEnabled (out); pieces();
    for (int i = 0; i < wants.size(); ++i) wants[i]->setToggleState (pic.want() == i, juce::dontSendNotification); for (int i = 0; i < asks.size(); ++i) asks[i]->setToggleState (pic.lit (info.asks[(size_t) i].kind), juce::dontSendNotification);
    if (message.isNotEmpty() && juce::Time::getMillisecondCounter() > messageUntil) message = {}; repaint (844, kTop, 320, 492); repaint (16, kLow + 166, 560, 60); if (! asideAt.isEmpty()) repaint (asideAt);
}
void MusicEditor::Page::paint (juce::Graphics& g)
{
    g.fillAll (t.ground); g.setColour (t.ink); const auto lf = Theme::of (0).text (18, true); g.setFont (lf); const float a = widthOf (lf, "Strange L"); g.drawText ("Strange L", 16, 12, 120, 30, juce::Justification::left, false); g.drawImage (e.logo, { 16 + a, 19.5f, 43, 15.5f }, juce::RectanglePlacement::stretchToFit); g.drawText ("p", juce::Rectangle<float> (16 + a + 44, 12, 20, 30), juce::Justification::left, false);
    g.setColour (t.gold);
    g.setFont (t.head (22)); g.drawText ("Music People", 170, 11, 134, 32, juce::Justification::left, false); { const float w = widthOf (t.head (22), "Music People"); g.setColour (t.soft); g.setFont (t.text (15)); g.drawText (MUSIC_VERSION, juce::Rectangle<float> (170 + w + 9, 12, 60, 32), juce::Justification::left, false); }
    auto& pic = view.picture(); g.setFont (t.text (14, true)); for (size_t i = 0; i < labels.size(); ++i) { const bool low = labels[i].at.getY() > 200; const int k = low ? (labels[i].at.getX() - 888) / (which == 0 ? 53 : 67) : 0; g.setColour (low ? k < 4 ? t.person[k] : t.gold : t.ink); g.drawText (labels[i].text, labels[i].at, juce::Justification::centredLeft, false); }
    if (! asideAt.isEmpty()) { g.setColour (t.soft); g.setFont (t.text (which >= 2 ? 15.0f : 13.5f)); g.drawFittedText (str (pic.aside()), asideAt, juce::Justification::centredLeft, 2, 0.9f); }
    for (int i = 0; i < 4; ++i)
    {
        const auto m = pic.mood (i); const float y = (float) kTop + i * 94, x = 844; const juce::Rectangle<float> b (x, y, 320, 88); g.setColour (t.panel); g.fillRoundedRectangle (b, 4); if (m.mad || chosen == i) { g.setColour (m.mad ? t.hot : t.gold); g.drawRoundedRectangle (b.reduced (1), 4, 2); }
        const auto nf = t.head (21); g.setFont (nf); g.setColour (t.person[i]); g.drawText (info.people[i], b.withTrimmedLeft (10).withTop (y + 5).withHeight (22), juce::Justification::left, false);
        g.setColour (t.soft); g.setFont (t.text (15)); g.drawText (str (pic.plays (i)), juce::Rectangle<float> (x + 17 + widthOf (nf, info.people[i]), y + 6, 120, 22), juce::Justification::left, false);
        g.setColour (t.ink); g.setFont (t.text (15.5f, true)); g.drawText (str (pic.status (i)), juce::Rectangle<float> (x + 10, y + 30, 300, 20), juce::Justification::left, true);
        // what they're playing, going round
        const auto s = pic.strip (i); const bool run = proc.runs(); const juce::Rectangle<float> r (x + 10, y + 54, 180, 26);
        if (s.steps) for (int k = 0; k < 16; ++k) { const float sx = x + 10 + k * 11, sy = y + 58; g.setColour (t.ground); g.fillRect (sx, sy, 9.0f, 20.0f); const float q = m.mad ? std::abs (std::sin (k * 7.3f + (float) pic.step() * 2.1f)) : s.v[k]; if (q > 0) { g.setColour (! m.sounding ? t.line : m.mad ? t.hot : k == s.now && run ? juce::Colours::white : t.person[i]); g.fillRect (sx, sy + 20 - 20 * q, 9.0f, 20 * q); } else if (m.sounding && run && k == s.now) { g.setColour (t.faded); g.fillRect (sx, sy + 18, 9.0f, 2.0f); } }
        else
        {
            g.setColour (t.deep); g.fillRect (r); g.setColour (t.line.withAlpha (0.35f)); if (which == 1) for (int k = 1; k < 6; ++k) g.fillRect (r.getX(), r.getY() + (float) k * r.getHeight() / 6, r.getWidth(), 1.0f);
            if (m.mad) { g.setColour (t.hot); juce::Path p; for (int k = 0; k <= 44; ++k) { const float a1 = r.getX() + r.getWidth() * (float) k / 44, b1 = r.getCentreY() + std::sin (k * 7.3f + (float) pic.step() * 2.1f) * r.getHeight() * 0.42f; if (k) p.lineTo (a1, b1); else p.startNewSubPath (a1, b1); } g.strokePath (p, juce::PathStrokeType (1.5f)); }
            else for (auto& q : s.marks) { const float mx = r.getX() + q.x * r.getWidth(), my = r.getBottom() - 4 - q.y * (r.getHeight() - 5); if (q.kind == 3) { g.setColour (t.gold); g.fillRect (mx, my - 1.5f, 1.5f, 6.0f); continue; } g.setColour (! m.sounding ? t.line : q.lit ? juce::Colours::white : t.person[i].withAlpha (q.kind == 2 ? 0.55f : q.kind ? 0.75f : 1.0f)); g.fillRect (mx, my, juce::jmax (1.5f, q.w * r.getWidth() - 1), 3.0f); }
            if (s.at >= 0 && ! m.mad) { g.setColour (t.gold.withAlpha (0.8f)); g.fillRect (r.getX() + s.at * (r.getWidth() - 1), r.getY(), 1.0f, r.getHeight()); }
        }
        g.setFont (t.text (13)); for (int k = 0; k < 2; ++k) { const float my = y + 55 + k * 13; g.setColour (t.ink); g.drawText (k ? "Cross" : "Bored", juce::Rectangle<float> (x + 200, my, 42, 13), juce::Justification::left, false); g.setColour (t.deep); g.fillRect (x + 244, my + 4, 66.0f, 6.0f); g.setColour (k ? t.hot : t.good); g.fillRect (x + 244, my + 4, 66 * juce::jlimit (0.0f, 1.0f, k ? m.cross : m.bored), 6.0f); }
    }
    const float dy = (float) kTop + 376; g.setColour (t.deep); g.fillRoundedRectangle (844, dy, 320, 116, 4); g.setColour (t.ink); g.setFont (t.head (18)); g.drawText ("House diary", juce::Rectangle<float> (854, dy + 4, 200, 20), juce::Justification::left, false); g.setFont (t.text (14)); const int first = juce::jmax (0, pic.diaryCount() - 5); for (int i = first; i < pic.diaryCount(); ++i) { const float y = dy + 25 + (i - first) * 17.5f; g.setColour (t.faded); g.drawText (juce::String (pic.diaryBar (i)), juce::Rectangle<float> (850, y, 30, 17), juce::Justification::right, false); g.setColour (pic.diaryLoud (i) ? t.person[0] : t.ink); g.drawFittedText (str (pic.diary (i)), juce::Rectangle<float> (888, y, 270, 17).toNearestInt(), juce::Justification::centredLeft, 1, 0.8f); }
    g.setColour (t.panel); g.fillRoundedRectangle (16.0f, (float) kLow, 560.0f, 232.0f, 4.0f); g.fillRoundedRectangle (584.0f, (float) kLow, 284.0f, 232.0f, 4.0f); g.fillRoundedRectangle (876.0f, (float) kLow, 288.0f, 232.0f, 4.0f); g.setFont (t.text (13.5f, true)); for (auto& l : labels) if (l.at.getY() > 100) { const int k = (l.at.getX() - 888) / (which == 0 ? 53 : 67); g.setColour (k < 4 ? t.person[k] : t.gold); g.drawText (l.text, l.at, juce::Justification::centredLeft, false); }
    g.setColour (t.ink); g.setFont (t.head (20)); g.drawText ("Ask them", 28, kLow + 10, 90, 24, juce::Justification::left, false); g.drawText ("House rules", 596, kLow + 6, 200, 24, juce::Justification::left, false); g.setFont (t.text (13.5f)); g.drawText ("Firmness", 438, kLow + 12, 62, 20, juce::Justification::left, false);
    g.setFont (t.text (14.5f)); g.setColour (message.isNotEmpty() ? t.gold : t.soft); const juce::String to (chosen == 4 ? "Everyone" : info.people[chosen]); g.drawFittedText (message.isNotEmpty() ? message : firm.getValue() > 95 ? "Shouting gets more of a yes, but it makes them cross." : to + " will make up their own mind. From the DAW, use MIDI channel " + juce::String (chosen == 4 ? 1 : chosen + 2) + ".", 28, kLow + 172, 536, 48, juce::Justification::centredLeft, 3);
    for (auto* k : knobs) { const auto b = k->s.getBounds(); g.setColour (t.ink); g.setFont (t.text (12.5f, true)); g.drawFittedText (k->what->name, b.translated (0, -16).withHeight (16).expanded (2, 0), juce::Justification::centred, 1, 0.8f); g.setColour (t.soft); g.setFont (t.text (12.5f)); g.drawFittedText (str (mp::valueText (*k->what, (float) k->s.getValue())), b.withY (b.getBottom()).withHeight (14).expanded (2, 0), juce::Justification::centred, 1, 0.8f); }
}

// ---------------------------------------------------------------- the window
MusicEditor::MusicEditor (MusicProcessor& p) : AudioProcessorEditor (p), proc (p)
{
    logo = juce::ImageCache::getFromMemory (BinaryData::strange_loop_mobius_png, BinaryData::strange_loop_mobius_pngSize); build(); const int w = proc.windowW;   // read first: setting the limits resizes the window to the smallest, and resized() would save that
    setResizable (true, true); getConstrainer()->setFixedAspectRatio ((double) kW / kH); setResizeLimits (kW / 2, kH / 2, kW * 2, kH * 2); setSize (w, w * kH / kW); timerCallback(); startTimerHz (40);
}
MusicEditor::~MusicEditor() { stopTimer(); tips = nullptr; setLookAndFeel (nullptr); page = nullptr; relayPage = nullptr; }
void MusicEditor::build()
{
    const int w = proc.style(); tips = nullptr; setLookAndFeel (nullptr); page = nullptr; relayPage = nullptr; look = std::make_unique<Look> (Theme::of (w)); setLookAndFeel (look.get()); built = w;
    if (proc.isRelay()) { relayPage = std::make_unique<RelayPage> (*this, Theme::of (w)); relayPage->setBounds (0, 0, kW, kH); addAndMakeVisible (*relayPage); } else { page = std::make_unique<Page> (*this, w); addAndMakeVisible (*page); } tips = std::make_unique<juce::TooltipWindow> (this, 600); if (getWidth() > 0) resized(); repaint();
}
void MusicEditor::resized() { const auto t = juce::AffineTransform::scale ((float) getWidth() / kW, (float) getHeight() / kH); if (page) page->setTransform (t); if (relayPage) relayPage->setTransform (t); if (page || relayPage) proc.windowW = getWidth(); }
void MusicEditor::timerCallback()
{
    if (juce::ModalComponentManager::getInstance()->getNumModalComponents() == 0 || built < 0) if (proc.style() != built || proc.isRelay() != (relayPage != nullptr)) build();
    if (relayPage) { static int c = 0; if (++c % 40 == 0 && ! relayPage->from.isPopupActive()) relayPage->refresh(); } else if (proc.style() == built) page->tick();
}
