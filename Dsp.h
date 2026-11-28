#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include <cmath>
#include <memory>
#include <vector>

namespace styr
{
//==============================================================================
struct Rng
{
    uint32_t s = 0x9E3779B9u;
    float next() noexcept { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) (s >> 8) * (1.0f / 16777216.0f); }
};

struct SampleData
{
    juce::AudioBuffer<float> mono;      // 1 channel, summed from the source file
    double sr = 44100.0;
    juce::String name;
    std::vector<float> peaks;           // 160 normalised peaks for the UI
    int length() const noexcept { return mono.getNumSamples(); }
};
using SamplePtr = std::shared_ptr<const SampleData>;

//==============================================================================
// ADSR. Knob values are 0..1: ATTACK 1 ms..2 s, DECAY 5 ms..3 s, SUSTAIN 0..100 %, RELEASE 5 ms..4 s (all exponential).
// Coefficients are worked out once per block (makeEnv) so the per-sample tick is just a few multiplies.
struct EnvCoef { float aInc = 1.0f, dCoef = 0.0f, sus = 1.0f, rCoef = 0.999f; };

inline EnvCoef makeEnv(float a, float d, float s, float r, double sr) noexcept
{
    EnvCoef c;
    c.aInc  = (float) (1.0 / (0.001 * std::pow(2000.0, (double) a) * sr));
    c.dCoef = (float) (1.0 - std::exp(-4.6 / (0.005 * std::pow(600.0, (double) d) * sr)));
    c.sus   = juce::jlimit(0.0f, 1.0f, s);
    c.rCoef = (float) std::exp(-6.9 / (0.005 * std::pow(800.0, (double) r) * sr));
    return c;
}

struct Adsr
{
    enum Stage { Off, Attack, Decay, Sustain, Release };
    Stage stage = Off; float level = 0.0f;

    void trigger() noexcept { stage = Attack; level = 0.0f; }
    void release() noexcept { if (stage != Off) stage = Release; }

    float tick(const EnvCoef& c) noexcept
    {
        switch (stage)
        {
            case Attack:  level += c.aInc; if (level >= 1.0f) { level = 1.0f; stage = Decay; } break;
            case Decay:   level += (c.sus - level) * c.dCoef; if (std::abs(level - c.sus) < 0.001f) { level = c.sus; stage = Sustain; } break;
            case Sustain: level = c.sus; break;
            case Release: level *= c.rCoef; if (level < 0.0005f) { level = 0.0f; stage = Off; } break;
            case Off:     break;
        }
        return level;
    }
};

// All values 0..1 (the UI shows them as percentages)
struct SlotParams
{
    float frag = 0, scatter = 0, morph = 0.5f, smear = 0, pitch = 0.5f, tone = 0.5f;
    float gsize = 0.4f, grate = 0.5f, gpos = 0.3f, gspray = 0.2f, mix = 1.0f;
    float start = 0.0f, end = 1.0f;     // trim region of the one-shot (fraction of its length)
    EnvCoef env;                        // this slot's ADSR
    bool rev = false, frz = false, loop = false, gon = false;
};

//==============================================================================
inline const float* hannTable()
{
    static const std::array<float, 1026> t = [] {
        std::array<float, 1026> a{};
        for (int i = 0; i < 1026; ++i)
            a[(size_t) i] = 0.5f - 0.5f * std::cos(juce::MathConstants<float>::twoPi * (float) i / 1024.0f);
        return a;
    }();
    return t.data();
}

inline float hannAt(double x) noexcept          // x in [0,1)
{
    if (x < 0.0 || x >= 1.0) return 0.0f;
    const double f = x * 1024.0;
    const int i = (int) f;
    const float fr = (float) (f - i);
    const float* t = hannTable();
    return t[i] + (t[i + 1] - t[i]) * fr;
}

inline float readHermite(const float* d, int n, double pos) noexcept
{
    if (pos < 1.0 || pos >= (double) (n - 2)) return (pos >= 0.0 && pos < (double) (n - 1)) ? d[(int) pos] : 0.0f;
    const int i = (int) pos;
    const float f = (float) (pos - i);
    const float y0 = d[i - 1], y1 = d[i], y2 = d[i + 1], y3 = d[i + 2];
    const float c1 = 0.5f * (y2 - y0);
    const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
    const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
    return ((c3 * f + c2) * f + c1) * f + y1;
}

