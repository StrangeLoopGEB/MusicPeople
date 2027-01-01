// The houses as a web page sees them: one module with every player and every picture in it. The worker uses the first half and the page the second.
#include "../core/picture.h"
#include "../core/player.h"
#include <cstdlib>
#include <string>
#define API extern "C" __attribute__ ((visibility ("default")))
using namespace mp;
static constexpr int kMaxBlock = 2048, kOuts = kParts + 1;

// ---------------------------------------------------------------- playing
struct Seat { std::unique_ptr<Player> p; double pos = 0; bool held = false, was = false; std::vector<uint8_t> view; uint32_t seen = 0; };
static Seat gSeat[kHouses]; static Seat* S = nullptr; static double gRate = 48000, gInfo[20]; static float gOut[kOuts][2][kMaxBlock]; static Recordings gRec {}; static std::vector<uint8_t> gBytes; static std::vector<Kept> gKept; static bool gFree = false; static std::string gText;
static Player& P() { return *S->p; }
static void fetch() { S->view.resize ((size_t) P().houseBytes()); P().look (S->view.data(), S->seen); }

API void* mp_alloc (int n) { return std::malloc ((size_t) n); }
API void mp_bank (void* v, int vn, void* a, int an, void* c, int cn, void* k, int kn) { gRec.violin = v; gRec.violinBytes = vn; gRec.viola = a; gRec.violaBytes = an; gRec.cello = c; gRec.celloBytes = cn; gRec.keys = k; gRec.keysBytes = kn; }
API void mp_pack (int i, void* d, int n) { if (i >= 0 && i < Recordings::kPacks) gRec.band[i] = { d, n }; }
/** Everything after this is about house i. */
API void mp_use (int i) { S = &gSeat[i]; if (! S->p) { S->p = playerOf (i, gRec); S->p->prepare (gRate, kMaxBlock); } }
API float* mp_params() { return P().value; }
API void mp_free (int on) { gFree = on != 0; }
API void mp_rate (double r) { if (r == gRate) return; gRate = r; for (auto& s : gSeat) if (s.p) { const bool was = s.was || s.held; s.p->prepare (r, kMaxBlock); s.held = was; s.was = false; } }
/** Lighter filters for a slow phone. The place is kept. */
API void mp_quality (int q) { if (q == gLadderQuality) return; gLadderQuality = q; auto& s = gSeat[0]; if (s.p) { const bool was = s.was || s.held; s.p->prepare (gRate, kMaxBlock); s.held = was; s.was = false; } }
API float* mp_out (int part, int ch) { return gOut[part][ch]; }
API void mp_split (int on) { P().split = on != 0; }
API void mp_render (int n, int run, int parts)
{
    auto& p = P(); Clock c; c.n = n; c.own = true; c.freely = gFree; c.bpm = p.tempo (p.value[p.info.find ("bpm")], true); c.per = c.bpm / 15 / gRate; c.run = run != 0; if (run) { if (! S->was && ! gFree && ! S->held) S->pos = 0; S->held = false; c.pos = S->pos; S->pos += n * c.per; }
    p.advance (c); float* o[kOuts][2]; for (int k = 0; k < kOuts; ++k) for (int ch = 0; ch < 2; ++ch) { o[k][ch] = k == 0 || parts ? gOut[k][ch] : nullptr; if (k && parts) std::fill (gOut[k][ch], gOut[k][ch] + n, 0.0f); } p.mix (o, c); S->was = c.run;
}
API void mp_ask (int kind, int who, int note, int vel) { P().ask (kind, who, note, vel); }
API void mp_seed (uint32_t s) { P().setSeed (s); } API void mp_rebuild() { P().again(); } API void mp_next_night() { P().nextNight(); } API void mp_wipe() { P().forgetEverything(); } API void mp_forget() { P().forgetRequests(); }
/** Go to a bar, playing or not. */
API void mp_jump (int bar) { P().goTo (bar * 16); S->pos = bar * 16; S->held = true; S->was = false; }
/** Stop without losing the place, so that switching houses comes back to the same bar. */
API void mp_hold() { S->held = true; }
API const void* mp_house() { fetch(); return S->view.data(); } API int mp_house_size() { return P().houseBytes(); }
API double* mp_info() { auto& p = P(); const double bpm = p.tempo (p.value[p.info.find ("bpm")], true); const double v[] = { p.songStep, bpm, bpm * p.beatRate, p.beatRate, (double) p.serial.load(), (double) p.seed.load(), (double) p.night.load(), (double) p.requests.load() }; std::copy (v, v + 8, gInfo); for (int i = 0; i < kParts; ++i) { gInfo[8 + i] = p.glow[i]; p.glow[i] = 0; } gInfo[14] = S->pos; return gInfo; }
API int mp_save() { gBytes = P().save(); return (int) gBytes.size(); } API void* mp_saved() { return gBytes.data(); } API void* mp_room (int n) { gBytes.assign ((size_t) std::max (1, n), 0); return gBytes.data(); }
API int mp_load (int n) { return n > 0 && n <= (int) gBytes.size() && P().load (gBytes.data(), (size_t) n); }
API int mp_kept() { gKept = P().keptNotes(); return (int) gKept.size(); } API const void* mp_kept_data() { return gKept.data(); }

