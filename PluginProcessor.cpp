#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace juce;

static const char* kFloatIds[]   = { "frag", "scatter", "morph", "smear", "pitch", "tone", "gsize", "grate", "gpos", "gspray", "start", "end", "atk", "dec", "sus", "rel" };
static const char* kFloatNames[] = { "Frag", "Scatter", "Morph", "Smear", "Pitch", "Tone", "Grain Size", "Grain Rate", "Grain Pos", "Grain Spray", "Start", "End", "Attack", "Decay", "Sustain", "Release" };
static const float kFloatDef[]   = { 35, 20, 50, 25, 50, 50, 40, 55, 30, 20, 0, 100, 0, 40, 100, 50 };
static const char* kMasterIds[]  = { "m_atk", "m_dec", "m_sus", "m_rel" };
static const char* kMasterNames[]= { "Layer Attack", "Layer Decay", "Layer Sustain", "Layer Release" };
static const float kMasterDef[]  = { 0, 40, 100, 40 };
static const char* kBoolIds[]    = { "rev", "frz", "loop", "gon" };
static const char* kBoolNames[]  = { "Reverse", "Freeze", "Loop", "Grain On" };

static RangedAudioParameter* pct(const String& id, const String& name, float def)
{
    return new AudioParameterFloat(ParameterID { id, 1 }, name, NormalisableRange<float>(0.0f, 100.0f, 1.0f), def,
        AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) { return String((int) std::round(v)) + "%"; }));
}

AudioProcessorValueTreeState::ParameterLayout StyrProcessor::createLayout()
{
    std::vector<std::unique_ptr<RangedAudioParameter>> p;
    const float mixDef[] = { 80, 60, 40 };
    for (int s = 0; s < 3; ++s)
    {
        const String S = String::charToString("ABC"[s]);
        for (int i = 0; i < 16; ++i) p.emplace_back(pct(slotId(s, kFloatIds[i]), S + " " + kFloatNames[i], kFloatDef[i]));
        for (int i = 0; i < 4; ++i)  p.emplace_back(new AudioParameterBool(ParameterID { slotId(s, kBoolIds[i]), 1 }, S + " " + kBoolNames[i], false));
        p.emplace_back(pct("mix_" + String::charToString("abc"[s]), "Mix " + S, mixDef[s]));
    }
    p.emplace_back(pct("insanity", "Insanity", 0.0f));
    p.emplace_back(pct("output", "Output", 75.0f));
    for (int i = 0; i < 4; ++i) p.emplace_back(pct(kMasterIds[i], kMasterNames[i], kMasterDef[i]));
    return { p.begin(), p.end() };
}

StyrProcessor::StyrProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "STYR", createLayout())
{
    for (int s = 0; s < 3; ++s)
    {
        for (int i = 0; i < 16; ++i) pf[s][i] = apvts.getRawParameterValue(slotId(s, kFloatIds[i]));
        for (int i = 0; i < 4; ++i)  pb[s][i] = apvts.getRawParameterValue(slotId(s, kBoolIds[i]));
        pmix[s] = apvts.getRawParameterValue("mix_" + String::charToString("abc"[s]));
    }
    for (int i = 0; i < 4; ++i) pM[i] = apvts.getRawParameterValue(kMasterIds[i]);
    pIns = apvts.getRawParameterValue("insanity");
    pOut = apvts.getRawParameterValue("output");
    for (auto& v : scope) v.store(0.0f);
}

void StyrProcessor::prepareToPlay(double rate, int)
{
    sr = rate;
    morph.prepare(rate);
    for (auto& v : voices) v.active = false;
    limiter.g = 1.0f; dcX = dcY = 0.0f;
    outGain.reset(rate, 0.02);
    outGain.setCurrentAndTargetValue(1.0f);
    setLatencySamples(styr::MorphEngine::N);
}

AudioProcessorEditor* StyrProcessor::createEditor() { return new StyrEditor(*this); }

//==============================================================================
void StyrProcessor::processBlock(AudioBuffer<float>& buffer, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals;
    buffer.clear();
    const int n = buffer.getNumSamples();

    { SpinLock::ScopedTryLockType l(sampleLock); if (l.isLocked()) for (int i = 0; i < 3; ++i) cur[i] = samples[i]; }

    for (int s = 0; s < 3; ++s)
    {
        auto& q = sp[s]; const auto v = [&](int i) { return pf[s][i]->load() * 0.01f; };
        q.frag = v(0); q.scatter = v(1); q.morph = v(2); q.smear = v(3); q.pitch = v(4); q.tone = v(5);
        q.gsize = v(6); q.grate = v(7); q.gpos = v(8); q.gspray = v(9); q.start = v(10); q.end = v(11); q.env = styr::makeEnv(v(12), v(13), v(14), v(15), sr); q.mix = pmix[s]->load() * 0.01f;
        q.rev = pb[s][0]->load() > 0.5f; q.frz = pb[s][1]->load() > 0.5f; q.loop = pb[s][2]->load() > 0.5f; q.gon = pb[s][3]->load() > 0.5f;
        fp.mix[s] = q.mix; fp.morph[s] = q.morph; fp.smear[s] = q.smear; fp.tone[s] = q.tone;
    }
    fp.insanity = pIns->load() * 0.01f;
    menv = styr::makeEnv(pM[0]->load() * 0.01f, pM[1]->load() * 0.01f, pM[2]->load() * 0.01f, pM[3]->load() * 0.01f, sr);
    const float og = std::pow(pOut->load() * 0.01f, 2.0f) * 1.4f;
    outGain.setTargetValue(og);

    float* L = buffer.getWritePointer(0);
    float* R = buffer.getWritePointer(1);
    int pos = 0;
    for (const auto meta : midi)
    {
        const int t = jlimit(0, n, meta.samplePosition);
        render(L, R, pos, t); pos = t;
        const auto m = meta.getMessage();
        if (m.isNoteOn())
        {
            styr::Voice* v = nullptr;
            for (auto& c : voices) if (! c.active) { v = &c; break; }
            if (v == nullptr) { v = &voices[0]; for (auto& c : voices) if (c.age < v->age) v = &c; }
            v->start(m.getNoteNumber(), m.getFloatVelocity(), cur, sp, ++voiceClock);
        }
        else if (m.isNoteOff()) { for (auto& c : voices) if (c.active && c.held && c.note == m.getNoteNumber()) c.noteOff(); }
        else if (m.isAllNotesOff() || m.isAllSoundOff()) { for (auto& c : voices) c.active = false; }
    }
    render(L, R, pos, n);
}