//==============================================================================
// One slot inside one voice: playback -> (fragmenter | granulizer)
struct SlotVoice
{
    struct Frag  { double start = 0, age = 0, len = 1, dir = 1; bool on = false; };
    struct Grain { double pos = 0, inc = 1; int age = 0, len = 1; float gain = 1; bool on = false; };

    double head = 0, fclock = 0, gclock = 0, lastStart = 0;
    bool ended = false;
    int turn = 0;
    Frag fr[2];
    Grain gr[24];

    // The playable part of the sample (START / END), never shorter than 64 samples.
    static void region(const SampleData& s, const SlotParams& p, double& lo, double& hi) noexcept
    {
        const double n = (double) s.length();
        lo = juce::jlimit(0.0, n - 64.0, (double) p.start * n);
        hi = juce::jlimit(lo + 64.0, n, (double) p.end * n);
    }

    // Reads inside [lo,hi) only, with a ~1 ms fade at both edges so a trimmed one-shot never clicks.
    static float readRegion(const float* d, int n, double pos, double lo, double hi) noexcept
    {
        if (pos < lo || pos >= hi) return 0.0f;
        const double fade = std::min(48.0, (hi - lo) * 0.25);
        float g = 1.0f;
        if (pos - lo < fade) g = (float) ((pos - lo) / fade);
        if (hi - pos < fade) g = std::min(g, (float) ((hi - pos) / fade));
        return g * readHermite(d, n, pos);
    }

    void reset(const SampleData& s, const SlotParams& p)
    {
        double lo, hi; region(s, p, lo, hi);
        head = p.rev ? hi - 1.0 : lo;
        ended = false; turn = 0; fclock = 1e9; gclock = 1e9; lastStart = head;
        for (auto& f : fr) f.on = false;
        for (auto& g : gr) g.on = false;
    }

    bool alive(const SlotParams& p) const noexcept { return p.gon || p.loop || ! ended; }

    float process(const SampleData& s, const SlotParams& p, double ratio, double sr, Rng& rng) noexcept
    {
        const int n = s.length();
        const float* d = s.mono.getReadPointer(0);
        const double dirS = p.rev ? -1.0 : 1.0;
        double lo, hi; region(s, p, lo, hi);

        if (! p.frz) head += dirS * ratio;
        if (p.loop)
        {
            if (head >= hi || head < lo)
            {
                const double L = hi - lo;
                head = lo + std::fmod(head - lo, L);
                if (head < lo) head += L;
            }
        }
        else if (head >= hi || head < lo) ended = true;
        if (p.gon) ended = false;

        if (p.gon)                    return grains(d, n, p, ratio, sr, dirS, rng, lo, hi);
        if (p.frag > 0.01f || p.frz)  return frags(d, n, p, ratio, sr, dirS, rng, lo, hi);
        return ended ? 0.0f : readRegion(d, n, head, lo, hi);
    }

private:
    // FRAG: Hann-windowed fragments, 50% overlap (sums to unity). Repeats = stutter, SCATTER = random jumps / reverse.
    float frags(const float* d, int n, const SlotParams& p, double ratio, double sr, double dirS, Rng& rng, double lo, double hi) noexcept
    {
        const double L = std::max(64.0, 0.001 * sr * 400.0 * std::pow(0.03, (double) p.frag));
        const double hop = L * 0.5;
        fclock += 1.0;
        if (fclock >= hop)
        {
            fclock = (fclock > 2.0 * hop) ? 0.0 : fclock - hop;
            auto& f = fr[turn]; turn ^= 1;
            double st = head;
            if (rng.next() < p.frag * 0.45f) st = lastStart;
            if (rng.next() < p.scatter)      st = lo + (double) rng.next() * (hi - lo - 1.0);
            lastStart = st;
            f.start = st; f.age = 0; f.len = L; f.on = true;
            f.dir = (rng.next() < p.scatter * 0.5f) ? -1.0 : 1.0;
        }
        float o = 0.0f;
        for (auto& f : fr)
            if (f.on)
            {
                o += hannAt(f.age / f.len) * readRegion(d, n, f.start + f.dir * dirS * f.age * ratio, lo, hi);
                if ((f.age += 1.0) >= f.len) f.on = false;
            }
        return o;
    }

