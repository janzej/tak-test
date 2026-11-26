// TAK Test — preprost testni plugin (gumb za glasnost + merilnik).
// Namen: preveriti, da se plugin pravilno nalozi v Studio One 4 na El Capitanu
// (in v novejsih verzijah), preden gradimo pravi kompresor.

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <atomic>
#include <cmath>

namespace
{
    juce::Font makeFont (float height, bool bold = false)
    {
       #if JUCE_MAJOR_VERSION >= 8
        juce::Font f { juce::FontOptions (height) };
       #else
        juce::Font f (height);
       #endif
        return bold ? f.boldened() : f;
    }

    juce::String architectureName()
    {
       #if defined (__aarch64__) || defined (__arm64__)
        return "Apple Silicon";
       #else
        return "Intel";
       #endif
    }

    const juce::Colour bgColour     { 0xff15131c };
    const juce::Colour panelColour  { 0xff221f2d };
    const juce::Colour accentColour { 0xffffb347 };
    const juce::Colour textColour   { 0xffeae6f2 };
    const juce::Colour dimColour    { 0xff8a8499 };
}

//==============================================================================
class TAKTestProcessor : public juce::AudioProcessor
{
public:
    TAKTestProcessor()
        : AudioProcessor (BusesProperties()
                              .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                              .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
          apvts (*this, nullptr, "PARAMS", createLayout())
    {
        gainParam = apvts.getRawParameterValue ("gain");
    }

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
    {
        juce::AudioProcessorValueTreeState::ParameterLayout layout;
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { "gain", 1 },
            "Gain",
            juce::NormalisableRange<float> (-24.0f, 24.0f, 0.1f),
            0.0f,
            juce::AudioParameterFloatAttributes().withLabel ("dB")));
        return layout;
    }

    //==========================================================================
    void prepareToPlay (double sampleRate, int) override
    {
        smoothedGain.reset (sampleRate, 0.02);
        smoothedGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (gainParam->load()));
        currentSampleRate.store (sampleRate);
    }

    void releaseResources() override {}

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override
    {
        const auto out = layouts.getMainOutputChannelSet();
        if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
            return false;
        return layouts.getMainInputChannelSet() == out;
    }

    using AudioProcessor::processBlock;

    void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) override
    {
        juce::ScopedNoDenormals noDenormals;

        const int numIn      = getTotalNumInputChannels();
        const int numOut     = getTotalNumOutputChannels();
        const int numSamples = buffer.getNumSamples();

        for (int ch = numIn; ch < numOut; ++ch)
            buffer.clear (ch, 0, numSamples);

        smoothedGain.setTargetValue (juce::Decibels::decibelsToGain (gainParam->load()));

        const int numChannels = juce::jmin (numIn, numOut, buffer.getNumChannels());
        float blockPeak = 0.0f;

        for (int i = 0; i < numSamples; ++i)
        {
            const float g = smoothedGain.getNextValue();
            for (int ch = 0; ch < numChannels; ++ch)
            {
                float* data = buffer.getWritePointer (ch);
                data[i] *= g;
                blockPeak = juce::jmax (blockPeak, std::abs (data[i]));
            }
        }

        float prev = peakLevel.load();
        while (blockPeak > prev && ! peakLevel.compare_exchange_weak (prev, blockPeak)) {}
    }

    // Merilnik prebere najvisji vrh od zadnjega branja in ga ponastavi
    float takePeak() { return peakLevel.exchange (0.0f); }
    double getSampleRateForDisplay() const { return currentSampleRate.load(); }

    //==========================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override
    {
        if (auto xml = apvts.copyState().createXml())
            copyXmlToBinary (*xml, destData);
    }

    void setStateInformation (const void* data, int sizeInBytes) override
    {
        if (auto xml = getXmlFromBinary (data, sizeInBytes))
            if (xml->hasTagName (apvts.state.getType()))
                apvts.replaceState (juce::ValueTree::fromXml (*xml));
    }

    juce::AudioProcessorValueTreeState apvts;

private:
    std::atomic<float>* gainParam = nullptr;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> smoothedGain { 1.0f };
    std::atomic<float>  peakLevel { 0.0f };
    std::atomic<double> currentSampleRate { 44100.0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TAKTestProcessor)
};

