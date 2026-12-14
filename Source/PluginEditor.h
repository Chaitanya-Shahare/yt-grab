#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

// List of downloaded MP3s. Drag a row onto an Ableton track; double-click shows it in Finder.
class FileList : public juce::Component
{
public:
    void setFiles (const juce::Array<juce::File>& newFiles, int width);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override { dragging = false; }
    void mouseDoubleClick (const juce::MouseEvent&) override;

    static constexpr int rowHeight = 34;

private:
    int rowAt (int y) const { return y / rowHeight; }

    juce::Array<juce::File> files;
    int selected = -1;
    bool dragging = false;
};

class YTGrabEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit YTGrabEditor (YTGrabProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void grab (const juce::String& url);
    void refreshFiles();

    YTGrabProcessor& ytProcessor;

    juce::TextEditor urlBox;
    juce::TextButton pasteGrabButton { "Paste & Grab" }, grabButton { "Grab" };
    juce::TextButton openFolderButton { "Open Folder" }, refreshButton { "Refresh" };
    juce::Label statusLabel, hintLabel;
    double progressValue = 0.0;
    juce::ProgressBar progressBar { progressValue };
    juce::Viewport viewport;
    FileList fileList;

    int lastCompleted = -1;
    juce::String localError;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (YTGrabEditor)
};