    // GRANULIZER: SIZE 5-250ms, RATE 2-80 grains/s, POS inside the trimmed region, SPRAY = position + pitch scatter. Gain-normalised by overlap.
    float grains(const float* d, int n, const SlotParams& p, double ratio, double sr, double dirS, Rng& rng, double lo, double hi) noexcept
    {
        const double rate = 2.0 * std::pow(40.0, (double) p.grate);
        const double interval = sr / rate;
        const double span = hi - lo;
        gclock += 1.0;
        if (gclock >= interval)
        {
            gclock = (gclock > 2.0 * interval) ? 0.0 : gclock - interval;
            for (auto& g : gr)
                if (! g.on)
                {
                    const int len = std::max(32, (int) (0.001 * sr * 5.0 * std::pow(50.0, (double) p.gsize)));
                    double c = lo + (double) p.gpos * (span - 1.0) + (rng.next() * 2.0 - 1.0) * p.gspray * 0.25 * span;
                    g.pos = juce::jlimit(lo, hi - 1.0, c);
                    g.inc = dirS * ratio * (1.0 + (rng.next() - 0.5) * p.gspray * 0.06);
                    g.age = 0; g.len = len;
                    g.gain = (float) (1.0 / std::sqrt(std::max(1.0, (double) len / interval)));
                    g.on = true;
                    break;
                }
        }
        float o = 0.0f;
        for (auto& g : gr)
            if (g.on)
            {
                o += g.gain * hannAt((double) g.age / (double) g.len) * readRegion(d, n, g.pos, lo, hi);
                g.pos += g.inc;
                if (++g.age >= g.len || g.pos < lo || g.pos >= hi) g.on = false;
            }
        return o;
    }
};

//==============================================================================
struct Voice
{
    bool active = false, held = false;
    int note = 60; float vel = 1; uint64_t age = 0;
    Adsr master, slotEnv[3];            // master = the whole layer, slotEnv = one per slot
    SlotVoice sv[3];

    void start(int nn, float v, const SamplePtr* cur, const SlotParams* sp, uint64_t a)
    {
        active = true; held = true; note = nn; vel = v; age = a;
        master.trigger();
        for (int i = 0; i < 3; ++i) { slotEnv[i].trigger(); if (cur[i]) sv[i].reset(*cur[i], sp[i]); }
    }

    // note off starts the RELEASE of the layer and of every slot
    void noteOff() noexcept
    {
        held = false;
        master.release();
        for (auto& e : slotEnv) e.release();
    }

    void render(float* acc, const SamplePtr* cur, const SlotParams* sp, const EnvCoef& menv, double sr, Rng& rng) noexcept
    {
        if (! active) return;
        const float me = master.tick(menv);
        if (master.stage == Adsr::Off) { active = false; return; }

        bool alive = false;
        for (int i = 0; i < 3; ++i)
        {
            if (! cur[i] || sp[i].mix < 0.001f || slotEnv[i].stage == Adsr::Off) continue;
            const float se = slotEnv[i].tick(sp[i].env);
            const double semis = ((double) sp[i].pitch - 0.5) * 48.0 + (double) (note - 60);   // +/-24 st
            const double ratio = std::exp2(semis / 12.0) * cur[i]->sr / sr;
            acc[i] += me * se * vel * sv[i].process(*cur[i], sp[i], ratio, sr, rng);
            alive = alive || (sv[i].alive(sp[i]) && slotEnv[i].stage != Adsr::Off);
        }
        if (! alive) active = false;      // every sample has finished playing (or been released away)
    }
};

//==============================================================================
struct FrameParams { float mix[3] {}, morph[3] {}, smear[3] {}, tone[3] {}; float insanity = 0; };

// Spectral morph: 3 streams -> STFT (2048, 75% overlap, Hann/Hann) -> per-bin morph -> ISTFT.
//  * Magnitudes: geometric + arithmetic blend (a true morph, not a layer).
//  * MORPH(n)  : 0 = plain weighted blend, 100 = every bin is "painted" by the slot that dominates it.
//  * Phase     : taken from the dominant slot per bin (keeps transients coherent).
//  * SMEAR(n)  : spectral hold/decay across frames; TONE(n): spectral tilt.
//  * INSANITY  : spectral warp, random band holes, phase scatter, frame stutter.
class MorphEngine
{
public:
    static constexpr int ORDER = 11, N = 1 << ORDER, HOP = N / 4, BINS = N / 2 + 1, NB = 64;
    static constexpr float kIfftScale = 1.0f;     // JUCE's inverse FFT is already 1/N scaled

    std::atomic<float> spec[3][NB];               // for the TV display

