#include <vector>

#include "PluginProcessor.h"
#if !OSTINATO_HEADLESS
#include "Components/PluginEditor.h"
#endif
#include "ParametersFactory.h"

PluginProcessor::PluginProcessor()
#if OSTINATO_HEADLESS
        : AudioProcessor(BusesProperties()), // some hosts want audio, but it is silent
#else
        : AudioProcessor(BusesProperties()
                                 .withInput("Input", juce::AudioChannelSet::stereo(), true)
                                 .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
#endif
          parameters(*this, nullptr, juce::Identifier("Ostinato"), ParametersFactory::create()) {
}

const juce::String PluginProcessor::getName() const {
    return "Ostinato";
}

bool PluginProcessor::acceptsMidi() const {
    return true;
}

bool PluginProcessor::producesMidi() const {
    return true;
}

bool PluginProcessor::isMidiEffect() const {
    return true;
}

double PluginProcessor::getTailLengthSeconds() const {
    return 0.0;
}

int PluginProcessor::getNumPrograms() {
    return 1;
}

int PluginProcessor::getCurrentProgram() {
    return 0;
}

void PluginProcessor::setCurrentProgram(int) {
}

const juce::String PluginProcessor::getProgramName(int) {
    return {};
}

void PluginProcessor::changeProgramName(int, const juce::String &) {
}

void PluginProcessor::prepareToPlay(double sampleRate, int maximumExpectedSamplesPerBlock) {
    midiOut.ensureSize(32768);
    midiProcessor.prepareToPlay(sampleRate, maximumExpectedSamplesPerBlock);
    messageReader.startTimer(100);
}

void PluginProcessor::releaseResources() {
    messageReader.stopTimer();
    midiProcessor.reset();
}

void PluginProcessor::reset() {
    midiProcessor.reset();
}

bool PluginProcessor::isBusesLayoutSupported(const BusesLayout &layouts) const {
    juce::ignoreUnused(layouts);
    return true;
}

void PluginProcessor::processBlock(juce::AudioBuffer<float> &buffer, juce::MidiBuffer &midiMessages) {
    buffer.clear();

    const auto posInfo = updateCurrentTimeInfoFromHost();
    lastPosInfo.set(posInfo);

    auto numSamples = buffer.getNumSamples();
    midiOut.clear();
    midiProcessor.process(numSamples, midiMessages, midiOut, posInfo);
    midiMessages.swapWith(midiOut);
}

bool PluginProcessor::hasEditor() const {
    return true;
}

juce::AudioProcessorEditor *PluginProcessor::createEditor() {
#if OSTINATO_HEADLESS
    return nullptr;
#else
    return new PluginEditor(*this, state);
#endif
}

void PluginProcessor::getStateInformation(juce::MemoryBlock &destData) {
    auto parametersCopy = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml(parametersCopy.createXml());
    copyXmlToBinary(*xml, destData);
}

void PluginProcessor::setStateInformation(const void *data, int sizeInBytes) {
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));

    if (xmlState != nullptr)
        if (xmlState->hasTagName(parameters.state.getType()))
            parameters.replaceState(juce::ValueTree::fromXml(*xmlState));
}

juce::AudioPlayHead::CurrentPositionInfo PluginProcessor::updateCurrentTimeInfoFromHost() {
    if (auto *ph = getPlayHead()) {
        juce::AudioPlayHead::CurrentPositionInfo result{};

        if (ph->getCurrentPosition(result)) {
            const auto position = ph->getPosition();
            // can't follow a transport without a position, and steps get lost in huge ones
            if (!position || !(std::abs(position->getPpqPosition().orFallback(1e9)) < 1e9))
                result.isPlaying = result.isRecording = false;
            if (!(result.bpm > 0 && result.bpm < 1e5))
                result.bpm = 120;
            return result;
        }
    }

    // If the host fails to provide the current time, we'll just use default values
    juce::AudioPlayHead::CurrentPositionInfo result{};
    result.resetToDefault();
    return result;
}

juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() {
    return new PluginProcessor();
}
