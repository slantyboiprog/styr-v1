#pragma once
#include "PluginProcessor.h"

// Layout is drawn on a fixed 1000 x 934 canvas and scaled to the window (see StyrEditor).
namespace ui
{
using namespace juce;
constexpr int kW = 1000, kH = 934;
inline Font monoFont(float h)  { return Font(FontOptions("Courier New", h, Font::bold)); }
inline Font serifFont(float h) { return Font(FontOptions("Times New Roman", h, Font::plain)); }
static const Colour cream(0xffd9d3c3), amber(0xffffb347);

//==============================================================================
struct StyrLnF : LookAndFeel_V4
{
    void drawRotarySlider(Graphics& g, int x, int y, int w, int h, float pos, float, float, Slider& s) override
    {
        const bool light = (bool) s.getProperties()["cream"];
        auto area = Rectangle<float>((float) x, (float) y, (float) w, (float) h);
        float d = (float) (double) s.getProperties().getWithDefault("d", 0.0);       // knob body diameter, set by Knob
        if (d <= 0.0f) d = jmin(area.getWidth(), area.getHeight()) * 0.74f;
        const auto c = area.getCentre();
        const auto r = Rectangle<float>(d, d).withCentre(c);
        const float a0 = MathConstants<float>::pi * -0.75f, a1 = MathConstants<float>::pi * 0.75f, ang = a0 + pos * (a1 - a0);

        g.setColour(cream.withAlpha(0.6f));
        for (int i = 0; i <= 10; ++i)
        {
            const float a = a0 + (a1 - a0) * (float) i / 10.0f;
            g.drawLine(Line<float>(c.getPointOnCircumference(d * 0.55f, a), c.getPointOnCircumference(d * 0.63f, a)), 1.4f);
        }
        g.setColour(Colours::black.withAlpha(0.55f));
        g.fillEllipse(r.translated(0.0f, d * 0.07f).expanded(d * 0.04f));
        g.setColour(Colour(0xcc000000));
        g.fillEllipse(r.expanded(d * 0.05f));

        g.setGradientFill(ColourGradient(light ? Colour(0xfff3ebd3) : Colour(0xff77777c), r.getX() + d * 0.35f, r.getY() + d * 0.28f,
                                         light ? Colour(0xff6e6650) : Colour(0xff0f0f11), r.getRight(), r.getBottom(), true));
        g.fillEllipse(r);
        g.setColour((light ? Colours::black : Colours::white).withAlpha(0.12f));
        for (int i = 0; i < 36; ++i)                                                  // knurled edge
        {
            const float a = MathConstants<float>::twoPi * (float) i / 36.0f;
            g.drawLine(Line<float>(c.getPointOnCircumference(d * 0.43f, a), c.getPointOnCircumference(d * 0.5f, a)), 1.0f);
        }
        const auto cap = r.reduced(d * 0.16f);
        g.setGradientFill(ColourGradient(light ? Colour(0xffddd3b8) : Colour(0xff4c4c50), cap.getX() + cap.getWidth() * 0.4f, cap.getY() + cap.getHeight() * 0.3f,
                                         light ? Colour(0xff9f9579) : Colour(0xff1d1d20), cap.getRight(), cap.getBottom(), true));
        g.fillEllipse(cap);
        g.setColour(light ? Colour(0xffb3261a) : amber);
        g.drawLine(Line<float>(c.getPointOnCircumference(d * 0.14f, ang), c.getPointOnCircumference(d * 0.42f, ang)), jmax(2.2f, d * 0.07f));
    }

    void drawToggleButton(Graphics& g, ToggleButton& btn, bool, bool down) override
    {
        auto b = btn.getLocalBounds().toFloat().reduced(2.0f, 6.0f);
        const bool on = btn.getToggleState() || down;
        g.setColour(Colour(0xff6e6650)); g.fillRoundedRectangle(b.translated(0.0f, 3.0f), 5.0f);
        auto key = b.translated(0.0f, on ? 2.0f : 0.0f);
        g.setGradientFill(ColourGradient(Colour(0xffe5dcc3), 0.0f, key.getY(), Colour(0xffb7ad93), 0.0f, key.getBottom(), false));
        g.fillRoundedRectangle(key, 5.0f);
        g.setColour(Colours::white.withAlpha(0.5f)); g.drawLine(key.getX() + 4, key.getY() + 1, key.getRight() - 4, key.getY() + 1);
        g.setColour(Colour(0xff2a2a2a)); g.setFont(monoFont(11.0f));
        g.drawText(btn.getButtonText(), key.toNearestInt(), Justification::centred);
        const auto led = Rectangle<float>(7.0f, 7.0f).withCentre({ key.getRight() - 9.0f, key.getY() - 1.0f });
        if (btn.getToggleState()) { g.setColour(Colour(0x55ff3a1f)); g.fillEllipse(led.expanded(3.0f)); }
        g.setColour(btn.getToggleState() ? Colour(0xffff3a1f) : Colour(0xff4a1d14)); g.fillEllipse(led);
    }