void StyrProcessor::render(float* L, float* R, int a, int b)
{
    for (int i = a; i < b; ++i)
    {
        float acc[3] = { 0, 0, 0 };
        for (auto& v : voices) v.render(acc, cur, sp, menv, sr, rng);

        float y = morph.tick(acc, fp);
        const float dc = y - dcX + 0.9985f * dcY;       // DC blocker (~10 Hz)
        dcX = y; dcY = dc; y = dc;
        y = limiter.process(y * outGain.getNextValue());
        L[i] = R[i] = y;

        if (++scopeDecim >= 4)
        {
            scopeDecim = 0;
            const uint32_t w = scopeW.load(std::memory_order_relaxed);
            scope[w & 511].store(y, std::memory_order_relaxed);
            scopeW.store(w + 1, std::memory_order_relaxed);
        }
    }
}

//==============================================================================
bool StyrProcessor::loadSample(int slot, const File& f)
{
    AudioFormatManager fm; fm.registerBasicFormats();
    std::unique_ptr<AudioFormatReader> r(fm.createReaderFor(f));
    if (r == nullptr) return false;
    const int len = (int) jmin<int64>(r->lengthInSamples, (int64) (r->sampleRate * 30.0));
    if (len < 64) return false;

    AudioBuffer<float> tmp((int) r->numChannels, len);
    r->read(&tmp, 0, len, 0, true, true);

    auto sd = std::make_shared<styr::SampleData>();
    sd->mono.setSize(1, len); sd->mono.clear();
    for (int c = 0; c < tmp.getNumChannels(); ++c) sd->mono.addFrom(0, 0, tmp, c, 0, len, 1.0f / (float) tmp.getNumChannels());
    sd->sr = r->sampleRate; sd->name = f.getFileName();

    auto* d = sd->mono.getWritePointer(0);
    const int fade = jmin(len / 4, (int) (0.002 * sd->sr));          // click-free edges
    for (int i = 0; i < fade; ++i) { const float g = (float) i / (float) fade; d[i] *= g; d[len - 1 - i] *= g; }

    float mx = 1.0e-9f;
    sd->peaks.assign(160, 0.0f);
    for (int p = 0; p < 160; ++p)
    {
        const int s0 = (int) ((int64) len * p / 160), s1 = jmax(s0 + 1, (int) ((int64) len * (p + 1) / 160));
        float pk = 0.0f; for (int i = s0; i < s1; ++i) pk = jmax(pk, std::abs(d[i]));
        sd->peaks[(size_t) p] = pk; mx = jmax(mx, pk);
    }
    for (auto& v : sd->peaks) v /= mx;

    { SpinLock::ScopedLockType l(sampleLock); samples[slot] = sd; }
    samplePaths[slot] = f.getFullPathName();
    return true;
}

styr::SamplePtr StyrProcessor::getSample(int slot) const { SpinLock::ScopedLockType l(sampleLock); return samples[slot]; }

//==============================================================================
std::unique_ptr<XmlElement> StyrProcessor::makeState()
{
    auto state = apvts.copyState();
    auto xml = state.createXml();
    for (int s = 0; s < 3; ++s) xml->setAttribute("path_" + String::charToString("abc"[s]), samplePaths[s]);
    return xml;
}

void StyrProcessor::applyState(const XmlElement& xml)
{
    if (! xml.hasTagName(apvts.state.getType())) return;
    apvts.replaceState(ValueTree::fromXml(xml));
    for (int s = 0; s < 3; ++s)
    {
        const String p = xml.getStringAttribute("path_" + String::charToString("abc"[s]));
        if (p.isNotEmpty() && File(p).existsAsFile() && loadSample(s, File(p))) samplePaths[s] = p;
    }
}

void StyrProcessor::getStateInformation(MemoryBlock& dest) { if (auto x = makeState()) copyXmlToBinary(*x, dest); }
void StyrProcessor::setStateInformation(const void* data, int size) { if (auto x = getXmlFromBinary(data, size)) applyState(*x); }
void StyrProcessor::savePresetFile(const File& f) { if (auto x = makeState()) x->writeTo(f); }
bool StyrProcessor::loadPresetFile(const File& f) { if (auto x = parseXML(f)) { applyState(*x); return true; } return false; }

// DICE rolls the sound, but leaves OUTPUT, the trim and all envelopes where they are
static bool rollsOnDice(const String& id)
{
    for (auto* suffix : { "output", "_start", "_end", "_atk", "_dec", "_sus", "_rel" })
        if (id.endsWith(suffix)) return false;
    return true;
}

void StyrProcessor::randomise()
{
    Random r;
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<AudioParameterFloat*>(p))
            if (rollsOnDice(rp->paramID))
                rp->setValueNotifyingHost(r.nextFloat());
}

void StyrProcessor::initParams()
{
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<RangedAudioParameter*>(p)) rp->setValueNotifyingHost(rp->getDefaultValue());
}

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new StyrProcessor(); }
