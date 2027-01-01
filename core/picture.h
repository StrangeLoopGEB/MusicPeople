// A house drawn at 410 x 246, and everything about it that a window or a page needs to put into words.
// Each house has its own picture.cpp. Neither the plug-in nor the page knows how any of them is drawn.
#pragma once
#include "pix.h"
#include <memory>
#include <vector>

namespace mp
{
/** Someone who might be speaking. The four come first, then any guests, then the animal. */
struct Figure { float x = 0, y = 0; bool here = false, talks = false, mad = false; int head = 32 /* how tall */, kind = 0 /* 0 one of the four, 1 a guest, 2 a guest singing, 3 the animal */; pix::String say; };
struct Mood { float bored = 0, cross = 0; bool sounding = false, mad = false; };
/** What goes on someone's card. steps: 16 bars. Otherwise a small score: marks of x, width, height (0 to 1), kind (0 theirs, 1 fainter, 2 faintest, 3 a playhead), and whether it's lit. */
struct Strip { bool steps = false; int now = -1; float v[16] = {}; float at = -1; struct Mark { float x, w, y; int kind; bool lit; }; std::vector<Mark> marks; };

/** A card being turned over, large enough to read. x, y: its middle. size: 1 is full size. turn: -1 shows the back, 1 the face, and between them it's edge on. fx, fy: whose hand it came from. */
struct Card { bool on = false; pix::String text, head; float x = 0, y = 0, size = 1, turn = 1, fx = 0, fy = 0; };

class Picture
{
public:
    virtual ~Picture() = default;
    pix::Image lo { 410, 246 }; bool running = false; double beats = 0; float glows[8] = {}; int pace = 1;
    virtual void* house() = 0; virtual int bytes() const = 0;                 // a plain copy of the house goes in here
    virtual void frame (double ms) = 0;                                       // moves everyone on and draws

    virtual int figures() const = 0; virtual Figure figure (int i) const = 0;
    virtual int bar() const = 0; virtual int step() const = 0; virtual pix::String key() const = 0;
    virtual pix::String title() const = 0;                                    // what the house is playing
    virtual pix::String status (int i) const = 0; virtual pix::String plays (int i) const = 0;
    virtual Mood mood (int i) const = 0; virtual float bond (int i, int j) const = 0; virtual Strip strip (int i) const = 0;
    virtual int diaryCount() const = 0; virtual int diaryBar (int i) const = 0; virtual bool diaryLoud (int i) const = 0; virtual pix::String diary (int i) const = 0;
    virtual pix::String aside() const { return {}; }                          // a line to go beside the choice of music
    virtual int want() const { return -1; }                                   // which of Info::wants is happening
    virtual bool lit (int askKind) const { (void) askKind; return false; }    // whether an ask button shows as on
    virtual int click (float x, float y) const { (void) x; (void) y; return -1; }   // the ask for whatever isn't a person there, or -1
    virtual int offer() const { return -1; }                                  // if you're holding something: the ask that hands it to whoever is clicked
    virtual pix::String offered() const { return {}; }                        // and what it is
    virtual Card card() const { return {}; }                                  // a card being turned over

protected:
    struct At { float x = -1, y = 0; };
    float takeGlow (int i) { const float g = glows[i]; glows[i] = 0; return g; }
    pix::Image bg { 410, 246 }; double t = 0, last = 0;
    double pass (double ms) { const double now = ms / 1000, dt = last > 0 ? std::clamp (now - last, 0.0, 0.1) : 0.0; last = now; t += dt; return dt; }
};
std::unique_ptr<Picture> dancePicture(); std::unique_ptr<Picture> goldbergPicture(); std::unique_ptr<Picture> obliquePicture(); std::unique_ptr<Picture> raviPicture(); std::unique_ptr<Picture> ottoPicture(); std::unique_ptr<Picture> slaintePicture(); std::unique_ptr<Picture> dreamPicture(); std::unique_ptr<Picture> beatnikPicture(); std::unique_ptr<Picture> vegaPicture(); std::unique_ptr<Picture> mudPicture(); std::unique_ptr<Picture> metalPicture();
inline std::unique_ptr<Picture> pictureOf (int i) { return i == 0 ? dancePicture() : i == 1 ? goldbergPicture() : i == 2 ? obliquePicture() : i == 3 ? raviPicture() : i == 4 ? ottoPicture() : i == 5 ? slaintePicture() : i == 6 ? dreamPicture() : i == 7 ? beatnikPicture() : i == 8 ? vegaPicture() : i == 9 ? mudPicture() : metalPicture(); }

inline const char* feeling (float b) { return b > 0.6f ? "best pals" : b > 0.2f ? "friends" : b > -0.2f ? "get along" : b > -0.6f ? "not keen" : "can't stand each other"; }
} // namespace mp