    void drawButtonBackground(Graphics& g, Button& b, const Colour&, bool, bool down) override
    {
        auto r = b.getLocalBounds().toFloat().reduced(2.0f, 3.0f);
        g.setColour(Colours::black); g.fillRoundedRectangle(r.translated(0.0f, 3.0f), 5.0f);
        r = r.translated(0.0f, down ? 2.0f : 0.0f);
        g.setGradientFill(ColourGradient(Colour(0xff3a3a3a), 0.0f, r.getY(), Colour(0xff1f1f1f), 0.0f, r.getBottom(), false));
        g.fillRoundedRectangle(r, 5.0f);
        g.setColour(Colours::white.withAlpha(0.18f)); g.drawLine(r.getX() + 4, r.getY() + 1, r.getRight() - 4, r.getY() + 1);
    }
    void drawButtonText(Graphics& g, TextButton& b, bool, bool down) override
    {
        g.setColour(Colour(0xffe8dcc0)); g.setFont(monoFont(12.0f));
        g.drawText(b.getButtonText(), b.getLocalBounds().translated(0, down ? 2 : 0), Justification::centred);
    }
};

//==============================================================================
// Rotary knob + name + percentage. 'diameter' is the knob body size in canvas pixels.
class Knob : public Component
{
public:
    std::function<void(String)> onTouch;

    Knob(StyrProcessor& p, const String& id, const String& name, bool light = false, float diameter = 39.0f) : label(name)
    {
        s.setSliderStyle(Slider::RotaryVerticalDrag);
        s.setTextBoxStyle(Slider::NoTextBox, false, 0, 0);
        s.setMouseDragSensitivity(220);
        s.getProperties().set("cream", light);
        s.getProperties().set("d", (double) diameter);
        addAndMakeVisible(s);
        att = std::make_unique<AudioProcessorValueTreeState::SliderAttachment>(p.apvts, id, s);
        auto* prm = p.apvts.getParameter(id);
        s.setDoubleClickReturnValue(true, prm->convertFrom0to1(prm->getDefaultValue()));
        s.onValueChange = [this] { repaint(); if (onTouch) onTouch(label + " " + pctText()); };
    }
    void resized() override { s.setBounds(getLocalBounds().withTrimmedBottom(28)); }
    void paint(Graphics& g) override
    {
        auto b = getLocalBounds();
        g.setFont(monoFont(11.0f)); g.setColour(cream);
        g.drawText(label, b.removeFromBottom(28).removeFromTop(14), Justification::centred);
        g.setFont(monoFont(12.0f)); g.setColour(amber);
        g.drawText(pctText(), getLocalBounds().removeFromBottom(14), Justification::centred);
    }
private:
    String pctText() const { return String((int) std::round(s.getValue())) + "%"; }
    String label; Slider s; std::unique_ptr<AudioProcessorValueTreeState::SliderAttachment> att;
};

//==============================================================================
// One-shot screen: drop / click to load, drag the two amber handles to set where the one-shot starts and ends.
class DropZone : public Component, public FileDragAndDropTarget, private Timer
{
public:
    std::function<void(String)> onTouch;

    DropZone(StyrProcessor& p, int slotIndex)
        : proc(p), slot(slotIndex),
          pStart(*p.apvts.getParameter(slotId(slotIndex, "start"))), pEnd(*p.apvts.getParameter(slotId(slotIndex, "end"))),
          aStart(pStart, [this](float v) { startV = v; repaint(); }),
          aEnd  (pEnd,   [this](float v) { endV = v;   repaint(); })
    {
        startTimerHz(8);
        aStart.sendInitialUpdate(); aEnd.sendInitialUpdate();
    }

    bool isInterestedInFileDrag(const StringArray& f) override { return f.size() > 0 && isAudio(File(f[0])); }
    void fileDragEnter(const StringArray&, int, int) override { over = true; repaint(); }
    void fileDragExit(const StringArray&) override { over = false; repaint(); }
    void filesDropped(const StringArray& f, int, int) override { over = false; proc.loadSample(slot, File(f[0])); refresh(); }

