#pragma once
#include "Dsp.h"

inline juce::String slotId(int slot, const char* name) { return juce::String::charToString("abc"[slot]) + "_" + name; }

class StyrProcessor : public juce::AudioProcessor
{
public:
    StyrProcessor();

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "styr"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 1.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    // samples / presets (message thread)
    bool loadSample(int slot, const juce::File& file);
    styr::SamplePtr getSample(int slot) const;
    void savePresetFile(const juce::File&);
    bool loadPresetFile(const juce::File&);
    void randomise();
    void initParams();

    juce::AudioProcessorValueTreeState apvts;
    styr::MorphEngine morph;                       // .spec[][] is read by the TV
    std::atomic<float> scope[512];                 // last output samples for the TV waveform
    std::atomic<uint32_t> scopeW { 0 };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    std::unique_ptr<juce::XmlElement> makeState();
    void applyState(const juce::XmlElement&);
    void render(float* L, float* R, int a, int b);

    std::atomic<float>* pf[3][16] {};
    std::atomic<float>* pb[3][4] {};
    std::atomic<float>* pmix[3] {};
    std::atomic<float>* pM[4] {};                  // layer ADSR
    std::atomic<float>* pIns = nullptr;
    std::atomic<float>* pOut = nullptr;

    juce::String samplePaths[3];
    mutable juce::SpinLock sampleLock;
    styr::SamplePtr samples[3], cur[3];
    styr::SlotParams sp[3];
    styr::FrameParams fp;
    styr::EnvCoef menv;
    styr::Voice voices[8];
    styr::Limiter limiter;
    styr::Rng rng;
    juce::SmoothedValue<float> outGain;
    double sr = 44100.0;
    float dcX = 0, dcY = 0;
    uint64_t voiceClock = 0;
    int scopeDecim = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(StyrProcessor)
};
