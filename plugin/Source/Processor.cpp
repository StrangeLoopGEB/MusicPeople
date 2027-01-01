#include "Processor.h"
#include "Editor.h"
#include <BinaryData.h>
#include <mutex>
using mp::kParts; using mp::kHouses;
using APVTS = juce::AudioProcessorValueTreeState;

// ---------------------------------------------------------------- houses in this DAW
namespace
{
struct Registry { std::mutex m; std::vector<std::weak_ptr<HouseBus>> all; };
Registry& registry() { static Registry r; return r; }
bool taken (Registry& r, int id, const HouseBus* but) { for (auto& w : r.all) if (auto b = w.lock()) if (b.get() != but && b->id == id) return true; return false; }
void claim (const std::shared_ptr<HouseBus>& b, int id) { auto& r = registry(); const std::lock_guard<std::mutex> g (r.m); if (id > 0 && ! taken (r, id, b.get())) b->id = id; }
void unlist (const std::shared_ptr<HouseBus>& b, bool hide) { auto& r = registry(); const std::lock_guard<std::mutex> g (r.m); if (hide) b->id = 0; else if (b->id == 0) { int i = 1; while (taken (r, i, b.get())) ++i; b->id = i; } }
}
std::shared_ptr<HouseBus> HouseBus::open()
{
    auto& r = registry(); const std::lock_guard<std::mutex> g (r.m); r.all.erase (std::remove_if (r.all.begin(), r.all.end(), [] (auto& w) { return w.expired(); }), r.all.end());
    auto b = std::make_shared<HouseBus>(); int i = 1; while (taken (r, i, nullptr)) ++i; b->id = i; r.all.push_back (b); return b;
}
std::vector<int> HouseBus::list() { auto& r = registry(); const std::lock_guard<std::mutex> g (r.m); std::vector<int> v; for (auto& w : r.all) if (auto b = w.lock()) if (b->id > 0) v.push_back (b->id); std::sort (v.begin(), v.end()); return v; }
std::shared_ptr<HouseBus> HouseBus::find (int id) { auto& r = registry(); const std::lock_guard<std::mutex> g (r.m); std::shared_ptr<HouseBus> best; for (auto& w : r.all) if (auto b = w.lock()) if (b->id > 0 && (id ? b->id == id : ! best || b->id < best->id)) best = b; return best; }