    void mouseMove(const MouseEvent& e) override
    {
        setMouseCursor(hit(e.position) != 0 ? MouseCursor::LeftRightResizeCursor : MouseCursor::NormalCursor);
    }
    void mouseDown(const MouseEvent& e) override
    {
        drag = hit(e.position);
        if (drag == 1) aStart.beginGesture(); else if (drag == 2) aEnd.beginGesture();
    }
    void mouseDrag(const MouseEvent& e) override
    {
        if (drag == 0) return;
        const auto w = waveArea();
        const float pct = std::round(jlimit(0.0f, 100.0f, (e.position.x - w.getX()) / w.getWidth() * 100.0f));
        if (drag == 1) { aStart.setValueAsPartOfGesture(jmin(pct, endV - 1.0f));   touch("START", jmin(pct, endV - 1.0f)); }
        else           { aEnd.setValueAsPartOfGesture(jmax(pct, startV + 1.0f));   touch("END", jmax(pct, startV + 1.0f)); }
    }
    void mouseDoubleClick(const MouseEvent& e) override
    {
        const int h = hit(e.position);
        if (h == 1) aStart.setValueAsCompleteGesture(0.0f);
        else if (h == 2) aEnd.setValueAsCompleteGesture(100.0f);
    }
    void mouseUp(const MouseEvent& e) override
    {
        if (drag != 0) { if (drag == 1) aStart.endGesture(); else aEnd.endGesture(); drag = 0; return; }
        if (! e.mouseWasClicked()) return;
        chooser = std::make_unique<FileChooser>("Choose a one-shot", File(), "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg");
        chooser->launchAsync(FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles, [this](const FileChooser& c)
        { if (c.getResult().existsAsFile()) { proc.loadSample(slot, c.getResult()); refresh(); } });
    }
    void timerCallback() override { if (proc.getSample(slot).get() != shown.get()) refresh(); }

    void paint(Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();
        g.setColour(Colour(0xff0b0d0b)); g.fillRoundedRectangle(b, 7.0f);
        g.setColour(Colours::black.withAlpha(0.6f)); g.drawRoundedRectangle(b.reduced(0.5f), 7.0f, 1.5f);
        g.setColour(over ? slotCol(0) : Colour(0xff5d6a5d));
        { Path p; p.addRoundedRectangle(b.reduced(2.0f), 6.0f); Path d; PathStrokeType(1.0f).createDashedStroke(d, p, std::array<float, 2> { 4.0f, 3.0f }.data(), 2); g.fillPath(d); }

        const auto wave = waveArea();
        if (shown != nullptr)
        {
            g.setColour(slotCol(slot).withAlpha(0.15f)); g.fillRect(wave.getX(), wave.getCentreY() - 0.5f, wave.getWidth(), 1.0f);
            const auto& pk = shown->peaks; const float bw = wave.getWidth() / (float) pk.size();
            g.setColour(slotCol(slot).withAlpha(0.9f));
            for (size_t i = 0; i < pk.size(); ++i)
                g.fillRect(wave.getX() + (float) i * bw, wave.getCentreY() - pk[i] * wave.getHeight() * 0.5f, jmax(1.0f, bw * 0.8f), jmax(1.0f, pk[i] * wave.getHeight()));
        }

        // outside the trim is dimmed, the two handles mark START and END
        const float xs = xOf(startV), xe = xOf(endV);
        g.setColour(Colours::black.withAlpha(0.62f));
        g.fillRect(wave.getX(), wave.getY(), xs - wave.getX(), wave.getHeight());
        g.fillRect(xe, wave.getY(), wave.getRight() - xe, wave.getHeight());
        for (float x : { xs, xe })
        {
            g.setColour(amber.withAlpha(0.35f)); g.fillRect(x - 3.0f, wave.getY(), 6.0f, wave.getHeight());
            g.setColour(amber);                   g.fillRect(x - 1.0f, wave.getY(), 2.0f, wave.getHeight());
            g.fillRoundedRectangle(x - 5.0f, wave.getY() - 3.0f, 10.0f, 8.0f, 2.0f);
            g.fillRoundedRectangle(x - 5.0f, wave.getBottom() - 5.0f, 10.0f, 8.0f, 2.0f);
        }

        g.setFont(monoFont(11.0f));
        auto strip = getLocalBounds().removeFromBottom(18).reduced(8, 0);
        g.setColour(amber);
        g.drawText("S " + String((int) std::round(startV)) + "%  E " + String((int) std::round(endV)) + "%", strip.removeFromRight(108), Justification::centredRight);
        g.setColour(Colour(0xff8fbf9a));
        if (shown != nullptr) g.drawText(shown->name.toUpperCase(), strip, Justification::centredLeft, true);
        else { g.setColour(Colour(0xff6f8a76)); g.drawText("DROP ONE-SHOT HERE", wave.toNearestInt(), Justification::centred); }
    }
    bool hasSample() const { return shown != nullptr; }
    static Colour slotCol(int i) { static const Colour c[3] = { Colour(0xff7dffa6), Colour(0xffffb040), Colour(0xff5ac8ff) }; return c[i]; }
private:
    static bool isAudio(const File& f) { return f.hasFileExtension("wav;aif;aiff;flac;mp3;ogg"); }
    void refresh() { shown = proc.getSample(slot); repaint(); if (auto* p = getParentComponent()) p->repaint(); }
    void touch(const String& what, float v) { if (onTouch) onTouch(what + " " + String((int) v) + "%"); }