    MorphEngine() : fft(ORDER)
    {
        for (int i = 0; i < N; ++i) win[i] = 0.5f - 0.5f * std::cos(juce::MathConstants<float>::twoPi * (float) i / (float) N);
        const double top = std::log((double) (BINS - 1) / 2.0);
        for (int k = 0; k < BINS; ++k)
            bandOf[k] = k < 2 ? 0 : juce::jlimit(0, NB - 1, (int) (NB * std::log((double) k / 2.0) / top));
        for (auto& c : bandCount) c = 0;
        for (int k = 0; k < BINS; ++k) ++bandCount[bandOf[k]];
        for (auto& a : spec) for (auto& v : a) v.store(0.0f);
        prepare(44100.0);
    }

    void prepare(double sr)
    {
        for (int k = 0; k < BINS; ++k) lf[k] = (float) std::log2(std::max((double) k, 0.5) * sr / N / 1000.0);
        reset();
    }

    void reset()
    {
        std::fill(&ring[0][0], &ring[0][0] + 3 * N, 0.0f);
        std::fill(ola, ola + N, 0.0f);
        std::fill(&prevMag[0][0], &prevMag[0][0] + 3 * BINS, 0.0f);
        std::fill(mask, mask + BINS, 1.0f); std::fill(target, target + BINS / 8 + 2, 1.0f);
        std::fill(prevOut, prevOut + BINS, 0.0f);
        writePos = 0; hopCount = 0; frameCount = 0; holdFrames = 0;
        sm[0] = sm[1] = sm[2] = 0.0f;
    }

    float tick(const float* in, const FrameParams& fp) noexcept
    {
        for (int i = 0; i < 3; ++i) ring[i][writePos & (N - 1)] = in[i];
        ++writePos;
        if (++hopCount >= HOP) { hopCount = 0; frame(fp); }
        float& o = ola[(writePos - N) & (N - 1)];     // latency = N samples
        const float r = o; o = 0.0f;
        return r;
    }

private:
    juce::dsp::FFT fft;
    float win[N], lf[BINS], ola[N], ring[3][N], prevMag[3][BINS], mask[BINS], target[BINS / 8 + 2], prevOut[BINS];
    float fftBuf[3][2 * N], fftOut[2 * N], outMag[BINS], outPr[BINS], outPi[BINS], mw[BINS], sm[3];
    int bandOf[BINS], bandCount[NB];
    uint32_t writePos = 0; int hopCount = 0, holdFrames = 0; uint32_t frameCount = 0;
    Rng rng;