// ---------------------------------------------------------------- set-up
juce::AudioProcessor::BusesProperties MusicProcessor::buses()
{
    auto b = BusesProperties().withOutput ("House", juce::AudioChannelSet::stereo(), true); static const char* const names[kParts] = { "First person", "Second person", "Third person", "Fourth person", "Mic or shore" };
    for (auto* n : names) b = b.withOutput (n, juce::AudioChannelSet::stereo(), false); return b;
}
APVTS::ParameterLayout MusicProcessor::layout()
{
    APVTS::ParameterLayout l; auto id = [] (const juce::String& s) { return juce::ParameterID (s, 1); }; juce::StringArray styles, ch, who { "Everyone", "Only the first person", "Only the second person", "Only the third person", "Only the fourth person", "Only the kitchen mic" }; for (int i = 0; i < kHouses; ++i) styles.add (juce::String::fromUTF8 (mp::infoOf (i).name)); for (int i = 1; i <= 16; ++i) ch.add (juce::String (i));
    l.add (std::make_unique<juce::AudioParameterChoice> (id ("style"), "House", styles, 0)); l.add (std::make_unique<juce::AudioParameterBool> (id ("free"), "Run on freely", false)); l.add (std::make_unique<juce::AudioParameterBool> (id ("split"), "Separate outputs", false)); l.add (std::make_unique<juce::AudioParameterBool> (id ("midi"), "MIDI out", true));
    l.add (std::make_unique<juce::AudioParameterChoice> (id ("send"), "MIDI out sends", who, 0)); static const char* const nth[kParts] = { "First person", "Second person", "Third person", "Fourth person", "Mic" }; for (int i = 0; i < kParts; ++i) l.add (std::make_unique<juce::AudioParameterChoice> (id ("ch" + juce::String (i)), juce::String (nth[i]) + " MIDI channel", ch, i + 1));
    for (int w = 0; w < kHouses; ++w)
    {
        const auto& info = mp::infoOf (w); auto group = std::make_unique<juce::AudioProcessorParameterGroup> (info.id, juce::String::fromUTF8 (info.name), " | ");
        for (auto& s : info.settings)
        {
            const auto i = id (paramId (w, s.id)); const juce::String n = juce::String::fromUTF8 (info.name) + ": " + s.name;
            if (s.kind == mp::kPick) { juce::StringArray c; for (auto& x : mp::split (s.words)) c.add (juce::String::fromUTF8 (x.c_str())); group->addChild (std::make_unique<juce::AudioParameterChoice> (i, n, c, (int) s.def)); } else if (s.kind == mp::kFlag) group->addChild (std::make_unique<juce::AudioParameterBool> (i, n, s.def > 0.5f)); else group->addChild (std::make_unique<juce::AudioParameterFloat> (i, n, juce::NormalisableRange<float> (s.lo, s.hi, 0.1f), s.def));
        }
        l.add (std::move (group));
    }
    return l;
}
MusicProcessor::MusicProcessor() : AudioProcessor (buses()), params (*this, nullptr, "MusicPeople", layout())
{
    auto p = [this] (const juce::String& n) { return params.getRawParameterValue (n); }; kStyle = p ("style"); kFree = p ("free"); kSplit = p ("split"); kMidi = p ("midi"); kSend = p ("send"); for (int i = 0; i < kParts; ++i) kCh[i] = p ("ch" + juce::String (i));
    const mp::Recordings rec { BinaryData::violin_ogg, BinaryData::violin_oggSize, BinaryData::viola_ogg, BinaryData::viola_oggSize, BinaryData::cello_ogg, BinaryData::cello_oggSize, BinaryData::keys_ogg, BinaryData::keys_oggSize, { { BinaryData::ravi_ogg, BinaryData::ravi_oggSize }, { BinaryData::otto_ogg, BinaryData::otto_oggSize }, { BinaryData::slainte_ogg, BinaryData::slainte_oggSize }, { BinaryData::piano_ogg, BinaryData::piano_oggSize }, { BinaryData::bass_ogg, BinaryData::bass_oggSize }, { BinaryData::jazz_ogg, BinaryData::jazz_oggSize }, { BinaryData::mud_ogg, BinaryData::mud_oggSize }, { BinaryData::metal_ogg, BinaryData::metal_oggSize } } }; for (int w = 0; w < kHouses; ++w) players[w] = mp::playerOf (w, rec);
    for (int w = 0; w < kHouses; ++w) { for (auto& s : mp::infoOf (w).settings) own[w].push_back (p (paramId (w, s.id))); players[w]->setSeed ((uint32_t) juce::Random::getSystemRandom().nextInt (juce::Range<int> (1, 100000))); players[w]->goTo (0); for (auto& r : pad[w].ring) r.assign ((size_t) Pad::kSize, 0.0f); }
    offs.reserve (512); heardQ.reserve (1024); in.ensureSize (8192); bus = HouseBus::open();
}
MusicProcessor::~MusicProcessor() { cancelPendingUpdate(); }
bool MusicProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    if (l.getMainOutputChannelSet() != juce::AudioChannelSet::stereo()) return false;
    for (int i = 1; i < l.outputBuses.size(); ++i) if (! l.outputBuses[i].isDisabled() && l.outputBuses[i] != juce::AudioChannelSet::stereo()) return false;
    return true;
}
int MusicProcessor::latencyOf (int w) const { return players[w]->builtInLatency(); }
void MusicProcessor::tellLatency() { int most = 0; for (int w = 0; w < kHouses; ++w) { const int l = latencyOf (w); late[w] = l; most = juce::jmax (most, l); } total = most; setLatencySamples (relay ? 0 : most); }
void MusicProcessor::prepareToPlay (double rate, int n)
{
    sr = rate; block = juce::jmax (32, n); for (int w = 0; w < kHouses; ++w) { players[w]->prepare (rate, block); pad[w].clear(); } work.setSize (12, juce::jmax (2048, block)); dying.setSize (12, juce::jmax (2048, block)); tellLatency(); std::fill (wheel, wheel + 17, 0); offs.clear(); heardQ.clear(); wasRunning = false; current = leaving = -1;
}
void MusicProcessor::Pad::run (juce::AudioBuffer<float>& b, int delay)
{
    delay = juce::jlimit (0, kSize - 1, delay); const int n = b.getNumSamples(), m = juce::jmin (12, b.getNumChannels()); if (delay == 0) return;
    for (int c = 0; c < m; ++c) { auto* x = b.getWritePointer (c); auto* r = ring[c].data(); int at = w; for (int i = 0; i < n; ++i) { r[at] = x[i]; x[i] = r[(at - delay) & (kSize - 1)]; at = (at + 1) & (kSize - 1); } } w = (w + n) & (kSize - 1);
}