    Rectangle<float> waveArea() const { return getLocalBounds().toFloat().reduced(6.0f, 4.0f).withTrimmedBottom(18.0f); }
    float xOf(float pct) const { const auto w = waveArea(); return w.getX() + w.getWidth() * pct / 100.0f; }
    int hit(Point<float> p) const                                        // 1 = start handle, 2 = end handle, 0 = none
    {
        if (! waveArea().expanded(0.0f, 6.0f).contains(p)) return 0;
        const float ds = std::abs(p.x - xOf(startV)), de = std::abs(p.x - xOf(endV));
        if (jmin(ds, de) > 9.0f) return 0;
        return ds <= de ? 1 : 2;
    }

    StyrProcessor& proc; int slot;
    RangedAudioParameter& pStart; RangedAudioParameter& pEnd;
    float startV = 0.0f, endV = 100.0f;
    ParameterAttachment aStart, aEnd;
    int drag = 0; bool over = false; styr::SamplePtr shown; std::unique_ptr<FileChooser> chooser;
};

//==============================================================================
// Monitor: heart-monitor trace of the output, knob readouts top left, insanity bottom right.
class CrtScreen : public Component, private Timer
{
public:
    explicit CrtScreen(StyrProcessor& p) : proc(p), insanity(p.apvts.getRawParameterValue("insanity"))
    {
        trace.fill(0.0f);
        startTimerHz(30);
    }
    void setOsd(const String& t) { osd = t; osdTicks = 75; }

    // 3 new points per frame taken from the processor's scope ring, written left to right
    void timerCallback() override
    {
        const uint32_t w = proc.scopeW.load(std::memory_order_relaxed);
        for (int k = 2; k >= 0; --k)
        {
            const float v = proc.scope[(w - 1u - (uint32_t) (k * 170)) & 511u].load(std::memory_order_relaxed);
            trace[(size_t) head] = jlimit(-1.0f, 1.0f, v * 2.4f);
            head = (head + 1) % TR;
        }
        if (osdTicks > 0 && --osdTicks == 0) osd = {};
        repaint();
    }

