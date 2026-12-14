#include "PluginProcessor.h"
#include "PluginEditor.h"

YTGrabProcessor::YTGrabProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
}

bool YTGrabProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    return ! out.isDisabled() && out == layouts.getMainInputChannelSet();
}

juce::AudioProcessorEditor* YTGrabProcessor::createEditor()
{
    return new YTGrabEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new YTGrabProcessor();
}
