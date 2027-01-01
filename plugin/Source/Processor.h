// Music People: the plug-in around the houses. Each house is an mp::Player; this gives it a DAW to live in:
// a playhead, MIDI in and out, separate outputs, Relays, and somewhere to be saved.
#pragma once
#include "player.h"
#include "picture.h"
#include <juce_audio_utils/juce_audio_utils.h>

/** Everything a house says, a sixteenth ahead of time, where any Relay in the same DAW can hear it.
    One writer (the house's audio thread), any number of readers. */
struct HouseBus
{
    struct Item { double due = 0, len = 0; uint32_t gen = 0; uint8_t who = 0, note = 0, vel = 0; float fine = 0; };   // times in sixteenths of the host's timeline
    static constexpr uint32_t kSize = 4096;
    std::array<Item, kSize> ring; std::atomic<uint32_t> wrote { 0 }, gen { 0 }; std::atomic<bool> running { false }; std::atomic<double> now { 0 }; std::atomic<int> style { 0 }; int id = 0;
    void put (const Item& i) { const auto w = wrote.load (std::memory_order_relaxed); ring[w % kSize] = i; wrote.store (w + 1, std::memory_order_release); }

    static std::shared_ptr<HouseBus> open();                              // a new house takes the lowest free number
    static std::vector<int> list();
    static std::shared_ptr<HouseBus> find (int id);                       // 0 = the first there is
};

class MusicProcessor : public juce::AudioProcessor, private juce::AsyncUpdater
{
public:
    MusicProcessor(); ~MusicProcessor() override;
    void prepareToPlay (double, int) override; void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; } bool producesMidi() const override { return true; } bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 15; }
    int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "House"; } void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override; void setStateInformation (const void*, int) override;

    // ---- for the window (message thread)
    static constexpr const char* prefix[mp::kHouses] = { "d_", "g_", "o_", "r_", "t_", "s_", "m_", "b_", "v_", "u_", "h_" };
    /** The id of a house's own setting among the DAW's parameters. */
    static juce::String paramId (int house, const char* setting) { return juce::String (prefix[house]) + setting; }
    int style() const { return juce::jlimit (0, mp::kHouses - 1, juce::roundToInt (kStyle->load())); } void setStyle (int s) { set ("style", (float) s); }
    mp::Player& player() const { return *players[(size_t) style()]; } const mp::Info& info() const { return mp::infoOf (style()); }
    float value (const char* setting) const { return params.getRawParameterValue (paramId (style(), setting))->load(); } void set (const juce::String& id, float v);
    void ask (int kind, int whoMask, int note, int vel) { player().ask (kind, whoMask, note, vel); }
    void setPreset (int);                                                 // knobs, key and tempo for one of the four kinds of house
    void setSeed (uint32_t s) { player().setSeed (s); changed(); } void nextNight() { player().nextNight(); changed(); } void forgetEverything() { player().forgetEverything(); changed(); } void forgetRequests() { player().forgetRequests(); changed(); }
    void setRelay (bool on, int who, int house); bool isRelay() const { return relay.load(); } int relayWho() const { return relayPerson.load(); } int relayHouse() const { return relayFrom.load(); } int heardStyle() const; int houseNumber() const { return bus ? bus->id : 0; }
    void setPlaying (bool b) { selfPlay = b; } bool isSelfPlaying() const { return selfPlay.load(); } bool runs() const { return hostRuns() || isSelfPlaying(); }
    bool hostRuns() const { return hostPlaying.load(); } double tempo() const { return bpmNow.load(); } double houseTempo() const { return heardBpm.load(); } double beat() const { return songStep.load() / 4 * beatRate.load(); } bool hostHasTempo() const { return hostTempo.load(); }
    /** The last 64 bars as a MIDI file: one track each, on the channels set for MIDI out. Empty if nothing has played. */
    juce::File writeCapture (const juce::File& folder);
    float glow (int who) { return glows[who].exchange (0.0f); }

    juce::AudioProcessorValueTreeState params;
    int windowW = 1180;
    static juce::String partName (int house, int part) { const auto& i = mp::infoOf (house); return part < 4 ? i.people[part] : i.fifth ? i.fifth : ""; }

private:
    struct Off { double due = 0; uint8_t ch = 0, note = 0; };
    /** Every house is made as late as the latest of them, so that changing house never changes what the DAW has to allow for. */
    struct Pad { static constexpr int kSize = 65536; std::vector<float> ring[12]; int w = 0; void run (juce::AudioBuffer<float>&, int delay); void clear() { for (auto& r : ring) std::fill (r.begin(), r.end(), 0.0f); } };
    static BusesProperties buses();
    juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void handleAsyncUpdate() override; void changed() { updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true)); }
    void release (juce::MidiBuffer& midi, int at);
    void send (juce::MidiBuffer& out, int at, int ch, int note, int vel, double offAt, float fine);
    void house (int which, juce::AudioBuffer<float>&, juce::MidiBuffer* midi, const mp::Clock&, bool main);
    void relayBlock (juce::MidiBuffer& midi, int n, double pos, double perSample, bool run);
    int latencyOf (int house) const; void tellLatency();

    std::unique_ptr<mp::Player> players[mp::kHouses]; std::vector<std::atomic<float>*> own[mp::kHouses]; Pad pad[mp::kHouses]; juce::AudioBuffer<float> work, dying;
    std::vector<Off> offs; int wheel[17] = {} /* where each channel's pitch wheel was left */; juce::MidiBuffer in; std::atomic<int> total { 0 }; std::atomic<int> late[mp::kHouses] {};
    double sr = 48000, selfPos = 0; int block = 512, current = -1, leaving = -1, fade = 0; bool wasRunning = false, wasRelay = false;
    std::atomic<bool> selfPlay { false }, hostPlaying { false }, hostTempo { false }; std::atomic<double> bpmNow { 120 }, songStep { 0 }, heardBpm { 120 }, beatRate { 1 }; std::atomic<float> glows[mp::kParts] {};
    std::shared_ptr<HouseBus> bus, heard; std::atomic<bool> relay { false }; std::atomic<int> relayPerson { 0 }, relayFrom { 0 }; mutable juce::SpinLock heardLock; uint32_t heardAt = 0, heardGen = 0; std::vector<HouseBus::Item> heardQ;
    std::atomic<float>*kStyle, *kFree, *kSplit, *kMidi, *kSend, *kCh[mp::kParts];
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MusicProcessor)
};