    void paint(Graphics& g) override
    {
        const auto b = getLocalBounds().toFloat();
        Path clip; clip.addRoundedRectangle(b, 30.0f);
        g.saveState(); g.reduceClipRegion(clip, {});
        g.fillAll(Colour(0xff020402));

        const auto wb = b.reduced(b.getWidth() * 0.05f, 0.0f);
        const float wc = b.getCentreY(), amp = b.getHeight() * 0.3f;
        auto X = [&](int i) { return wb.getX() + wb.getWidth() * (float) i / (float) (TR - 1); };
        auto Y = [&](int i) { return wc - trace[(size_t) i] * amp; };
        constexpr int gap = 14, N = TR - gap, CH = 6;                    // small gap ahead of the head, like a hospital monitor
        const PathStrokeType::JointStyle js = PathStrokeType::curved;
        for (int j0 = 0; j0 < N - 1; j0 += CH)
        {
            const float al = std::pow((float) j0 / (float) N, 1.6f) * 0.95f + 0.05f;   // old samples fade out
            Path p; int prev = -1;
            for (int j = j0; j <= jmin(N - 1, j0 + CH); ++j)
            {
                const int i = (head + gap + j) % TR;
                if (prev < 0 || i < prev) p.startNewSubPath(X(i), Y(i)); else p.lineTo(X(i), Y(i));
                prev = i;
            }
            g.setColour(Colour(0xff55ff99).withAlpha(0.12f * al)); g.strokePath(p, PathStrokeType(8.0f, js, PathStrokeType::rounded));
            g.setColour(Colour(0xff55ff99).withAlpha(0.25f * al)); g.strokePath(p, PathStrokeType(4.0f, js, PathStrokeType::rounded));
            g.setColour(Colour(0xffb5ffd0).withAlpha(al));         g.strokePath(p, PathStrokeType(1.8f, js, PathStrokeType::rounded));
        }
        const int hi = (head - 1 + TR) % TR;                              // bright dot at the newest sample
        g.setColour(Colour(0x5955ff99)); g.fillEllipse(Rectangle<float>(14.0f, 14.0f).withCentre({ X(hi), Y(hi) }));
        g.setColour(Colour(0xffe8fff0)); g.fillEllipse(Rectangle<float>(5.2f, 5.2f).withCentre({ X(hi), Y(hi) }));

        if (osd.isNotEmpty())                                            // knob readouts, top left
        {
            g.setFont(monoFont(jmax(15.0f, std::round(b.getHeight() * 0.075f))));
            const auto t = Rectangle<float>(b.getWidth() * 0.05f, b.getHeight() * 0.05f, b.getWidth() * 0.9f, b.getHeight() * 0.1f).toNearestInt();
            g.setColour(Colour(0xff33ff99).withAlpha(0.25f)); g.drawText(osd, t.expanded(1), Justification::centredLeft);
            g.setColour(Colour(0xff7dffa6)); g.drawText(osd, t, Justification::centredLeft);
        }

        {                                                                // insanity readout, bottom right
            const String txt = "INSANITY " + String((int) std::round(insanity->load())) + "%";
            const auto r = Rectangle<float>(b.getWidth() * 0.05f, b.getHeight() * 0.87f, b.getWidth() * 0.9f, b.getHeight() * 0.1f).toNearestInt();
            g.setFont(monoFont(std::round(b.getHeight() * 0.062f)));
            g.setColour(Colour(0xff33ff99).withAlpha(0.25f)); g.drawText(txt, r.expanded(1), Justification::centredRight);
            g.setColour(Colour(0xff7dffa6)); g.drawText(txt, r, Justification::centredRight);
        }

        g.setColour(Colours::black.withAlpha(0.26f));
        for (float y = 0.0f; y < b.getHeight(); y += 3.0f) g.fillRect(0.0f, y, b.getWidth(), 1.4f);
        ColourGradient vg(Colours::transparentBlack, b.getCentreX(), b.getCentreY(), Colour(0xd8000000), b.getX(), b.getY(), true);
        vg.addColour(0.55, Colours::transparentBlack);
        g.setGradientFill(vg); g.fillRect(b);
        g.restoreState();
    }
private:
    static constexpr int TR = 280;
    StyrProcessor& proc; std::atomic<float>* insanity;
    std::array<float, (size_t) TR> trace; int head = 0;
    String osd; int osdTicks = 0;
};

//==============================================================================
// Shows the layer ADSR on a real time axis, using the same times and shapes as the DSP:
// attack = linear ramp over A, decay = exponential to sustain (99% at D), release = exponential (-60 dB at R).
class EnvScope : public Component, private Timer
{
public:
    explicit EnvScope(StyrProcessor& p)
    {
        static const char* ids[] = { "m_atk", "m_dec", "m_sus", "m_rel" };
        for (int i = 0; i < 4; ++i) v[i] = p.apvts.getRawParameterValue(ids[i]);
        startTimerHz(15);
    }
    void timerCallback() override
    {
        bool changed = false;
        for (int i = 0; i < 4; ++i) { const float x = v[i]->load(); if (x != last[i]) { last[i] = x; changed = true; } }
        if (changed) repaint();
    }
    void paint(Graphics& g) override
    {
        const auto b = getLocalBounds().toFloat();
        g.setColour(Colour(0xff0b0d0b)); g.fillRoundedRectangle(b, 7.0f);
        g.setColour(Colours::black.withAlpha(0.6f)); g.drawRoundedRectangle(b.reduced(0.5f), 7.0f, 1.5f);

        const double A = 0.001 * std::pow(2000.0, last[0] * 0.01), D = 0.005 * std::pow(600.0, last[1] * 0.01), R = 0.005 * std::pow(800.0, last[3] * 0.01);
        const double sus = jlimit(0.0, 1.0, last[2] * 0.01), hold = std::max(0.3 * (A + D + R), 0.02), T = A + D + hold + R;
        const float padX = 7.0f, top = 7.0f, bot = b.getHeight() - 18.0f, w = b.getWidth() - 2.0f * padX;
        auto X = [&](double t) { return padX + w * (float) (t / T); };
        auto Y = [&](double l) { return bot - (float) l * (bot - top); };

        g.setColour(Colour(0xff7dffa6).withAlpha(0.10f));
        for (int i = 0; i <= 4; ++i) g.drawHorizontalLine((int) (top + (bot - top) * (float) i / 4.0f), padX, b.getWidth() - padX);
        g.setColour(Colour(0xff7dffa6).withAlpha(0.22f));                           // stage boundaries
        for (double t : { A, A + D, A + D + hold }) g.drawVerticalLine((int) X(t), top, bot);

        Path p; p.startNewSubPath(X(0.0), Y(0.0)); p.lineTo(X(A), Y(1.0));
        for (int i = 1; i <= 40; ++i) { const double f = i / 40.0; p.lineTo(X(A + D * f), Y(sus + (1.0 - sus) * std::exp(-4.6 * f))); }
        p.lineTo(X(A + D + hold), Y(sus));
        for (int i = 1; i <= 40; ++i) { const double f = i / 40.0; p.lineTo(X(A + D + hold + R * f), Y(sus * std::exp(-6.9 * f))); }
        p.lineTo(X(T), Y(0.0));
        Path fill(p); fill.lineTo(X(T), bot); fill.lineTo(X(0.0), bot); fill.closeSubPath();
        g.setColour(Colour(0xff55ff99).withAlpha(0.12f)); g.fillPath(fill);
        g.setColour(Colour(0xff55ff99).withAlpha(0.18f)); g.strokePath(p, PathStrokeType(3.5f, PathStrokeType::curved));
        g.setColour(Colour(0xffb5ffd0));                  g.strokePath(p, PathStrokeType(1.5f, PathStrokeType::curved));

        // exact readout under the curve
        const String l[] = { "A", "D", "S", "R" };
        const String val[] = { fmtT(A), fmtT(D), String(roundToInt(sus * 100.0)) + "%", fmtT(R) };
        const float fh = 10.0f, cw = 0.6f * fh;
        g.setFont(monoFont(fh));
        for (int i = 0; i < 4; ++i)
        {
            const float cx = b.getWidth() * ((float) i + 0.5f) / 4.0f, vw = cw * (float) val[i].length();
            const auto row = Rectangle<float>(0.0f, b.getHeight() - 16.0f, 40.0f, 14.0f);
            g.setColour(Colour(0xff6f8a76)); g.drawText(l[i], row.withCentre({ cx - vw * 0.5f - 6.0f, row.getCentreY() }).toNearestInt(), Justification::centred);
            g.setColour(Colour(0xff7dffa6)); g.drawText(val[i], Rectangle<float>(vw + 8.0f, 14.0f).withCentre({ cx + 6.0f, row.getCentreY() }).toNearestInt(), Justification::centred);
        }
    }
private:
    static String fmtT(double t) { return t < 1.0 ? String(roundToInt(t * 1000.0)) + "ms" : String(t, t < 10.0 ? 2 : 1) + "s"; }
    std::atomic<float>* v[4] {}; float last[4] { -1, -1, -1, -1 };
};

//==============================================================================
// One controller deck, 314 x 482.
class ControllerPanel : public Component
{
public:
    static constexpr int W = 314, H = 482;

