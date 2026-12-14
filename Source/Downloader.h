#pragma once
#include <juce_core/juce_core.h>

// Runs yt-dlp on a background thread, one link at a time, from a queue.
// The UI polls getStatus() on a timer, so nothing here touches the GUI.
class Downloader : private juce::Thread
{
public:
    struct Status
    {
        juce::String message { "Paste a YouTube link and hit Grab." };
        float progress = 0.0f;   // 0..1, or -1 for "working, unknown amount"
        bool busy = false;
        bool isError = false;
        int queued = 0;
        int completedCount = 0;  // bumps every time a file finishes
    };

    Downloader();
    ~Downloader() override;

    void enqueue (const juce::String& url);
    Status getStatus() const;

    static juce::File getOutputFolder();
    static juce::File findTool (const juce::String& name);

    void setStatus (const juce::String& msg, float progress, bool busy, bool isError = false);

private:
    void run() override;
    void process (const juce::String& url);

    mutable juce::CriticalSection lock;
    juce::StringArray queue;
    Status status;
    juce::ChildProcess* activeProcess = nullptr; // guarded by lock

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Downloader)
};