// ---------------------------------------------------------------- drawing
static std::unique_ptr<Picture> gPic[kHouses]; static Picture* V = nullptr; static std::vector<float> gData; static float gGlow[8], gFresh = 0;
static int put (std::string s) { gText = std::move (s); return (int) gText.size(); }
API const char* vw_text() { return gText.data(); }
API void vw_use (int i) { if (! gPic[i]) gPic[i] = pictureOf (i); V = gPic[i].get(); }
API void* vw_house() { return V->house(); } API int vw_house_size() { return V->bytes(); } API float* vw_glows() { return gGlow; } API void vw_pace (int p) { V->pace = p; }
API void* vw_frame (double ms, int running, double beat) { V->running = running != 0; V->beats = beat; for (int i = 0; i < 8; ++i) { V->glows[i] = std::max (V->glows[i], gGlow[i]); gGlow[i] = 0; } V->frame (ms); return V->lo.d.data(); }
/** Per figure: x, y, here, talks, mad, how tall, kind. */
API int vw_figures() { gData.clear(); const int n = V->figures(); for (int i = 0; i < n; ++i) { const auto f = V->figure (i); for (float x : { f.x, f.y, (float) f.here, (float) f.talks, (float) f.mad, (float) f.head, (float) f.kind }) gData.push_back (x); } return n; }
API float* vw_data() { return gData.data(); }
API int vw_say (int i) { return put (V->figure (i).say.s); } API int vw_status (int i) { return put (V->status (i).s); } API int vw_plays (int i) { return put (V->plays (i).s); } API int vw_key() { return put (V->key().s); } API int vw_title() { return put (V->title().s); } API int vw_aside() { return put (V->aside().s); }
API int vw_offer() { return V->offer(); } API int vw_offered() { return put (V->offered().s); }
/** On or not, x, y, size, turn, and whose hand it came from. The words are asked for apart. */
API int vw_card() { gData.clear(); const auto c = V->card(); for (float v : { (float) c.on, c.x, c.y, c.size, c.turn, c.fx, c.fy }) gData.push_back (v); return (int) gData.size(); } API int vw_card_text() { return put (V->card().text.s); } API int vw_card_head() { return put (V->card().head.s); }
API int vw_bar() { return V->bar(); } API int vw_step() { return V->step(); } API int vw_want() { return V->want(); } API int vw_lit (int kind) { return V->lit (kind); } API int vw_click (float x, float y) { return V->click (x, y); }
API int vw_diary_count() { return V->diaryCount(); } API int vw_diary (int i) { return put (V->diary (i).s); } API int vw_diary_info (int i) { return V->diaryBar (i) * 2 + V->diaryLoud (i); }
API float* vw_moods() { gData.clear(); for (int i = 0; i < 4; ++i) { const auto m = V->mood (i); for (float q : { m.bored, m.cross, (float) m.sounding, (float) m.mad }) gData.push_back (q); } return gData.data(); }
API int vw_bond (int i, int j) { return put (feeling (V->bond (i, j))); }
/** Steps: 1, now, sixteen heights. Otherwise 0, the playhead, then x, width, y, kind, lit for each mark. */
API int vw_strip (int i) { gData.clear(); const auto s = V->strip (i); gData.push_back (s.steps); gData.push_back (s.steps ? (float) s.now : s.at); if (s.steps) for (float v : s.v) gData.push_back (v); else for (auto& m : s.marks) for (float v : { m.x, m.w, m.y, (float) m.kind, (float) m.lit }) gData.push_back (v); return (int) gData.size(); }