    ControllerPanel(StyrProcessor& p, int s, std::function<void(String)> touch) : slot(s), drop(p, s)
    {
        addAndMakeVisible(drop);
        static const char* mainIds[] = { "frag", "scatter", "morph", "smear", "pitch", "tone" };
        static const char* mainLbl[] = { "FRAG", "SCATTER", "MORPH", "SMEAR", "PITCH", "TONE" };
        static const char* gIds[]    = { "gsize", "grate", "gpos", "gspray" };
        static const char* gLbl[]    = { "G-SIZE", "G-RATE", "G-POS", "G-SPRAY" };
        static const char* eIds[]    = { "atk", "dec", "sus", "rel" };
        static const char* eLbl[]    = { "ATTACK", "DECAY", "SUSTAIN", "RELEASE" };
        static const char* bIds[]    = { "rev", "frz", "loop", "gon" };
        static const char* bLbl[]    = { "REV", "FREEZE", "LOOP", "GRAIN" };
        const String S = String::charToString("ABC"[s]);
        drop.onTouch = [S, touch](String t) { touch("SLOT " + S + " " + t); };
        for (int i = 0; i < 6; ++i) add(p, slotId(s, mainIds[i]), mainLbl[i], S, touch);
        for (int i = 0; i < 4; ++i) add(p, slotId(s, gIds[i]), gLbl[i], S, touch);
        for (int i = 0; i < 4; ++i) add(p, slotId(s, eIds[i]), eLbl[i], S, touch);
        for (int i = 0; i < 4; ++i)
        {
            btn[i].setButtonText(bLbl[i]); addAndMakeVisible(btn[i]);
            att[i] = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment>(p.apvts, slotId(s, bIds[i]), btn[i]);
        }
    }
    void resized() override
    {
        drop.setBounds(7, 28, 300, 100);
        for (int i = 0; i < 6; ++i) knobs[(size_t) i]->setBounds(7 + i * 50, 148, 50, 78);
        for (int i = 0; i < 4; ++i) knobs[(size_t) (6 + i)]->setBounds(7 + i * 75, 252, 75, 78);
        for (int i = 0; i < 4; ++i) knobs[(size_t) (10 + i)]->setBounds(7 + i * 75, 356, 75, 78);
        for (int i = 0; i < 4; ++i) btn[i].setBounds(7 + i * 75, 444, 75, 34);
    }
    void paint(Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();
        g.setGradientFill(ColourGradient(Colour(0xff2e2e32), 0.0f, 0.0f, Colour(0xff26262a), 0.0f, b.getBottom(), false));
        g.fillRoundedRectangle(b, 12.0f);
        g.setColour(Colours::white.withAlpha(0.12f)); g.drawRoundedRectangle(b.reduced(0.5f), 12.0f, 1.0f);
        for (float x : { 11.0f, b.getRight() - 11.0f }) screw(g, x, 12.0f);
        g.setColour(cream); g.setFont(monoFont(13.0f));
        g.drawText("CONTROLLER " + String::charToString("ABC"[slot]), 24, 3, 200, 20, Justification::centredLeft);
        g.setColour(drop.hasSample() ? Colour(0xff3dff7a) : Colour(0xff1d3d27)); g.fillEllipse(b.getRight() - 34.0f, 8.0f, 10.0f, 10.0f);
        section(g, "FRAGMENT / MORPH", 132, 100);
        section(g, "GRANULIZER", 236, 100);
        section(g, "ENVELOPE", 340, 100);
    }
    static void screw(Graphics& g, float x, float y)
    {
        g.setGradientFill(ColourGradient(Colour(0xffdddddd), x - 2, y - 2, Colour(0xff333333), x + 4, y + 4, true));
        g.fillEllipse(x - 4.5f, y - 4.5f, 9.0f, 9.0f);
    }
private:
    void add(StyrProcessor& p, const String& id, const String& lbl, const String& S, std::function<void(String)> touch)
    {
        auto k = std::make_unique<Knob>(p, id, lbl);
        k->onTouch = [S, touch](String t) { touch("SLOT " + S + " " + t); };
        addAndMakeVisible(*k); knobs.push_back(std::move(k));
    }
    void section(Graphics& g, const String& t, int y, int h)
    {
        g.setColour(Colour(0x33000000)); g.fillRoundedRectangle(4.0f, (float) y, 306.0f, (float) h, 8.0f);
        g.setColour(Colour(0xffc9a35b)); g.setFont(monoFont(11.0f)); g.drawText(t, 14, y + 3, 240, 14, Justification::centredLeft);
    }
    int slot; DropZone drop; std::vector<std::unique_ptr<Knob>> knobs; ToggleButton btn[4];
    std::unique_ptr<AudioProcessorValueTreeState::ButtonAttachment> att[4];
};

//==============================================================================
class Rig : public Component
{
public:
    explicit Rig(StyrProcessor& p) : proc(p), crt(p), envScope(p)
    {
        auto touch = [this](String t) { crt.setOsd(t); };
        for (int s = 0; s < 3; ++s)
        {
            panels[s] = std::make_unique<ControllerPanel>(p, s, touch); addAndMakeVisible(*panels[s]);
            mix[s] = std::make_unique<Knob>(p, "mix_" + String::charToString("abc"[s]), "MIX " + String::charToString("ABC"[s]), true, 76.0f);
            mix[s]->onTouch = touch; addAndMakeVisible(*mix[s]);
        }
        insanity = std::make_unique<Knob>(p, "insanity", "INSANITY", true, 92.0f); insanity->onTouch = touch; addAndMakeVisible(*insanity);
        output = std::make_unique<Knob>(p, "output", "OUTPUT", false, 66.0f);      output->onTouch = touch;   addAndMakeVisible(*output);
        addAndMakeVisible(crt);
        addAndMakeVisible(envScope);
        static const char* mIds[] = { "m_atk", "m_dec", "m_sus", "m_rel" };
        static const char* mLbl[] = { "ATTACK", "DECAY", "SUSTAIN", "RELEASE" };
        for (int i = 0; i < 4; ++i)
        {
            layerEnv[i] = std::make_unique<Knob>(p, mIds[i], mLbl[i]);
            layerEnv[i]->onTouch = [touch](String t) { touch("LAYER " + t); };
            addAndMakeVisible(*layerEnv[i]);
        }
        const char* names[] = { "SAVE", "LOAD", "DICE", "INIT" };
        for (int i = 0; i < 4; ++i) { btns[i].setButtonText(names[i]); addAndMakeVisible(btns[i]); }
        btns[0].onClick = [this] { chooser = std::make_unique<FileChooser>("Save preset", File(), "*.styr");
            chooser->launchAsync(FileBrowserComponent::saveMode | FileBrowserComponent::canSelectFiles | FileBrowserComponent::warnAboutOverwriting,
                [this](const FileChooser& c) { if (c.getResult() != File()) { proc.savePresetFile(c.getResult().withFileExtension("styr")); crt.setOsd("PRESET SAVED"); } }); };
        btns[1].onClick = [this] { chooser = std::make_unique<FileChooser>("Load preset", File(), "*.styr");
            chooser->launchAsync(FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles,
                [this](const FileChooser& c) { if (c.getResult().existsAsFile() && proc.loadPresetFile(c.getResult())) crt.setOsd("PRESET LOADED"); }); };
        btns[2].onClick = [this] { proc.randomise(); crt.setOsd("DICE ROLLED"); };
        btns[3].onClick = [this] { proc.initParams(); crt.setOsd("INIT"); };
    }