// ---------------------------------------------------------------- playing
void MusicProcessor::release (juce::MidiBuffer& midi, int at) { for (auto& o : offs) midi.addEvent (juce::MidiMessage::noteOff (o.ch, o.note), at); offs.clear(); for (int c = 1; c <= 16; ++c) if (wheel[c]) { wheel[c] = 0; midi.addEvent (juce::MidiMessage::pitchWheel (c, 8192), at); } bus->gen.fetch_add (1); }
void MusicProcessor::send (juce::MidiBuffer& m, int at, int ch, int note, int vel, double offAt, float fine)
{
    // some scales have notes between the piano's, so the pitch wheel makes up the difference. It's only sent when it changes
    if (const int w = mp::wheelOf (fine); w != wheel[ch]) { wheel[ch] = w; m.addEvent (juce::MidiMessage::pitchWheel (ch, 8192 + w), at); }
    for (auto& o : offs) if (o.ch == ch && o.note == note) { m.addEvent (juce::MidiMessage::noteOff (ch, note), at); o = offs.back(); offs.pop_back(); break; }
    if (offs.size() >= offs.capacity()) return; m.addEvent (juce::MidiMessage::noteOn (ch, note, (juce::uint8) vel), at); offs.push_back ({ offAt, (uint8_t) ch, (uint8_t) note });
}
/** One house for one block, into b (twelve channels). `midi` is null for a house that's on its way out. */
void MusicProcessor::house (int w, juce::AudioBuffer<float>& b, juce::MidiBuffer* midi, const mp::Clock& c, bool main)
{
    auto& p = *players[w]; const int n = c.n; for (size_t i = 0; i < own[w].size(); ++i) p.value[i] = own[w][i]->load (std::memory_order_relaxed);
    p.split = kSplit->load() > 0.5f; const bool jumped = p.advance (c); if (jumped) { if (midi != nullptr) release (*midi, 0); }
    const double end = c.pos + n * c.per; auto sampleOf = [&] (double t) { return juce::jlimit (0, n - 1, (int) std::ceil ((t - c.pos) / c.per - 1e-3)); };
    if (c.run)
    {
        if (main) for (auto& s : p.soon) bus->put ({ s.due, s.len, bus->gen.load (std::memory_order_relaxed), s.who, s.note, s.vel, s.fine });
        const bool out = kMidi->load() > 0.5f; const int only = juce::roundToInt (kSend->load());
        for (size_t k = 0; k <= p.due.size(); ++k)
        {
            // finish notes first, so that a repeated note is let go before it's struck again
            const double due = k < p.due.size() ? c.pos + p.due[k].at * c.per : end;
            if (midi != nullptr) for (size_t i = 0; i < offs.size();) { if (offs[i].due <= due + 1e-9 && offs[i].due < end) { midi->addEvent (juce::MidiMessage::noteOff (offs[i].ch, offs[i].note), sampleOf (offs[i].due)); offs[i] = offs.back(); offs.pop_back(); } else ++i; }
            if (k == p.due.size()) break; const auto& d = p.due[k]; if (d.fx) continue; const int at = juce::jmin (d.at, n - 1);
            if (midi != nullptr && out && (only == 0 || only == d.who + 1)) send (*midi, at, 1 + juce::roundToInt (kCh[d.who]->load()), d.note, d.vel, d.ends, d.fine);
        }
    }
    b.clear(); float* o[kParts + 1][2]; for (int k = 0; k <= kParts; ++k) for (int ch = 0; ch < 2; ++ch) o[k][ch] = k == 0 || main ? b.getWritePointer (k * 2 + ch) : nullptr; p.mix (o, c); pad[w].run (b, total.load() - late[w].load());
}
void MusicProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd; const int n = buffer.getNumSamples(); in.clear(); in.swapWith (midi); midi.clear(); buffer.clear(); if (n == 0) return;
    // where are we?
    const int now = style(); if (now != current) { if (current >= 0) { leaving = current; fade = (int) (sr * 0.5); release (midi, 0); } if (leaving == now) leaving = -1; current = now; bus->style = now; } auto& p = *players[now];
    bool host = false; double pos = 0, bpm = 0; bool given = false; if (auto* ph = getPlayHead()) if (auto q = ph->getPosition()) { if (auto b = q->getBpm()) if (*b > 10) { bpm = *b; given = true; } if (q->getIsPlaying()) if (auto x = q->getPpqPosition()) { host = true; pos = *x * 4; } }
    if (! given) bpm = own[now][(size_t) p.info.find ("bpm")]->load(); mp::Clock c; c.n = n; c.own = ! host && selfPlay; c.freely = kFree->load() > 0.5f; for (size_t i = 0; i < own[now].size(); ++i) p.value[i] = own[now][i]->load (std::memory_order_relaxed); c.bpm = p.tempo (bpm, c.own); c.per = c.bpm / 15 / sr;
    hostPlaying = host; hostTempo = given; bpmNow = c.bpm; c.run = host; if (c.own) { if (! wasRunning && ! c.freely) selfPos = 0; c.run = true; pos = selfPos; selfPos += n * c.per; } else if (host) selfPlay = false; c.pos = pos;

    if (relay) { if (! wasRelay) { release (midi, 0); wasRelay = true; wasRunning = false; mp::Clock stop = c; stop.run = false; p.advance (stop); } relayBlock (midi, n, pos, c.per, host); return; }
    if (wasRelay) { release (midi, 0); wasRelay = false; }
    if (c.run) { bus->now = pos; bus->running = true; for (const auto m : in) { const auto msg = m.getMessage(); if (msg.isNoteOn() && p.heard.size() < p.heard.capacity()) p.heard.push_back ({ m.samplePosition, (uint8_t) msg.getChannel(), (uint8_t) msg.getNoteNumber(), msg.getVelocity() }); } } else if (wasRunning) bus->running = false;

    if (work.getNumSamples() < n) { work.setSize (12, n, false, false, true); dying.setSize (12, n, false, false, true); } juce::AudioBuffer<float> b (work.getArrayOfWritePointers(), 12, n); house (now, b, &midi, c, true);
    if (leaving >= 0)
    {   // the house they've just left is still ringing
        juce::AudioBuffer<float> d (dying.getArrayOfWritePointers(), 12, n); mp::Clock stop = c; stop.run = false; house (leaving, d, nullptr, stop, false); const float whole = (float) (sr * 0.5); for (int ch = 0; ch < 2; ++ch) { auto* to = b.getWritePointer (ch); auto* from = d.getReadPointer (ch); for (int i = 0; i < n; ++i) to[i] += from[i] * juce::jmax (0.0f, (float) (fade - i) / whole); } fade -= n; if (fade <= 0) { leaving = -1; }
    }
    for (int k = 0; k <= kParts; ++k) if (auto* x = getBus (false, k)) if (x->isEnabled()) { auto s = getBusBuffer (buffer, false, k); for (int ch = 0; ch < juce::jmin (2, s.getNumChannels()); ++ch) s.copyFrom (ch, 0, b, k * 2 + ch, 0, n); }
    songStep = p.songStep; beatRate = p.beatRate; heardBpm = c.run ? p.heardBpm : c.bpm; for (int k = 0; k < kParts; ++k) { if (p.glow[k] > glows[k].load()) glows[k] = p.glow[k]; p.glow[k] = 0; } wasRunning = c.run;
}
void MusicProcessor::relayBlock (juce::MidiBuffer& midi, int n, double pos, double per, bool run)
{
    const juce::SpinLock::ScopedTryLockType g (heardLock); if (! g.isLocked()) return;
    if (heard == nullptr || heard->id == 0 || heard.use_count() < 2) { if (! offs.empty()) release (midi, 0); heardQ.clear(); static thread_local int wait = 0; if (++wait % 40 == 1) triggerAsyncUpdate(); return; }
    auto& h = *heard; const auto w = h.wrote.load (std::memory_order_acquire); const auto gen = h.gen.load(); if (w - heardAt > HouseBus::kSize / 2) heardAt = w;
    if (gen != heardGen || (! run && ! h.running)) { for (auto& o : offs) midi.addEvent (juce::MidiMessage::noteOff (o.ch, o.note), 0); offs.clear(); heardQ.clear(); heardGen = gen; }
    while (heardAt != w) { const auto i = h.ring[heardAt++ % HouseBus::kSize]; if (i.gen == gen && i.who == relayPerson && heardQ.size() < heardQ.capacity()) heardQ.push_back (i); }
    if (! run) { if (! h.running) return; pos = h.now; }
    const double end = pos + n * per; auto sampleOf = [&] (double t) { return std::clamp ((int) std::ceil ((t - pos) / per - 1e-3), 0, n - 1); };
    for (;;)
    {
        int best = -1; double due = end; for (int i = 0; i < (int) heardQ.size(); ++i) if (heardQ[(size_t) i].due < due) { due = heardQ[(size_t) i].due; best = i; }
        for (size_t i = 0; i < offs.size();) { if (offs[i].due <= due + 1e-9 && offs[i].due < end) { midi.addEvent (juce::MidiMessage::noteOff (offs[i].ch, offs[i].note), sampleOf (offs[i].due)); offs[i] = offs.back(); offs.pop_back(); } else ++i; }
        if (best < 0) break; const auto i = heardQ[(size_t) best]; heardQ.erase (heardQ.begin() + best); if (due < pos - 2) continue; send (midi, sampleOf (due), 1, i.note, i.vel, i.due + i.len, i.fine); if (i.vel / 127.0f > glows[i.who].load()) glows[i.who] = i.vel / 127.0f;
    }
}
void MusicProcessor::handleAsyncUpdate() { auto b = HouseBus::find (relayFrom); const juce::SpinLock::ScopedLockType g (heardLock); if (b != heard) { std::swap (heard, b); heardAt = heard ? heard->wrote.load() : 0; heardGen = heard ? heard->gen.load() : 0; } }
int MusicProcessor::heardStyle() const { const juce::SpinLock::ScopedLockType g (heardLock); return heard ? heard->style.load() : style(); }

