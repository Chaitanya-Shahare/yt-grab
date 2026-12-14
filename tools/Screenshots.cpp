// Renders the plug-in window to PNGs for the README, without a DAW.
// Run with HOME pointed at a folder containing Music/YT Grab/*.mp3 demo files.
#include "PluginProcessor.h"
#include "PluginEditor.h"

static void snap (YTGrabEditor& ed, const juce::File& out)
{
    for (int i = 0; i < 3; ++i)   // let the editor's timer pick up the status
        juce::MessageManager::getInstance()->runDispatchLoopUntil (120);

    auto img = ed.createComponentSnapshot (ed.getLocalBounds(), true, 2.0f);
    out.deleteFile();
    juce::FileOutputStream os (out);
    juce::PNGImageFormat().writeImageToStream (img, os);
}

class App : public juce::JUCEApplicationBase
{
public:
    const juce::String getApplicationName() override { return "YTGrabScreenshots"; }
    const juce::String getApplicationVersion() override { return "1.0"; }
    bool moreThanOneInstanceAllowed() override { return true; }
    void anotherInstanceStarted (const juce::String&) override {}
    void suspended() override {}
    void resumed() override {}
    void systemRequestedQuit() override { quit(); }
    void unhandledException (const std::exception*, const juce::String&, int) override {}
    void shutdown() override {}

    void initialise (const juce::String& args) override
    {
        const juce::File outDir (args.trim().unquoted());
        outDir.createDirectory();

        YTGrabProcessor proc;
        std::unique_ptr<YTGrabEditor> ed (static_cast<YTGrabEditor*> (proc.createEditor()));

        proc.downloader.setStatus ("Downloading... 64%", 0.64f, true);
        snap (*ed, outDir.getChildFile ("downloading.png"));

        proc.downloader.setStatus ("Done: Lo-fi Rain Ambience (Royalty Free)", 1.0f, false);
        snap (*ed, outDir.getChildFile ("done.png"));

        ed.reset();
        quit();
    }
};

START_JUCE_APPLICATION (App)
