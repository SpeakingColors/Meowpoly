// JUCE shell: hands MIDI, automation and the window over to the shared core.
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_opengl/juce_opengl.h>
#include "BinaryData.h"
#define PURR_IMPL
#include "../core/ui.h"
#include "Crew.h"
#include <atomic>
#include <memory>
#include <map>
using namespace purr;

// helper threads for big sounds. Only used when the system grants them the same priority as audio, so they can never hold it up
struct Helpers
{
    struct T : juce::Thread
    {
        purr::CrewPool& c; int i; Helpers& o; T (purr::CrewPool& q, int k, Helpers& h) : Thread ("MeowPoly voices"), c (q), i (k), o (h) {}
        void run() override { juce::ScopedNoDenormals nd; juce::WorkgroupToken token; c.work (i, [&] { juce::AudioWorkgroup g; { const juce::SpinLock::ScopedLockType l (o.wl); g = o.wg; } g.join (token); }); }
    };
    purr::CrewPool crew; juce::OwnedArray<T> th; juce::AudioWorkgroup wg; juce::SpinLock wl;
    ~Helpers() { close(); }
    void close() { crew.size.store (0); crew.quit(); for (auto* t : th) t->stopThread (2000); th.clear(); }
    void open (double sr, int block)
    {
        close(); const int n = juce::jlimit (0, 4, juce::SystemStats::getNumPhysicalCpus() - 1); if (n < 1) return; crew.open (0); int ok = 0;
        for (int i = 0; i < n; ++i) { auto* t = th.add (new T (crew, i, *this)); if (! t->startRealtimeThread (juce::Thread::RealtimeOptions{}.withPriority (8).withApproximateAudioProcessingTime (juce::jmax (32, block), sr > 0 ? sr : 48000.0))) { th.removeLast(); break; } ++ok; }
        crew.size.store (ok);
    }
};
struct Proc;
struct Par : juce::AudioProcessorParameterWithID
{
    int idx; std::atomic<float>& v;
    Par (int i, std::atomic<float>& a) : AudioProcessorParameterWithID (juce::ParameterID (pid (i), 1), pname (i)), idx (i), v (a) {}
    static juce::String pid (int i) { const juce::String fm = i < GB && i % NP >= P_FMX && i % NP < P_FMX + NOSC * NOSC ? "fm" : "";   /* hosts number controls by a hash of this text: "x11" and "vmo" gave the same number */ return i < GB ? juce::String::charToString ((juce::juce_wchar) ('a' + i / NP)) + "_" + fm + def (i).id.s : juce::String ("g_") + def (i).id.s; }
    static juce::String pname (int i) { return i < GB ? juce::String::charToString ((juce::juce_wchar) ('A' + i / NP)) + " " + def (i).name.s : juce::String (def (i).name.s); }
    float getValue() const override { return toN (def (idx), v.load (std::memory_order_relaxed)); }
    void setValue (float n) override { v.store (toV (def (idx), n), std::memory_order_relaxed); }
    float getDefaultValue() const override { return toN (def (idx), def (idx).def); }
    juce::String getLabel() const override { return {}; }
    int getNumSteps() const override { return stepped (def (idx)) ? (int) (def (idx).hi - def (idx).lo) + 1 : AudioProcessorParameter::getNumSteps(); }
    bool isDiscrete() const override { return stepped (def (idx)); }
    juce::String getText (float n, int) const override; juce::String getName (int n) const override;
    float getValueForText (const juce::String& t) const override;
    Proc* proc = nullptr; const whisker::FxParamSpec* spec() const;
};

// One step of a motion lane, so a DAW can draw or record the sequencer too
struct StepPar : juce::AudioProcessorParameterWithID
{
    int k; std::atomic<float>& v; bool gate() const { return (k / NSTEP) % NLANE == 0; } bool pitch() const { return (k / NSTEP) % NLANE == 1; }
    static juce::String nm (int k) { static const char* const l[] = { "Gate", "Pitch", "Lane A", "Lane B", "Lane C", "Lane D" }; return juce::String::charToString ((juce::juce_wchar) ('A' + k / NSTEP / NLANE)) + " Motion " + l[(k / NSTEP) % NLANE] + " Step " + juce::String (k % NSTEP + 1); }
    static juce::String id (int k) { return juce::String::charToString ((juce::juce_wchar) ('a' + k / NSTEP / NLANE)) + "_st" + juce::String ((k / NSTEP) % NLANE) + "_" + juce::String (k % NSTEP + 1); }
    StepPar (int i, std::atomic<float>& a) : AudioProcessorParameterWithID (juce::ParameterID (id (i), 1), nm (i)), k (i), v (a) {}
    float n (float x) const { return gate() ? x : x * .5f + .5f; } float getValue() const override { return juce::jlimit (0.f, 1.f, n (v.load (std::memory_order_relaxed))); } void setValue (float x) override { x = juce::jlimit (0.f, 1.f, x); v.store (gate() ? x : pitch() ? (float) juce::roundToInt ((x * 2 - 1) * 24) / 24 : x * 2 - 1, std::memory_order_relaxed); } float getDefaultValue() const override { return gate() ? 1.f : .5f; }
    juce::String getText (float x, int) const override { return gate() ? juce::String (juce::roundToInt (x * 100)) + "%" : pitch() ? juce::String (juce::roundToInt ((x * 2 - 1) * 24)) + " st" : juce::String (juce::roundToInt ((x * 2 - 1) * 100)) + "%"; } float getValueForText (const juce::String& t) const override { const float x = t.getFloatValue(); return juce::jlimit (0.f, 1.f, gate() ? x * .01f : pitch() ? x / 48 + .5f : x * .005f + .5f); }
};
// Which sound is loaded. Places 0 to 511 are for factory sounds, 512 and up for your own, so songs keep pointing at the right one
struct SoundPar : juce::AudioProcessorParameterWithID
{
    enum { USER = 512, N = USER + Ui::NU }; std::atomic<int> want { 1 }; std::function<juce::String (int)> name; SoundPar() : AudioProcessorParameterWithID (juce::ParameterID ("sound", 1), "Sound") {}
    float getValue() const override { return (float) want.load() / (N - 1); } void setValue (float x) override { want = juce::jlimit (0, N - 1, juce::roundToInt (x * (N - 1))); } float getDefaultValue() const override { return 1.f / (N - 1); } int getNumSteps() const override { return N; } bool isDiscrete() const override { return true; }
    juce::String getText (float x, int) const override { return name ? name (juce::jlimit (0, N - 1, juce::roundToInt (x * (N - 1)))) : juce::String(); } float getValueForText (const juce::String& t) const override { if (name) for (int i = 0; i < N; ++i) if (name (i).equalsIgnoreCase (t)) return (float) i / (N - 1); return (float) juce::jlimit (0, N - 1, t.getIntValue()) / (N - 1); }
    static int toUi (int k) { return k < USER ? k : NFACT + k - USER; } static int fromUi (int i) { return i < NFACT ? i : USER + i - NFACT; }
};