// ---------------------------------------------------------------- from the window
void MusicProcessor::set (const juce::String& id, float v) { if (auto* p = params.getParameter (id)) { p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 (v)); p->endChangeGesture(); } }
void MusicProcessor::setPreset (int i)
{
    const int w = style(); const auto& all = info().presets; i = juce::jlimit (0, (int) all.size() - 1, i); set (paramId (w, "house"), (float) i); const bool ground = w != 1 || value ("music") < 0.5f;
    for (auto& x : mp::split (all[(size_t) i].values, ',')) { const auto kv = mp::split (x.c_str(), '='); if (kv.size() == 2) set (paramId (w, kv[0].c_str()), kv[0] == "key" && ! ground ? 24.0f /* Pachelbel stays in D */ : juce::String (kv[1]).getFloatValue()); } player().again();
}
void MusicProcessor::setRelay (bool on, int who, int from) { relayPerson = juce::jlimit (0, kParts - 1, who); relayFrom = from; unlist (bus, on); relay = on; tellLatency(); handleAsyncUpdate(); changed(); }

juce::File MusicProcessor::writeCapture (const juce::File& folder)
{
    const int w = style(); auto k = player().keptNotes(); const int now = (int) std::floor (songStep.load()); k.erase (std::remove_if (k.begin(), k.end(), [now] (auto& e) { return e.at >= now + 1 || e.at < now - 1023; }), k.end()); if (k.empty()) return {}; std::stable_sort (k.begin(), k.end(), [] (auto& a, auto& b) { return a.at < b.at; });
    const int from = juce::jmax (0, (now + 1 + 15) / 16 * 16 - 1024), first = juce::jmax (from, (int) k.front().at / 16 * 16); juce::MidiFile f; f.setTicksPerQuarterNote (960);
    juce::MidiMessageSequence t; t.addEvent (juce::MidiMessage::tempoMetaEvent (juce::roundToInt (60000000.0 / bpmNow.load()))); t.addEvent (juce::MidiMessage::timeSignatureMetaEvent (4, 4)); f.addTrack (t);
    for (int part = 0; part < (w == 0 ? 5 : 4); ++part)
    {
        juce::MidiMessageSequence s; const int ch = 1 + juce::roundToInt (kCh[part]->load()); s.addEvent (juce::MidiMessage::textMetaEvent (3, partName (w, part))); double end[128] = {}; int openAt[128]; std::fill (openAt, openAt + 128, -1); std::vector<std::array<double, 4>> notes; int bent = 0;
        for (auto& e : k) if (e.who == part && e.at >= first) { const double a = (e.at - first) * 240, b = a + juce::jmax (0.05f, e.len) * 240; if (openAt[e.note] >= 0 && end[e.note] > a) notes[(size_t) openAt[e.note]][1] = a - 1; openAt[e.note] = (int) notes.size(); end[e.note] = b; notes.push_back ({ a, b, (double) e.note, (double) e.vel }); if (e.bend != bent) { bent = e.bend; s.addEvent (juce::MidiMessage::pitchWheel (ch, 8192 + bent), std::max (0.0, std::round (a) - 1)); } }
        for (auto& x : notes) if (x[1] > x[0]) { s.addEvent (juce::MidiMessage::noteOn (ch, (int) x[2], (juce::uint8) x[3]), std::round (x[0])); s.addEvent (juce::MidiMessage::noteOff (ch, (int) x[2]), std::round (juce::jmax (x[0] + 1, x[1]))); }
        s.sort(); s.updateMatchedPairs(); f.addTrack (s);
    }
    if (! folder.createDirectory()) return {};
    auto file = folder.getChildFile (juce::String ("Music People ") + juce::String::fromUTF8 (info().name) + " seed " + juce::String (player().seed.load()) + " bars " + juce::String (first / 16 + 1) + " to " + juce::String (now / 16 + 1) + ".mid"); file.deleteFile(); juce::FileOutputStream os (file); if (! os.openedOk() || ! f.writeTo (os, 1)) return {}; return file;
}