// ---------------------------------------------------------------- the controls, for build_web.py to put in the page
static std::string quote (const char* s) { std::string o = "\""; for (; s && *s; ++s) { if (*s == '"' || *s == '\\') o += '\\'; o += *s; } return o + "\""; }
API int mp_describe()
{
    std::string j = "["; auto list = [] (const char* const* v, int n) { std::string o = "["; for (int i = 0; i < n; ++i) o += (i ? "," : "") + quote (v[i]); return o + "]"; }; auto num = [] (float v) { char b[24]; std::snprintf (b, sizeof b, "%g", v); return std::string (b); };
    for (int w = 0; w < kHouses; ++w)
    {
        const auto& n = infoOf (w); j += std::string (w ? "," : "") + "{\"id\":" + quote (n.id) + ",\"name\":" + quote (n.name) + ",\"line\":" + quote (n.line) + ",\"night\":" + quote (n.night) + ",\"asleep\":" + quote (n.asleep) + ",\"people\":" + list (n.people, 4) + ",\"plays\":" + list (n.plays, 4) + ",\"fifth\":" + quote (n.fifth) + ",\"rooms\":" + list (n.rooms, 6) + ",\"outs\":" + list (n.outs, n.parts() + 1) + ",\"wantKind\":" + std::to_string (n.wantKind) + ",\"wantTip\":" + quote (n.wantTip) + ",\"keysTip\":" + quote (n.keysTip) + ",\"presetTip\":" + quote (n.presetTip) + ",\"settings\":[";
        bool first = true; for (auto& s : n.settings) { j += std::string (first ? "" : ",") + "{\"id\":" + quote (s.id) + ",\"name\":" + quote (s.name) + ",\"kind\":" + std::to_string (s.kind) + ",\"place\":" + std::to_string (s.place) + ",\"lo\":" + num (s.lo) + ",\"hi\":" + num (s.hi) + ",\"def\":" + num (s.def) + ",\"words\":" + quote (s.words) + ",\"tip\":" + quote (s.tip) + "}"; first = false; }
        j += "],\"asks\":["; first = true; for (auto& a : n.asks) { j += std::string (first ? "" : ",") + "{\"name\":" + quote (a.name) + ",\"kind\":" + std::to_string (a.kind) + ",\"tip\":" + quote (a.tip) + "}"; first = false; } j += "],\"wants\":["; first = true; for (auto& a : n.wants) { j += std::string (first ? "" : ",") + "[" + quote (a.name) + "," + quote (a.brief) + "]"; first = false; } j += "],\"presets\":["; first = true; for (auto& a : n.presets) { j += std::string (first ? "" : ",") + "[" + quote (a.name) + "," + quote (a.values) + "]"; first = false; } j += "]";
        if (w == 1) { j += ",\"pieces\":["; for (int m = 0; m < 7; ++m) { j += m ? ",[" : "["; const auto l = goldbergPieces (m); for (size_t i = 0; i < l.size(); ++i) j += (i ? "," : "") + quote (l[i].c_str()); j += "]"; } j += "]"; } j += "}";
    }
    return put (j + "]");
}