// The library of your own waves: every WAV in the waves folder. Shared by all copies of the plugin in a project.
struct WaveLib
{
    juce::StringArray names; std::map<juce::String, juce::File> files; bool done = false, busy = false;
    static WaveLib& get() { static WaveLib w; return w; }
    static juce::String shorten (juce::String n) { n = n.replaceCharacter ('\\', '/').removeCharacters ("\"|\r\n"); while (n.getNumBytesAsUTF8() > 47) n = n.substring (1); return n; }
    static WaveLib scan (const juce::File& d) { WaveLib w; auto l = d.findChildFiles (juce::File::findFiles, true, "*.wav"); l.sort(); for (auto& f : l) { if (w.names.size() >= Ui::NW) break; auto n = shorten (f.getRelativePathFrom (d).upToLastOccurrenceOf (".", false, false)); if (n.isEmpty() || w.files.count (n)) continue; w.files[n] = f; w.names.add (n); } w.done = true; return w; }
    void take (WaveLib&& w) { *this = std::move (w); for (int i = 0; i < names.size(); ++i) Ui::wname[i].clr().a (names[i].toRawUTF8()); }
};

struct Proc : juce::AudioProcessor, Host, private juce::Timer
{
    std::atomic<float> pv[NT], sv[NL * NLANE * NSTEP]; std::vector<Par*> pars; std::vector<StepPar*> spars; SoundPar* snd = nullptr; int sndNow = 1; std::atomic<int> uiPre { -1 }; int bank = 0; std::unique_ptr<Engine> E; std::unique_ptr<Ui> U; juce::CriticalSection nameLock; Str<40> name; Str<16> cat; std::atomic<bool> loadReq { false }, stateNew { false }, panicReq { false }; std::atomic<int> width { 1200 };
    struct Ev { int t, a; float x, y; }; juce::AbstractFifo fifo { 512 }; Ev evs[512]; Tele tele[3]; std::atomic<int> tw { 0 }; juce::SpinLock teleLock; juce::String files[Ui::NU]; std::function<void()> onReset; int lat = -1;
    juce::CriticalSection svc; struct Mine { juce::String name; std::shared_ptr<const UTab> t; }; Mine mine[NL][NOSC]; std::vector<std::pair<juce::uint32, std::shared_ptr<const UTab>>> old; std::map<juce::String, juce::MemoryBlock> emb; Str<48> uw[NL][NOSC]; std::unique_ptr<juce::FileChooser> chooser; int teleN = 0;