    void frame(const FrameParams& fp) noexcept
    {
        ++frameCount;
        bool act[3]; bool any = false; float sumAct = 0.0f;
        for (int n = 0; n < 3; ++n)
        {
            sm[n] += (fp.mix[n] - sm[n]) * 0.35f;
            float peak = 0.0f;
            for (int i = 0; i < N; ++i)
            {
                const float x = ring[n][(writePos - (uint32_t) N + (uint32_t) i) & (N - 1)];
                peak = std::max(peak, std::abs(x));
                fftBuf[n][i] = x * win[i];
            }
            act[n] = peak > 1.0e-6f && sm[n] > 0.002f;
            if (act[n]) { fft.performRealOnlyForwardTransform(fftBuf[n], true); any = true; sumAct += sm[n]; }
            else std::fill(prevMag[n], prevMag[n] + BINS, 0.0f);
        }
        if (! any) return;

        float wn[3], tiltX[3], smearA[3];
        for (int n = 0; n < 3; ++n)
        {
            wn[n] = act[n] ? sm[n] / sumAct : 0.0f;
            tiltX[n] = (fp.tone[n] - 0.5f) * 1.4f;
            smearA[n] = fp.smear[n] * 0.93f;
        }
        const float outGain = std::min(1.5f, sumAct);

        float acc[3][NB] {};
        for (int k = 0; k < BINS; ++k)
        {
            float pr[3] {}, pi[3] {}, mg[3] {}, dom = 0.0f;
            for (int n = 0; n < 3; ++n)
            {
                if (! act[n]) continue;
                const float re = fftBuf[n][2 * k], im = fftBuf[n][2 * k + 1];
                const float m0 = std::sqrt(re * re + im * im);
                if (m0 > 1.0e-12f) { pr[n] = re / m0; pi[n] = im / m0; } else { pr[n] = 1.0f; pi[n] = 0.0f; }
                const float g = juce::jlimit(0.05f, 20.0f, std::exp2(tiltX[n] * lf[k]));
                const float ms = std::max(m0 * g, prevMag[n][k] * smearA[n]);
                prevMag[n][k] = ms; mg[n] = ms;
                dom += wn[n] * ms;
            }
            float eff[3], es = 0.0f;
            for (int n = 0; n < 3; ++n)
            {
                const float share = wn[n] * mg[n] / (dom + 1.0e-12f);
                eff[n] = wn[n] + (share - wn[n]) * fp.morph[n];
                es += eff[n];
            }
            float logs = 0.0f, arith = 0.0f, best = -1.0f; int bn = 0;
            for (int n = 0; n < 3; ++n)
            {
                eff[n] /= std::max(es, 1.0e-12f);
                logs += eff[n] * std::log(mg[n] + 1.0e-6f);
                arith += eff[n] * mg[n];
                const float score = eff[n] * mg[n];
                if (score > best) { best = score; bn = n; }
            }
            outMag[k] = outGain * (0.6f * std::exp(logs) + 0.4f * arith);
            outPr[k] = pr[bn]; outPi[k] = pi[bn];
            const float tot = outMag[k] * (1.0f / (N * 0.25f));
            for (int n = 0; n < 3; ++n) acc[n][bandOf[k]] += eff[n] * tot;
        }

        // ---------------- INSANITY ----------------
        const float ins = fp.insanity;
        if (ins > 0.001f)
        {
            const float warp = 1.0f + ins * 0.35f * std::sin((float) frameCount * 0.021f);
            for (int k = 0; k < BINS; ++k)
            {
                const float src = (float) k / warp; const int i0 = (int) src; const float fr = src - (float) i0;
                mw[k] = (i0 + 1 < BINS) ? outMag[i0] * (1.0f - fr) + outMag[i0 + 1] * fr : 0.0f;
            }
            if (frameCount % 5 == 0)
                for (int b = 0; b < BINS / 8 + 1; ++b) target[b] = rng.next() < ins * 0.5f ? 0.0f : 1.0f;
            const float jit = ins * ins * 2.4f;
            for (int k = 0; k < BINS; ++k)
            {
                mask[k] += (target[k >> 3] - mask[k]) * 0.4f;
                outMag[k] = mw[k] * mask[k];
                const float a = (rng.next() - 0.5f) * jit, c = std::cos(a), s = std::sin(a);
                const float r = outPr[k] * c - outPi[k] * s;
                outPi[k] = outPr[k] * s + outPi[k] * c; outPr[k] = r;
            }
            if (holdFrames > 0) { for (int k = 0; k < BINS; ++k) outMag[k] = prevOut[k]; --holdFrames; }
            else { for (int k = 0; k < BINS; ++k) prevOut[k] = outMag[k];
                   if (rng.next() < ins * 0.06f) holdFrames = 1 + (int) (rng.next() * 3.0f); }
        }

        // ---------------- resynthesis ----------------
        for (int k = 0; k < BINS; ++k) { fftOut[2 * k] = outMag[k] * outPr[k]; fftOut[2 * k + 1] = outMag[k] * outPi[k]; }
        fftOut[1] = 0.0f; fftOut[2 * (BINS - 1) + 1] = 0.0f;
        fft.performRealOnlyInverseTransform(fftOut);
        const float sc = kIfftScale / 1.5f;           // sum of Hann^2 at 75% overlap = 1.5
        for (int i = 0; i < N; ++i)
            ola[(writePos - (uint32_t) N + (uint32_t) i) & (N - 1)] += fftOut[i] * win[i] * sc;

        // ---------------- display bands ----------------
        float last[3] { 0.0f, 0.0f, 0.0f };
        for (int b = 0; b < NB; ++b)
            for (int n = 0; n < 3; ++n)
            {
                if (bandCount[b] > 0)
                {
                    const float x = acc[n][b] / (float) bandCount[b];
                    last[n] = juce::jlimit(0.0f, 1.0f, (20.0f * std::log10(x + 1.0e-9f) + 70.0f) / 60.0f);
                }
                spec[n][b].store(last[n], std::memory_order_relaxed);   // empty low bands repeat the previous value
            }
    }
};

//==============================================================================
struct Limiter
{
    float g = 1.0f;
    float process(float x) noexcept
    {
        if (! std::isfinite(x)) { g = 1.0f; return 0.0f; }
        const float a = std::abs(x);
        const float target = a > 0.9f ? 0.9f / a : 1.0f;
        g += (target - g) * (target < g ? 0.35f : 0.0004f);
        float y = x * g;
        const float ay = std::abs(y);
        if (ay > 0.75f) y = (y < 0 ? -1.0f : 1.0f) * (0.75f + 0.25f * std::tanh((ay - 0.75f) / 0.25f));
        return y;
    }
};
} // namespace styr