    void resized() override
    {
        crt.setBounds(36, 36, 580, 216);
        for (int i = 0; i < 4; ++i) layerEnv[i]->setBounds(48 + i * 75, 276, 75, 78);
        envScope.setBounds(360, 272, 244, 82);
        for (int i = 0; i < 3; ++i)
        {
            panels[i]->setBounds(20 + i * 323, 432, ControllerPanel::W, ControllerPanel::H);
            mix[i]->setBounds(652 + i * 104, 36, 104, 153);
        }
        output->setBounds(652, 195, 104, 153);
        insanity->setBounds(756, 195, 208, 153);
        for (int i = 0; i < 4; ++i) btns[i].setBounds(652 + i * 79, 354, 75, 38);
    }

    void paint(Graphics& g) override
    {
        const auto all = getLocalBounds().toFloat();
        g.setGradientFill(ColourGradient(Colour(0xff2a211a), all.getCentreX(), 0.0f, Colour(0xff0e0c0a), all.getCentreX(), all.getBottom(), false)); g.fillAll();

        // wooden TV cabinet
        const Rectangle<float> tv(12, 12, 976, 404);
        g.setGradientFill(ColourGradient(Colour(0xff8b6b45), tv.getX(), tv.getY(), Colour(0xff4a331c), tv.getRight(), tv.getBottom(), false));
        g.fillRoundedRectangle(tv, 22.0f);
        Random rnd(7); g.setColour(Colours::black.withAlpha(0.07f));
        for (int i = 0; i < 80; ++i) { const float y = 14.0f + rnd.nextFloat() * 400.0f; g.drawLine(16.0f, y, 984.0f, y + rnd.nextFloat() * 3.0f, 1.0f); }
        g.setColour(Colours::white.withAlpha(0.18f)); g.drawRoundedRectangle(tv.reduced(1.0f), 22.0f, 1.5f);

        // bezel around the glass, with the small brand plate underneath
        const Rectangle<float> bez(24, 24, 604, 380);
        g.setColour(Colour(0xff111111)); g.fillRoundedRectangle(bez, 18.0f);
        g.setColour(Colours::white.withAlpha(0.12f)); g.drawRoundedRectangle(bez.reduced(0.5f), 18.0f, 1.0f);
        g.setColour(Colours::white.withAlpha(0.05f)); g.fillRoundedRectangle(36.0f, 258.0f, 580.0f, 100.0f, 8.0f);   // layer envelope strip
        g.setColour(Colour(0xffc9a35b)); g.setFont(monoFont(11.0f)); g.drawText("LAYER ENVELOPE", 48, 261, 240, 14, Justification::centredLeft);
        nameplate(g, { 280, 370, 92, 24 });

        // side panel
        const Rectangle<float> side(640, 24, 336, 380);
        g.setGradientFill(ColourGradient(Colour(0xff2b2b2b), 0.0f, side.getY(), Colour(0xff1a1a1a), 0.0f, side.getBottom(), false));
        g.fillRoundedRectangle(side, 14.0f);

        // deck
        const Rectangle<float> deck(12, 424, 976, 498);
        g.setGradientFill(ColourGradient(Colour(0xffd6ccb5), 0.0f, deck.getY(), Colour(0xffa39a84), 0.0f, deck.getBottom(), false));
        g.fillRoundedRectangle(deck, 16.0f);
        g.setColour(Colours::white.withAlpha(0.5f)); g.drawLine(30.0f, 426.0f, 970.0f, 426.0f, 2.0f);
    }

private:
    void nameplate(Graphics& g, Rectangle<float> r)                       // small and low-contrast on purpose
    {
        g.setColour(Colours::black.withAlpha(0.45f)); g.fillRoundedRectangle(r.translated(0.0f, 1.0f), 4.0f);
        g.setGradientFill(ColourGradient(Colour(0xff8d9096), 0.0f, r.getY(), Colour(0xff62656b), 0.0f, r.getBottom(), false));
        g.fillRoundedRectangle(r, 4.0f);
        g.setColour(Colours::white.withAlpha(0.22f)); g.drawRoundedRectangle(r.reduced(0.5f), 3.5f, 1.0f);
        g.setFont(serifFont(20.0f));
        const auto t = r.toNearestInt();
        g.setColour(Colours::white.withAlpha(0.22f)); g.drawText("styr", t.translated(0, 1), Justification::centred);
        g.setColour(Colour(0xff3b3e44));              g.drawText("styr", t, Justification::centred);
    }

    StyrProcessor& proc; CrtScreen crt; EnvScope envScope;
    std::unique_ptr<Knob> layerEnv[4];
    std::unique_ptr<ControllerPanel> panels[3]; std::unique_ptr<Knob> mix[3], insanity, output;
    TextButton btns[4]; std::unique_ptr<FileChooser> chooser;
};
} // namespace ui

//==============================================================================
class StyrEditor : public juce::AudioProcessorEditor
{
public:
    explicit StyrEditor(StyrProcessor&);
    ~StyrEditor() override;
    void resized() override;
private:
    ui::StyrLnF lnf;
    ui::Rig rig;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(StyrEditor)
};