    Proc() : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true))
    {
        tab(); U = std::make_unique<Ui>(); memset (tele, 0, sizeof (tele)); U->host = this; U->init(); tele[0] = U->T;
        for (int i = 0; i < NT; ++i) { pv[i] = U->P.p[i]; auto* p = new Par (i, pv[i]); p->proc = this; pars.push_back (p); addParameter (p); }
        for (int i = 0; i < NL * NLANE * NSTEP; ++i) sv[i] = (&U->P.st[0][0][0])[i];
        addParameter (snd = new SoundPar()); snd->name = [this] (int k) -> juce::String { const int i = SoundPar::toUi (k); if (k < SoundPar::USER ? i >= NFACT : ! U->uon[i - NFACT]) return "(empty) " + juce::String (k); Str<40> n; Str<16> c; Ui::nameCat (i < NFACT ? FACT[i] : Ui::ustore[i - NFACT], n, c); return juce::String::fromUTF8 (n.s); };
        for (int i = 0; i < NL * NLANE * NSTEP; ++i) { auto* p = new StepPar (i, sv[i]); spars.push_back (p); addParameter (p); }
        name = U->P.name; cat = U->P.cat; loadUser(); loadFx(); E = std::make_unique<Engine>(); loadReq = true; startTimerHz (30);
    }
    ~Proc() override { stopTimer(); }
    JUCE_DECLARE_WEAK_REFERENCEABLE (Proc)
    // makes the effects and waves the sound asks for. Never on the audio thread
    // a DAW or a program change asked for another sound. Runs on the window thread, or right in the render when a DAW bounces offline
    void follow() { const int w = snd->want.load(); if (w == sndNow) return; const juce::ScopedLock k (svc); if (w == sndNow) return; sndNow = w; const int i = SoundPar::toUi (w); auto q = std::make_unique<Patch>(); if (w < SoundPar::USER ? i >= NFACT : ! U->uon[i - NFACT]) return; if (i < NFACT) loadFactory (i, *q); else if (! parse (Ui::ustore[i - NFACT], *q)) return; for (int j = 0; j < Ui::NKEEP; ++j) q->p[Ui::kg (j)] = pv[Ui::kg (j)]; for (int j = 0; j < NT; ++j) pv[j] = q->p[j]; for (int j = 0; j < NL * NLANE * NSTEP; ++j) sv[j] = (&q->st[0][0][0])[j]; { const juce::ScopedLock l (nameLock); for (int a = 0; a < NL; ++a) for (int o = 0; o < NOSC; ++o) uw[a][o] = q->uw[a][o]; name = q->name; cat = q->cat; } uiPre = i; service(); applyWaves(); loadReq = true; stateNew = true; if (! isNonRealtime()) updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true)); }
    void tellSound() { const int k = SoundPar::fromUi (U->curPre); if (k == sndNow && snd->want == k) return; sndNow = k; snd->want = k; snd->sendValueChangedMessageToListeners (snd->getValue()); }
    void timerCallback() override { follow(); service(); effectNames(); }
    void effectNames() { juce::uint32 h = 0; auto add = [&] (int i) { h = h * 131u + (juce::uint32) (int) pv[i].load (std::memory_order_relaxed); }; for (int i = 0; i < NRK; ++i) add (GB + G_RK + i * RN); for (int l = 0; l < NL; ++l) for (int i = 0; i < NINS; ++i) add (l * NP + P_INS + i * RN); if (h != nameH) { nameH = h; updateHostDisplay (ChangeDetails().withParameterInfoChanged (true)); } } juce::uint32 nameH = 0;
    void service() { const juce::ScopedLock l (svc); if (! E || E->env.eng == nullptr) return; E->service ([this] (int i) { return pv[i].load (std::memory_order_relaxed); }); const auto t = juce::Time::getMillisecondCounter(); old.erase (std::remove_if (old.begin(), old.end(), [t] (auto& o) { return t - o.first > 3000; }), old.end()); }
    static juce::File waveDir() { return dir().getChildFile ("waves"); }
    bool waveBytes (const juce::String& n, juce::MemoryBlock& m) { auto e = emb.find (n); if (e != emb.end()) { m = e->second; return true; } auto& w = WaveLib::get(); auto i = w.files.find (n); auto f = i != w.files.end() ? i->second : waveDir().getChildFile (n + ".wav"); return f.existsAsFile() && f.getSize() < 64000000 && f.loadFileAsData (m); }
    void applyWaves()
    {
        const juce::ScopedLock l (svc); for (int a = 0; a < NL; ++a) for (int o = 0; o < NOSC; ++o) { juce::String n; { const juce::ScopedLock k (nameLock); n = juce::String::fromUTF8 (uw[a][o].s); } auto& m = mine[a][o]; if (m.name != n || (n.isNotEmpty() && ! m.t)) { if (m.t) old.push_back ({ juce::Time::getMillisecondCounter(), m.t }); m.name = n; m.t = nullptr; if (n.isNotEmpty()) for (auto& r : mine) for (auto& q : r) if (&q != &m && q.name == n && q.t) m.t = q.t; juce::MemoryBlock b; if (! m.t && n.isNotEmpty() && waveBytes (n, b)) { RawWave r; if (readWav ((const u8*) b.getData(), b.getSize(), r)) m.t.reset (UTab::make (r, n.toRawUTF8())); if (m.t && b.getSize() < 12000000) emb[n] = b; } } if (E) E->ut[a][o].store (m.t.get(), std::memory_order_release); U->utb[a][o] = m.t.get(); }
    }
    void waves() override { { const juce::ScopedLock l (nameLock); for (int a = 0; a < NL; ++a) for (int o = 0; o < NOSC; ++o) uw[a][o] = U->P.uw[a][o]; } applyWaves(); updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true)); }
    bool folders() override { return true; }
    void rescan() { importWaves ({}); }
    void importWaves (juce::Array<juce::File> in)
    {
        auto& w = WaveLib::get(); if (w.busy) { U->say ("Still reading waves, one moment"); return; } w.busy = true; const juce::WeakReference<Proc> me (this);
        juce::Thread::launch ([in, me] { const auto d = waveDir(); d.createDirectory(); int ok = 0, no = 0; auto one = [&] (const juce::File& f, const juce::File& to) { juce::MemoryBlock b; RawWave r; if (f.getSize() < 64000000 && f.loadFileAsData (b) && readWav ((const u8*) b.getData(), b.getSize(), r)) { to.getParentDirectory().createDirectory(); if (f == to || f.copyFileTo (to)) { ++ok; return; } } ++no; }; for (auto& f : in) { if (f.isDirectory()) { for (auto& g : f.findChildFiles (juce::File::findFiles, true, "*.wav")) { if (ok >= Ui::NW) break; one (g, d.getChildFile (f.getFileName()).getChildFile (g.getRelativePathFrom (f))); } } else one (f, d.getChildFile (f.getFileName())); }
            auto r = std::make_shared<WaveLib> (WaveLib::scan (d)); juce::MessageManager::callAsync ([r, me, ok, no, any = ! in.isEmpty()] { WaveLib::get().take (std::move (*r)); if (auto* p = me.get()) { p->U->nw = WaveLib::get().names.size(); if (any) { juce::String t (ok); t << (ok == 1 ? " wave added" : " waves added"); if (no) t << ", " << no << " could not be read"; p->U->say (t.toRawUTF8()); p->applyWaves(); } } }); });
    }
    void waveAdd (int k) override
    {
        if (k == 2) { waveDir().createDirectory(); waveDir().revealToUser(); return; } if (k == 3) { chooser = std::make_unique<juce::FileChooser> ("Open a KORG multi/poly sound", juce::File::getSpecialLocation (juce::File::userDocumentsDirectory), "*.mpperf"); const juce::WeakReference<Proc> w (this); chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [w] (const juce::FileChooser& c) { if (auto* p = w.get()) if (c.getResult().existsAsFile()) p->openMp (c.getResult()); }); return; } chooser = std::make_unique<juce::FileChooser> (k ? "Pick a folder with WAV files" : "Pick WAV files", juce::File::getSpecialLocation (juce::File::userMusicDirectory), "*.wav"); const juce::WeakReference<Proc> me (this); chooser->launchAsync (k ? juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories : juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::canSelectMultipleItems, [me] (const juce::FileChooser& c) { if (auto* p = me.get()) if (! c.getResults().isEmpty()) p->importWaves (c.getResults()); });
    }
    // ----- files -----
    static juce::File dir() { return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile (
       #if JUCE_MAC
        "Application Support/"
       #endif
        "Studio 87/MeowPoly"); }
    void loadUser() { { auto old = dir().getSiblingFile ("Purrlyphony"); if (! dir().exists() && old.isDirectory()) old.copyDirectoryTo (dir()); } auto l = dir().getChildFile ("presets").findChildFiles (juce::File::findFiles, false, "*.purr"); l.sort(); auto j = juce::JSON::parse (dir().getChildFile ("settings.json")); auto pl = juce::JSON::parse (dir().getChildFile ("places.json")); auto put = [&] (const juce::File& f, int i) { if (f.getSize() >= Ui::UT) return false; auto s = f.loadFileAsString(); if (! s.containsChar ('|')) return false; s.copyToUTF8 (Ui::ustore[i], Ui::UT); U->uon[i] = true; files[i] = f.getFileName(); return true; }; juce::Array<juce::File> rest; for (auto& f : l) { const int i = (int) pl.getProperty (juce::Identifier ("s" + juce::String::toHexString (f.getFileName().hashCode64())), -1); if (i < 0 || i >= Ui::NU || U->uon[i] || ! put (f, i)) rest.add (f); } int i = 0; for (auto& f : rest) { while (i < Ui::NU && U->uon[i]) ++i; if (i >= Ui::NU) break; put (f, i); } if (rest.size()) places(); if (j.isObject()) { U->theme = juce::jlimit (0, 2, (int) j["theme"]); U->tips = (bool) j["bubbles"]; U->gpu = juce::jlimit (0, 2, (int) j["drawing"]); U->one = (bool) j["onecore"]; if (j.hasProperty ("textsize")) U->tsize = juce::jlimit (0, 2, (int) j["textsize"]); oneCore = U->one; } juce::MemoryBlock fr; if (frameFile().existsAsFile() && frameFile().getSize() < 8000000 && frameFile().loadFileAsData (fr)) U->frame.assign ((const char*) fr.getData(), fr.getSize()); }
    // which place each of your sounds sits in, so automation and program changes keep finding it
    void places() { auto* o = new juce::DynamicObject(); for (int i = 0; i < Ui::NU; ++i) if (U->uon[i] && files[i].isNotEmpty()) o->setProperty ("s" + juce::String::toHexString (files[i].hashCode64()), i); dir().createDirectory(); dir().getChildFile ("places.json").replaceWithText (juce::JSON::toString (juce::var (o))); }
    void saveUser (int i) override { saveUserFile (i); places(); }
    void saveUserFile (int i) { auto d = dir().getChildFile ("presets"); d.createDirectory(); if (! U->uon[i]) { if (files[i].isNotEmpty()) d.getChildFile (files[i]).deleteFile(); files[i] = {}; return; } if (files[i].isEmpty()) { Str<40> n; Str<16> c; Ui::nameCat (Ui::ustore[i], n, c); auto b = juce::File::createLegalFileName (juce::String::fromUTF8 (n.s)).trim(); if (b.isEmpty()) b = "sound"; files[i] = d.getNonexistentChildFile (b, ".purr").getFileName(); } d.getChildFile (files[i]).replaceWithText (juce::String::fromUTF8 (Ui::ustore[i])); }
    juce::String ffiles[Ui::NFU]; static juce::File fxDir() { return dir().getChildFile ("fx presets"); }
    void loadFx() { auto l = fxDir().findChildFiles (juce::File::findFiles, false, "*.purrfx"); l.sort(); int i = 0; for (auto& f : l) { if (i >= Ui::NFU) break; if (f.getSize() >= Ui::FXT) continue; auto s = f.loadFileAsString(); if (! s.containsChar ('|')) continue; s.copyToUTF8 (Ui::fstore[i], Ui::FXT); U->fon[i] = true; ffiles[i++] = f.getFileName(); } }
    void saveFx (int i) override { auto d = fxDir(); d.createDirectory(); if (ffiles[i].isNotEmpty()) d.getChildFile (ffiles[i]).deleteFile(); ffiles[i] = {}; if (! U->fon[i]) return; Str<40> n; Str<16> c; Ui::nameCat (Ui::fstore[i], n, c); auto b = juce::File::createLegalFileName (juce::String (c.s).replaceCharacter (':', ' ') + " " + juce::String::fromUTF8 (n.s)).trim(); ffiles[i] = d.getNonexistentChildFile (b, ".purrfx").getFileName(); d.getChildFile (ffiles[i]).replaceWithText (juce::String::fromUTF8 (Ui::fstore[i])); }
    void prefs() override { auto* o = new juce::DynamicObject(); o->setProperty ("theme", U->theme); o->setProperty ("bubbles", U->tips); o->setProperty ("drawing", U->gpu); o->setProperty ("onecore", U->one); o->setProperty ("textsize", U->tsize); oneCore = U->one; dir().createDirectory(); dir().getChildFile ("settings.json").replaceWithText (juce::JSON::toString (juce::var (o))); if (onDraw) onDraw(); } std::function<void()> onDraw; std::atomic<int> view[2] { -1, -1 };
    // files for multi/poly: the last one that was opened is kept here as a frame for saving
    static juce::File frameFile() { return dir().getChildFile ("multipoly frame.mpperf"); }
    void saveFile (const char* n, const u8* d, int k) override { auto m = std::make_shared<juce::MemoryBlock> (d, (size_t) k); chooser = std::make_unique<juce::FileChooser> ("Save for KORG multi/poly", juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile (juce::String::fromUTF8 (n)), "*.mpperf"); const juce::WeakReference<Proc> w (this); chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [w, m] (const juce::FileChooser& c) { auto* p = w.get(); if (! p) return; auto f = c.getResult(); if (f == juce::File()) { p->U->dlg = 0; return; } if (! f.withFileExtension ("mpperf").replaceWithData (m->getData(), m->getSize())) { p->U->dlg = 0; p->U->say ("The file could not be written"); } }); }
    bool openMp (const juce::File& f) { juce::MemoryBlock b; if (f.getSize() > 8000000 || ! f.loadFileAsData (b)) { U->say ("This file could not be read"); return false; } if (! U->openMp ((const u8*) b.getData(), (int) b.getSize())) return false; dir().createDirectory(); frameFile().replaceWithData (b.getData(), b.getSize()); return true; }
    // ----- window to engine -----
    void push (Ev e) { int a, b, c, d; fifo.prepareToWrite (1, a, b, c, d); if (b) evs[a] = e; else if (d) evs[c] = e; fifo.finishedWrite (b + d); }
    void param (int i, float v) override { pars[(size_t) i]->setValueNotifyingHost (toN (def (i), v)); }
    void gesture (int i, bool on) override { if (on) pars[(size_t) i]->beginChangeGesture(); else pars[(size_t) i]->endChangeGesture(); }
    void step (int l, int a, int s, float v) override { const int k = (l * NLANE + a) * NSTEP + s; auto* p = spars[(size_t) k]; p->beginChangeGesture(); p->setValueNotifyingHost (p->n (v)); p->endChangeGesture(); sv[k] = v; }
    void takeSteps() { for (int i = 0; i < NL * NLANE * NSTEP; ++i) sv[i] = (&U->P.st[0][0][0])[i]; }
    void patch() override { for (int i = 0; i < NT; ++i) pv[i] = U->P.p[i]; takeSteps(); { const juce::ScopedLock l (nameLock); name = U->P.name; cat = U->P.cat; for (int a = 0; a < NL; ++a) for (int o = 0; o < NOSC; ++o) uw[a][o] = U->P.uw[a][o]; } service(); applyWaves(); loadReq = true; updateHostDisplay (ChangeDetails().withParameterInfoChanged (false).withNonParameterStateChanged (true)); for (int i = 0; i < NT; ++i) if (auto* p = pars[(size_t) i]) p->sendValueChangedMessageToListeners (p->getValue()); for (auto* p : spars) p->sendValueChangedMessageToListeners (p->getValue()); tellSound(); }
    void note (int n, float v) override { push ({ 0, n, v, 0 }); } void wheel (int k, float v) override { push ({ 1, k, v, 0 }); } void pad (int k, float x, float y) override { push ({ 2, k, x, y }); } void panic() override { panicReq = true; }
    void url (int k) override { if (k == 2) U->noUpd = ! studio87link::openUpdater ("Meowpoly", false); else if (k == 1) studio87link::openGitHub ("Meowpoly"); else juce::URL ("https://ko-fi.com/studio87").launchInDefaultBrowser(); } void copy (const char* t) override { juce::SystemClipboard::copyTextToClipboard (juce::String::fromUTF8 (t)); } void paste() override { auto s = juce::SystemClipboard::getTextFromClipboard(); U->pasted (s.toRawUTF8()); } void resetSize() override { if (onReset) onReset(); }
    // called by the editor before each frame
    void pull() { for (int i = 0; i < NT; ++i) U->P.p[i] = pv[i]; for (int i = 0; i < NL * NLANE * NSTEP; ++i) (&U->P.st[0][0][0])[i] = sv[i]; if (stateNew.exchange (false)) { { const int k = uiPre.exchange (-1); if (k >= 0) U->curPre = k; } const juce::ScopedLock l (nameLock); U->P.name = name; U->P.cat = cat; for (int a = 0; a < NL; ++a) for (int o = 0; o < NOSC; ++o) U->P.uw[a][o] = uw[a][o]; U->dirty = false; U->fxForget(); U->snap(); U->ub = U->uh; } const juce::SpinLock::ScopedLockType l (teleLock); U->T = tele[0]; U->nw = WaveLib::get().names.size(); }
    // ----- audio -----
    void prepareToPlay (double sr, int bl) override { help.open (sr, bl); Patch q; q.init(); for (int i = 0; i < NT; ++i) q.p[i] = pv[i]; for (int i = 0; i < NL * NLANE * NSTEP; ++i) (&q.st[0][0][0])[i] = sv[i]; { const juce::ScopedLock l (svc); E = std::make_unique<Engine>(); E->init ((float) sr); E->P = q; E->sync(); } service(); applyWaves(); loadReq = false; lat = -1; const int n = E->latency(); lat = n; setLatencySamples (n); }
    void releaseResources() override {} Helpers help; std::atomic<bool> oneCore { false }; void audioWorkgroupContextChanged (const juce::AudioWorkgroup& w) override { { const juce::SpinLock::ScopedLockType l (help.wl); help.wg = w; } ++help.crew.epoch; }   // comes in on the audio thread bool isBusesLayoutSupported (const BusesLayout& b) const override { return b.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    void midi (const juce::MidiMessage& m) { const auto* d = m.getRawData(); const int n = m.getRawDataSize(); if (n > 0 && d[0] >= 0x80 && d[0] < 0xf0) { if ((d[0] & 0xf0) == 0xc0) { snd->want = bank == 0 ? juce::jmin (NFACT - 1, (int) d[1]) : bank == 1 ? juce::jmin (NFACT - 1, 128 + d[1]) : SoundPar::USER + (bank == 3 ? 128 : 0) + d[1]; return; } if ((d[0] & 0xf0) == 0xb0 && d[1] == 0) bank = juce::jmin (3, (int) d[2]); } if (n > 0 && d[0] >= 0x80 && d[0] < 0xf0) E->midi (d[0], n > 1 ? d[1] : 0, n > 2 ? d[2] : 0); }
    void processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer& mb) override
    {
        juce::ScopedNoDenormals nd; const int n = b.getNumSamples(); if (b.getNumChannels() < 2 || ! E->T.scope) { b.clear(); return; }
        if (isNonRealtime()) follow(); E->crew = oneCore.load (std::memory_order_relaxed) || help.crew.size.load (std::memory_order_relaxed) == 0 ? nullptr : &help.crew; E->view[0] = view[0].load (std::memory_order_relaxed); E->view[1] = view[1].load (std::memory_order_relaxed);
        if (loadReq.exchange (false)) { for (auto& v : E->V) if (v.on) E->kill (v); for (int& x : E->nm) x = 0; for (int i = 0; i < NT; ++i) E->P.p[i] = pv[i].load (std::memory_order_relaxed); E->sync(); } else for (int i = 0; i < NT; ++i) { const float x = pv[i].load (std::memory_order_relaxed); if (x != E->P.p[i]) E->set (i, x); }
        for (int i = 0; i < NL * NLANE * NSTEP; ++i) (&E->P.st[0][0][0])[i] = sv[i].load (std::memory_order_relaxed); if (panicReq.exchange (false)) E->panic();
        { int a, c, d, e; fifo.prepareToRead (fifo.getNumReady(), a, c, d, e); auto go = [&] (const Ev& v) { if (v.t == 0) { if (v.x > 0) E->noteOn (v.a, v.x); else E->noteOff (v.a); } else if (v.t == 1) { if (v.a) E->mw = v.x; else E->pb = v.x; } else if (v.a == 1) { E->pdrag = true; E->px = v.x; E->py = v.y; } else { E->pdrag = false; E->padThrow (v.x, v.y); } }; for (int i = 0; i < c; ++i) go (evs[a + i]); for (int i = 0; i < e; ++i) go (evs[d + i]); fifo.finishedRead (c + e); }
        E->hostBpm = 0; const bool was = E->hostPlay; E->hostPlay = false; if (auto* ph = getPlayHead()) if (auto p = ph->getPosition()) { if (auto t = p->getBpm()) E->hostBpm = (float) *t; E->hostPlay = p->getIsPlaying(); if (E->hostPlay) if (auto q = p->getPpqPosition()) E->song = *q; } if (was && ! E->hostPlay && E->nk == 0) for (auto& v : E->V) if (v.on && v.gate) E->rel (v);
        float* L = b.getWritePointer (0); float* R = b.getWritePointer (1); int pos = 0; for (const auto m : mb) { const int t = juce::jlimit (pos, n, m.samplePosition); if (t > pos) { E->render (L + pos, R + pos, t - pos); pos = t; } midi (m.getMessage()); } if (pos < n) E->render (L + pos, R + pos, n - pos); mb.clear(); for (int c = 2; c < b.getNumChannels(); ++c) b.clear (c, 0, n);
        if ((teleN += n) >= 700) { teleN = 0; const juce::SpinLock::ScopedTryLockType l (teleLock); if (l.isLocked()) tele[0] = E->T; } const int x = E->latency(); if (x != lat) { lat = x; setLatencySamples (x); }
    }
    // ----- state -----
    void getStateInformation (juce::MemoryBlock& m) override { auto q = std::make_unique<Patch>(); q->init(); for (int i = 0; i < NT; ++i) q->p[i] = pv[i]; for (int i = 0; i < NL * NLANE * NSTEP; ++i) (&q->st[0][0][0])[i] = sv[i]; { const juce::ScopedLock l (nameLock); q->name = name; q->cat = cat; for (int a = 0; a < NL; ++a) for (int o = 0; o < NOSC; ++o) q->uw[a][o] = uw[a][o]; } auto s = std::make_unique<Str<60000>>(); write (*q, *s); juce::ValueTree t ("MeowPoly"); t.setProperty ("version", 1, nullptr); t.setProperty ("sound", juce::String::fromUTF8 (s->s), nullptr); t.setProperty ("width", width.load(), nullptr); t.setProperty ("slot", snd->want.load(), nullptr); { const juce::ScopedLock k (svc); juce::ValueTree w ("waves"); juce::StringArray seen; for (auto& r : mine) for (auto& z : r) if (z.name.isNotEmpty() && ! seen.contains (z.name) && emb.count (z.name)) { seen.add (z.name); juce::ValueTree c ("wave"); c.setProperty ("name", z.name, nullptr); c.setProperty ("data", juce::var (emb[z.name]), nullptr); w.appendChild (c, nullptr); } if (w.getNumChildren()) t.appendChild (w, nullptr); } juce::MemoryOutputStream o (m, false); t.writeToStream (o); }
    void setStateInformation (const void* d, int n) override { auto t = juce::ValueTree::readFromData (d, (size_t) n); if (! t.hasType ("MeowPoly")) return; { const juce::ScopedLock k (svc); for (auto c : t.getChildWithName ("waves")) if (auto* b = c["data"].getBinaryData()) emb[c["name"].toString()] = *b; } auto q = std::make_unique<Patch>(); if (! parse (t["sound"].toString().toRawUTF8(), *q)) return; for (int i = 0; i < NT; ++i) pv[i] = q->p[i]; for (int i = 0; i < NL * NLANE * NSTEP; ++i) sv[i] = (&q->st[0][0][0])[i]; { const juce::ScopedLock l (nameLock); for (int a = 0; a < NL; ++a) for (int o = 0; o < NOSC; ++o) uw[a][o] = q->uw[a][o]; name = q->name; cat = q->cat; } width = juce::jlimit (720, 2880, (int) t.getProperty ("width", 1200)); sndNow = juce::jlimit (0, (int) SoundPar::N - 1, (int) t.getProperty ("slot", 0)); snd->want = sndNow; uiPre = SoundPar::toUi (sndNow); service(); applyWaves(); loadReq = true; stateNew = true; effectNames(); }
    const juce::String getName() const override { return "MeowPoly"; } bool acceptsMidi() const override { return true; } bool supportsMPE() const override { return true; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return 20; } int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram (int) override {} const juce::String getProgramName (int) override { return "Default"; } void changeProgramName (int, const juce::String&) override {} bool hasEditor() const override { return true; } juce::AudioProcessorEditor* createEditor() override;
};
const whisker::FxParamSpec* Par::spec() const { const int k = idx < GB ? (idx % NP - P_INS) % RN : (idx - GB - G_RK) % RN, ty = rnd (proc->pv[idx - k]); return ty < 1 || k - R_P >= modSpec (ty).np ? nullptr : &modSpec (ty).ps[k - R_P]; }
// automation lists show "Rack 1 LapCat 2A Opto: Gain" instead of "Rack 1 Knob 2"
juce::String Par::getName (int n) const { if (def (idx).unit == U_RACK && proc) if (auto* s = spec()) { const int k = idx < GB ? (idx % NP - P_INS) % RN : (idx - GB - G_RK) % RN; auto b = pname (idx).upToFirstOccurrenceOf (" Knob", false, false); return (b + " " + modSpec (rnd (proc->pv[idx - k])).name + ": " + s->label).substring (0, n); } return pname (idx).substring (0, n); }
// typed values: finds the knob position that shows this text, whatever the unit is
static bool textNum (juce::String t, double& x) { t = t.trim(); if (t.startsWithIgnoreCase ("-inf")) { x = -1e9; return true; } if (t.equalsIgnoreCase ("centre") || t.equalsIgnoreCase ("free") || t == "A") { x = 0; return true; } if (t == "B") { x = 100; return true; } if (t.containsChar ('/')) t = t.fromFirstOccurrenceOf ("/", false, false); const int s = t.startsWithChar ('+') || t.startsWithChar ('-') ? 1 : 0; if (! juce::CharacterFunctions::isDigit (t[s]) && t[s] != '.') return false; x = t.getDoubleValue(); if (t.endsWithIgnoreCase (" khz")) x *= 1000; if (t.endsWith (" s")) x *= 1000; if (t.endsWith (" L")) x = -x; return true; }
float Par::getValueForText (const juce::String& t) const
{
    const auto& d = def (idx); const auto w = t.trim(); const int n = stepped (d) ? (int) (d.hi - d.lo) : 0; double x = 0, y = 0; if (d.unit == U_RACK) if (const auto* s = spec()) if (s->items) for (int i = 0; i < s->nItems; ++i) if (w.equalsIgnoreCase (s->items[i])) return specN (*s, s->mn + (float) i);
    if (n) { for (int i = 0; i <= n; ++i) { const float v = (float) i / (float) n; if (getText (v, 99).equalsIgnoreCase (w)) return v; } if (textNum (w, x)) return juce::jlimit (0.f, 1.f, ((float) x - d.lo) / (float) n); return getValue(); }
    if (! textNum (w, x) || w.containsChar ('/')) { for (int i = 0; i <= 68; ++i) if (getText ((float) i / 68, 99).equalsIgnoreCase (w)) return (float) i / 68; if (! textNum (w, x)) return getValue(); }
    if (getText (1, 99).equalsIgnoreCase (w)) return 1; if (getText (0, 99).equalsIgnoreCase (w)) return 0;
    float a = 0, b = 1; for (int i = 0; i < 26; ++i) { const float m = (a + b) / 2; if (! textNum (getText (m, 99), y)) return getValue(); if (y < x) a = m; else b = m; }
    if (! getText (b, 99).equalsIgnoreCase (w)) for (int i = 1; i < 60; ++i) for (float s : { b + (float) i * 1e-4f, b - (float) i * 1e-4f }) if (s >= 0 && s <= 1 && getText (s, 99).equalsIgnoreCase (w)) return s;
    return b > .999999f ? 1.f : a <= 0 && b < 1e-6f ? 0.f : b;
}
juce::String Par::getText (float n, int) const { Str<28> o; static thread_local std::vector<float> a; a.resize (NT); const int b = idx < GB ? (idx / NP) * NP : 0; for (int i = 0; i < NP; ++i) a[(size_t) (b + i)] = proc->pv[b + i]; if (def (idx).unit == U_RACK) { const int k = idx < GB ? (idx % NP - P_INS) % RN : (idx - GB - G_RK) % RN; a[(size_t) (idx - k)] = proc->pv[idx - k]; } valText (idx, toV (def (idx), n), a.data(), o); return juce::String::fromUTF8 (o.s); }