// ---------------------------------------------------------------- saved with the project
void MusicProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto xml = params.copyState().createXml(); xml->setAttribute ("version", 1); xml->setAttribute ("width", windowW); xml->setAttribute ("relay", relay.load()); xml->setAttribute ("relayWho", relayPerson.load()); xml->setAttribute ("relayHouse", relayFrom.load()); xml->setAttribute ("number", bus->id);
    for (int w = 0; w < kHouses; ++w) { auto* h = xml->createNewChildElement ("HOUSE"); h->setAttribute ("id", mp::infoOf (w).id); const auto s = players[w]->save(); h->setAttribute ("session", juce::MemoryBlock (s.data(), s.size()).toBase64Encoding()); }
    copyXmlToBinary (*xml, dest);
}
void MusicProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size); if (xml == nullptr || ! xml->hasTagName (params.state.getType())) return;
    while (auto* h = xml->getChildByName ("HOUSE")) { for (int w = 0; w < kHouses; ++w) if (h->getStringAttribute ("id") == mp::infoOf (w).id) { juce::MemoryBlock b; if (b.fromBase64Encoding (h->getStringAttribute ("session"))) players[w]->load (static_cast<const uint8_t*> (b.getData()), b.getSize()); } xml->removeChildElement (h, true); }
    windowW = juce::jlimit (590, 2360, xml->getIntAttribute ("width", 1180)); params.replaceState (juce::ValueTree::fromXml (*xml));
    if (! xml->getBoolAttribute ("relay")) claim (bus, xml->getIntAttribute ("number")); setRelay (xml->getBoolAttribute ("relay"), xml->getIntAttribute ("relayWho"), xml->getIntAttribute ("relayHouse"));
}
juce::AudioProcessorEditor* MusicProcessor::createEditor() { return new MusicEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MusicProcessor(); }