//==============================================================================
class TAKTestEditor : public juce::AudioProcessorEditor,
                      private juce::Timer
{
public:
    explicit TAKTestEditor (TAKTestProcessor& p)
        : AudioProcessorEditor (&p),
          proc (p),
          gainAttachment (p.apvts, "gain", gainSlider)
    {
        gainSlider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        gainSlider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 22);
        gainSlider.setTextValueSuffix (" dB");
        gainSlider.setColour (juce::Slider::rotarySliderFillColourId,    accentColour);
        gainSlider.setColour (juce::Slider::rotarySliderOutlineColourId, panelColour.brighter (0.2f));
        gainSlider.setColour (juce::Slider::thumbColourId,               textColour);
        gainSlider.setColour (juce::Slider::textBoxTextColourId,         textColour);
        gainSlider.setColour (juce::Slider::textBoxOutlineColourId,      juce::Colours::transparentBlack);
        gainSlider.setDoubleClickReturnValue (true, 0.0);
        addAndMakeVisible (gainSlider);

        infoText = juce::String ("JUCE ") + juce::String (JUCE_MAJOR_VERSION) + "."
                 + juce::String (JUCE_MINOR_VERSION) + "." + juce::String (JUCE_BUILDNUMBER)
                 + "  |  " + juce::AudioProcessor::getWrapperTypeDescription (p.wrapperType)
                 + "  |  " + architectureName();
        osText = juce::SystemStats::getOperatingSystemName();

        setSize (340, 280);
        startTimerHz (30);
    }

    ~TAKTestEditor() override { stopTimer(); }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (bgColour);

        g.setColour (textColour);
        g.setFont (makeFont (22.0f, true));
        g.drawText ("TAK TEST", 20, 14, getWidth() - 40, 28, juce::Justification::centredLeft);

        g.setColour (accentColour);
        g.setFont (makeFont (13.0f, true));
        g.drawText (JucePlugin_Name, 20, 14, getWidth() - 40, 28, juce::Justification::centredRight);

        // Merilnik
        const auto meter = meterBounds();
        g.setColour (panelColour);
        g.fillRect (meter);

        const float db   = juce::Decibels::gainToDecibels (displayLevel, -60.0f);
        const float frac = juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f);
        auto filled = meter.toFloat().withTrimmedTop (meter.getHeight() * (1.0f - frac));
        g.setColour (displayLevel >= 1.0f ? juce::Colours::red : accentColour);
        g.fillRect (filled);

        g.setColour (dimColour);
        g.setFont (makeFont (11.0f));
        g.drawText ("0", meter.getRight() + 4, meter.getY() - 6, 30, 12, juce::Justification::centredLeft);
        g.drawText ("-60", meter.getRight() + 4, meter.getBottom() - 6, 30, 12, juce::Justification::centredLeft);

        // Diagnostika: kaj je nalozeno in kje
        g.setColour (dimColour);
        g.setFont (makeFont (11.5f));
        g.drawText (infoText, 20, getHeight() - 46, getWidth() - 40, 16, juce::Justification::centredLeft);
        g.drawText (osText + "  |  " + juce::String (proc.getSampleRateForDisplay() / 1000.0, 1) + " kHz",
                    20, getHeight() - 28, getWidth() - 40, 16, juce::Justification::centredLeft);
    }

    void resized() override
    {
        gainSlider.setBounds (20, 54, 190, 170);
    }

private:
    juce::Rectangle<int> meterBounds() const { return { 250, 60, 22, 150 }; }

    void timerCallback() override
    {
        const float peak = proc.takePeak();
        displayLevel = juce::jmax (peak, displayLevel * 0.85f);
        if (displayLevel < 1.0e-4f)
            displayLevel = 0.0f;
        repaint (meterBounds().expanded (2));
        repaint (0, getHeight() - 30, getWidth(), 30);   // osvezi frekvenco vzorcenja
    }

    TAKTestProcessor& proc;
    juce::Slider gainSlider;
    juce::AudioProcessorValueTreeState::SliderAttachment gainAttachment;
    juce::String infoText, osText;
    float displayLevel = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TAKTestEditor)
};

juce::AudioProcessorEditor* TAKTestProcessor::createEditor()
{
    return new TAKTestEditor (*this);
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new TAKTestProcessor();
}