struct Edit : juce::AudioProcessorEditor, juce::FileDragAndDropTarget, juce::Timer, juce::OpenGLRenderer
{
    // ----- where the window is drawn. The sound never runs on the graphics card -----
    std::unique_ptr<juce::OpenGLContext> gl; std::atomic<int> glOk { 0 }; juce::uint32 glT = 0; bool glSoft = false, applied = false; int was = 0; static juce::File glMark() { return Proc::dir().getChildFile ("drawing.try"); }
    void newOpenGLContextCreated() override { const auto* s = reinterpret_cast<const char*> (juce::gl::glGetString (juce::gl::GL_RENDERER)); const juce::String n (s ? s : ""); glOk = s == nullptr ? 2 : n.containsIgnoreCase ("llvmpipe") || n.containsIgnoreCase ("softpipe") || n.containsIgnoreCase ("swiftshader") || n.containsIgnoreCase ("software") ? 3 : 1; }
    void renderOpenGL() override {} void openGLContextClosing() override {}
    void glOff() { if (gl) { gl->detach(); gl = nullptr; } }
    void applyDraw()
    {
        glOff(); glOk = 0; const int m = p.U->gpu; bool want = m == 1;
       #if JUCE_LINUX || JUCE_BSD
        want |= m == 0 && ! glSoft;
       #endif
       #if JUCE_WINDOWS
        want = false; if (auto* q = getPeer()) { const auto e = q->getAvailableRenderingEngines(); for (int i = 0; i < e.size(); ++i) if (e[i].containsIgnoreCase ("Direct2D") == (m != 2)) { q->setCurrentRenderingEngine (i); break; } } p.U->gpuNow = m == 2 ? 2 : 1;
       #elif JUCE_MAC
        p.U->gpuNow = 3;
       #else
        p.U->gpuNow = 2;
       #endif
        // a graphics driver that took the program down last time is not tried again on its own
        if (want && m == 0 && glMark().existsAsFile()) { want = false; }
        if (want) { Proc::dir().createDirectory(); glMark().replaceWithText ("1"); gl = std::make_unique<juce::OpenGLContext>(); gl->setRenderer (this); gl->setComponentPaintingEnabled (true); gl->setContinuousRepainting (false); gl->attachTo (*this); glT = juce::Time::getMillisecondCounter(); p.U->gpuNow = 0; } else if (m != 0) glMark().deleteFile();
        repaint();
    }
    void watchDraw()
    {
        if (! applied && getPeer() != nullptr) { applied = true; was = p.U->gpu; applyDraw(); } if (! gl || p.U->gpuNow) return; const int k = glOk; const auto t = juce::Time::getMillisecondCounter() - glT; if (k == 1 && t > 700) { p.U->gpuNow = 1; glMark().deleteFile(); } else if (k > 1 || t > 4000) { glOff(); glMark().deleteFile(); glSoft = true; p.U->gpuNow = 2; repaint(); if (p.U->gpu == 1) p.U->say ("No graphics card answered, the processor draws the window"); }
    }
    bool isInterestedInFileDrag (const juce::StringArray&) override { return true; } void filesDropped (const juce::StringArray& f, int, int) override { juce::Array<juce::File> a; for (auto& x : f) { if (x.endsWithIgnoreCase (".mpperf")) { p.openMp (juce::File (x)); return; } a.add (juce::File (x)); } p.importWaves (a); }
    Proc& p; std::vector<u32> cmd; std::vector<char> txt; int n = 0, on = 0; std::vector<u32> old; std::vector<char> otx; juce::Image wood[3]; juce::Font f[4]; juce::ComponentBoundsConstrainer con; std::unique_ptr<juce::ResizableBorderComponent> bord;
    static juce::Font mk (const char* d, int s) { return juce::Font (juce::Typeface::createSystemTypefaceFor (d, (size_t) s)); }
    explicit Edit (Proc& q) : AudioProcessorEditor (&q), p (q), cmd (400000), txt (200000), old (400000), otx (200000), f { mk (BinaryData::BarlowCondensedSemiBold_ttf, BinaryData::BarlowCondensedSemiBold_ttfSize), mk (BinaryData::BarlowCondensedBold_ttf, BinaryData::BarlowCondensedBold_ttfSize), mk (BinaryData::JetBrainsMonoSemiBold_ttf, BinaryData::JetBrainsMonoSemiBold_ttfSize), mk (BinaryData::MeowPolyDisplay_ttf, BinaryData::MeowPolyDisplay_ttfSize) }
    {
        wood[0] = juce::ImageCache::getFromMemory (BinaryData::woodleft_jpg, BinaryData::woodleft_jpgSize); wood[2] = juce::ImageCache::getFromMemory (BinaryData::wordmark_png, BinaryData::wordmark_pngSize); wood[1] = juce::ImageCache::getFromMemory (BinaryData::woodright_jpg, BinaryData::woodright_jpgSize); p.U->cmd = cmd.data(); p.U->ccap = 399000; p.U->txt = txt.data(); p.U->tcap = 199000; if (! WaveLib::get().done && Proc::waveDir().isDirectory()) p.rescan(); setOpaque (true); setWantsKeyboardFocus (true);
        con.setFixedAspectRatio ((double) UW / UH); con.setMinimumSize (720, 410); con.setMaximumSize (2880, 1640); setConstrainer (&con); setResizable (true, false); bord = std::make_unique<juce::ResizableBorderComponent> (this, &con); bord->setBorderThickness (juce::BorderSize<int> (6)); addAndMakeVisible (*bord); p.onReset = [this] { setSize (1200, 683); }; p.onDraw = [this] { if (was != p.U->gpu) { was = p.U->gpu; glSoft = false; applyDraw(); } }; const int w = p.width; setSize (w, juce::roundToInt (w * (double) UH / UW)); frame(); startTimerHz (30);
    }
    ~Edit() override { stopTimer(); glOff(); p.onDraw = nullptr; p.onReset = nullptr; p.U->cmd = nullptr; p.U->ccap = 0; p.U->tcap = 0; if (p.U->dragging) p.U->up (0, 0); }
    void frame() { p.pull(); n = p.U->draw (juce::Time::getMillisecondCounterHiRes() * .001); p.view[0] = p.U->vs[0]; p.view[1] = p.U->vs[1]; } void timerCallback() override { if (! isShowing()) return; watchDraw(); std::memcpy (old.data(), cmd.data(), sizeof (u32) * (size_t) n); std::memcpy (otx.data(), txt.data(), txt.size()); on = n; frame(); dirty(); }
    // repaint only what changed since the last frame
    static int len (const u32* u) { switch (*u) { case C_FILL: return 7; case C_STROKE: return 8; case C_POLY: return 5 + 2 * (int) u[1]; case C_TEXT: return 10; case C_CIRC: return 6; case C_ARC: return 8; case C_IMG: return 6; case C_CLIP: return 5; case C_UNCLIP: return 1; case C_GRAD: return 8; default: return 0; } }
    static juce::Rectangle<float> box (const u32* u) { const float* d = reinterpret_cast<const float*> (u); switch (*u) { case C_FILL: case C_STROKE: case C_GRAD: case C_CLIP: return { d[1], d[2], d[3], d[4] }; case C_TEXT: return juce::Rectangle<float> (d[1], d[2], d[3], d[4]).expanded (8, 4); case C_CIRC: case C_ARC: return { d[1] - d[3], d[2] - d[3], 2 * d[3], 2 * d[3] }; case C_IMG: return { d[2], d[3], d[4], d[5] }; case C_POLY: { float a = 1e9f, b = 1e9f, c = -1e9f, e = -1e9f; for (u32 k = 0; k < u[1]; ++k) { a = juce::jmin (a, d[5 + 2 * k]); c = juce::jmax (c, d[5 + 2 * k]); b = juce::jmin (b, d[6 + 2 * k]); e = juce::jmax (e, d[6 + 2 * k]); } return { a, b, c - a, e - b }; } default: return {}; } }
    void dirty()
    {
        if (n != on) { repaint(); return; } juce::RectangleList<int> r; const float k = (float) getWidth() / UW; int i = 0; while (i < n) { const u32* a = cmd.data() + i; const u32* b = old.data() + i; const int l = len (a); if (! l) break; if (*a != *b || (*a == C_POLY && a[1] != b[1])) { repaint(); return; } bool same; if (*a == C_TEXT) same = ! std::memcmp (a, b, 32) && a[9] == b[9] && ! std::memcmp (txt.data() + a[8], otx.data() + b[8], a[9]); else same = ! std::memcmp (a, b, sizeof (u32) * (size_t) l); if (! same) for (auto q : { box (a), box (b) }) r.add ((q.expanded (4) * k).getSmallestIntegerContainer().expanded (1)); i += l; } r.consolidate(); if (r.getNumRectangles() > 60) repaint (r.getBounds()); else for (auto& q : r) repaint (q);
    }
    void resized() override { bord->setBounds (getLocalBounds()); p.width = getWidth(); }
    static juce::Colour C (u32 c) { return juce::Colour ((juce::uint32) c); }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colours::black); g.addTransform (juce::AffineTransform::scale ((float) getWidth() / UW)); const u32* u = cmd.data(); const float* d = reinterpret_cast<const float*> (u); juce::Path q; int i = 0;
        const auto cb = g.getClipBounds().toFloat().expanded (6); int depth = 0; while (i < n) { if (u[i] != C_CLIP && u[i] != C_UNCLIP && u[i] <= C_GRAD && u[i] && ! depth && ! box (u + i).expanded (6).intersects (cb)) { i += len (u + i); continue; } switch (u[i])
        {
            case C_FILL: g.setColour (C (u[i + 6])); if (d[i + 3] > 0 && d[i + 4] > 0) { if (d[i + 5] > 0) g.fillRoundedRectangle (d[i + 1], d[i + 2], d[i + 3], d[i + 4], juce::jmin (d[i + 5], d[i + 3] / 2, d[i + 4] / 2)); else g.fillRect (d[i + 1], d[i + 2], d[i + 3], d[i + 4]); } i += 7; break;
            case C_STROKE: g.setColour (C (u[i + 6])); g.drawRoundedRectangle (d[i + 1], d[i + 2], d[i + 3], d[i + 4], d[i + 5], d[i + 7]); i += 8; break;
            case C_POLY: { const int m = (int) u[i + 1], j = i + 5; q.clear(); q.startNewSubPath (d[j], d[j + 1]); for (int k = 1; k < m; ++k) q.lineTo (d[j + 2 * k], d[j + 2 * k + 1]); g.setColour (C (u[i + 2])); if (u[i + 4]) { q.closeSubPath(); g.fillPath (q); } else g.strokePath (q, juce::PathStrokeType (d[i + 3], juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); i = j + 2 * m; break; }
            case C_TEXT: { const u32 fl = u[i + 7], a = fl & 3; g.setColour (C (u[i + 6])); g.setFont (f[fl & 16 ? 3 : fl & 4 ? 2 : fl & 8 ? 1 : 0].withPointHeight (d[i + 5])); const juce::String s = juce::String::fromUTF8 (txt.data() + u[i + 8], (int) u[i + 9]); g.drawText (s, juce::Rectangle<float> (d[i + 1] - (a ? 6.f : 0.f), d[i + 2], d[i + 3] + (a == 1 ? 12.f : 6.f), d[i + 4]), a == 0 ? juce::Justification::centredLeft : a == 1 ? juce::Justification::centred : juce::Justification::centredRight, false); if (a == 2) {} i += 10; break; }
            case C_CIRC: g.setColour (C (u[i + 4])); if (d[i + 5] > 0) g.drawEllipse (d[i + 1] - d[i + 3], d[i + 2] - d[i + 3], 2 * d[i + 3], 2 * d[i + 3], d[i + 5]); else g.fillEllipse (d[i + 1] - d[i + 3], d[i + 2] - d[i + 3], 2 * d[i + 3], 2 * d[i + 3]); i += 6; break;
            case C_ARC: q.clear(); q.addCentredArc (d[i + 1], d[i + 2], d[i + 3], d[i + 3], 0, d[i + 4], d[i + 5], true); g.setColour (C (u[i + 6])); g.strokePath (q, juce::PathStrokeType (d[i + 7], juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); i += 8; break;
            case C_IMG: g.setOpacity (1); g.setImageResamplingQuality (juce::Graphics::highResamplingQuality); g.drawImage (wood[juce::jmin (2, (int) u[i + 1])], juce::Rectangle<float> (d[i + 2], d[i + 3], d[i + 4], d[i + 5])); i += 6; break;
            case C_CLIP: ++depth; g.saveState(); g.reduceClipRegion (juce::Rectangle<float> (d[i + 1], d[i + 2], d[i + 3], d[i + 4]).getSmallestIntegerContainer()); i += 5; break; case C_UNCLIP: --depth; g.restoreState(); ++i; break;
            case C_GRAD: g.setGradientFill (juce::ColourGradient (C (u[i + 6]), 0, d[i + 2], C (u[i + 7]), 0, d[i + 2] + d[i + 4], false)); g.fillRoundedRectangle (d[i + 1], d[i + 2], d[i + 3], d[i + 4], d[i + 5]); i += 8; break; default: return;
        } }
    }
    float s() const { return (float) UW / (float) juce::jmax (1, getWidth()); } static int md (const juce::MouseEvent& e) { return (e.mods.isShiftDown() ? 1 : 0) | (e.mods.isPopupMenu() ? 2 : 0); }
    void mouseDown (const juce::MouseEvent& e) override { grabKeyboardFocus(); if (e.getNumberOfClicks() == 2 && ! e.mods.isPopupMenu()) { p.U->down (e.position.x * s(), e.position.y * s(), 0); p.U->dbl (e.position.x * s(), e.position.y * s()); } else p.U->down (e.position.x * s(), e.position.y * s(), md (e)); } void mouseDrag (const juce::MouseEvent& e) override { p.U->move (e.position.x * s(), e.position.y * s(), md (e)); } void mouseMove (const juce::MouseEvent& e) override { p.U->move (e.position.x * s(), e.position.y * s(), 0); } void mouseExit (const juce::MouseEvent&) override { if (! p.U->dragging) p.U->move (-99, -99, 0); } void mouseUp (const juce::MouseEvent& e) override { p.U->up (e.position.x * s(), e.position.y * s()); }
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override { if (std::abs (w.deltaY) > .001f) p.U->wheel (e.position.x * s(), e.position.y * s(), w.deltaY > 0 ? 1.f : -1.f, md (e)); }
    bool keyPressed (const juce::KeyPress& k) override { const int c = k == juce::KeyPress::escapeKey ? 27 : k == juce::KeyPress::backspaceKey ? 8 : k == juce::KeyPress::returnKey ? 13 : (int) k.getTextCharacter(); return p.U->key (c); }
};
juce::AudioProcessorEditor* Proc::createEditor() { return new Edit (*this); }
#ifndef PURR_TEST
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Proc(); }
#endif
