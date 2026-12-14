#include "PluginEditor.h"

namespace Colours
{
    const juce::Colour bg     { 0xff1e1f22 };
    const juce::Colour panel  { 0xff2a2c30 };
    const juce::Colour accent { 0xffff5a36 };
    const juce::Colour text   { 0xffe8e8e8 };
    const juce::Colour dim    { 0xff9a9ca1 };
    const juce::Colour error  { 0xffff6b6b };
}

//==============================================================================
void FileList::setFiles (const juce::Array<juce::File>& newFiles, int width)
{
    files = newFiles;
    selected = files.isEmpty() ? -1 : 0;
    setSize (width, juce::jmax (1, files.size()) * rowHeight);
    repaint();
}

void FileList::paint (juce::Graphics& g)
{
    if (files.isEmpty())
    {
        g.setColour (Colours::dim);
        g.setFont (14.0f);
        g.drawText ("No downloads yet.", getLocalBounds().reduced (10, 0), juce::Justification::centredLeft);
        return;
    }

    for (int i = 0; i < files.size(); ++i)
    {
        auto row = juce::Rectangle<int> (0, i * rowHeight, getWidth(), rowHeight);

        if (i == selected)
        {
            g.setColour (Colours::accent.withAlpha (0.25f));
            g.fillRect (row);
        }

        const auto& f = files.getReference (i);
        const auto sizeMB = juce::String ((double) f.getSize() / (1024.0 * 1024.0), 1) + " MB";

        g.setColour (Colours::dim);
        g.setFont (12.0f);
        g.drawText (sizeMB, row.removeFromRight (70).reduced (8, 0), juce::Justification::centredRight);

        g.setColour (Colours::text);
        g.setFont (14.0f);
        g.drawText (juce::String (juce::CharPointer_UTF8 ("\xe2\x99\xab  ")) + f.getFileNameWithoutExtension(),
                    row.reduced (10, 0), juce::Justification::centredLeft, true);

        g.setColour (Colours::bg);
        g.drawHorizontalLine ((i + 1) * rowHeight - 1, 0.0f, (float) getWidth());
    }
}

void FileList::mouseDown (const juce::MouseEvent& e)
{
    const auto row = rowAt (e.y);
    selected = juce::isPositiveAndBelow (row, files.size()) ? row : -1;
    repaint();
}

void FileList::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging || selected < 0 || e.getDistanceFromDragStart() < 5)
        return;

    dragging = true;
    juce::DragAndDropContainer::performExternalDragDropOfFiles (
        { files[selected].getFullPathName() }, false, this, [this] { dragging = false; });
}

void FileList::mouseDoubleClick (const juce::MouseEvent& e)
{
    const auto row = rowAt (e.y);
    if (juce::isPositiveAndBelow (row, files.size()))
        files[row].revealToUser();
}

//==============================================================================
YTGrabEditor::YTGrabEditor (YTGrabProcessor& p)
    : AudioProcessorEditor (&p), ytProcessor (p)
{
    auto& lf = getLookAndFeel();
    lf.setColour (juce::TextButton::buttonColourId, Colours::panel);
    lf.setColour (juce::TextButton::textColourOffId, Colours::text);
    lf.setColour (juce::ProgressBar::foregroundColourId, Colours::accent);
    lf.setColour (juce::ProgressBar::backgroundColourId, Colours::panel);

    urlBox.setTextToShowWhenEmpty ("Paste a YouTube link here...", Colours::dim);
    urlBox.setColour (juce::TextEditor::backgroundColourId, Colours::panel);
    urlBox.setColour (juce::TextEditor::textColourId, Colours::text);
    urlBox.setColour (juce::TextEditor::outlineColourId, Colours::panel);
    urlBox.setColour (juce::TextEditor::focusedOutlineColourId, Colours::accent);
    urlBox.setFont (juce::FontOptions (15.0f));
    urlBox.setIndents (10, 8);
    urlBox.onReturnKey = [this] { grab (urlBox.getText()); };
    addAndMakeVisible (urlBox);

    // Live sometimes keeps the keyboard for itself, so this button reads the
    // clipboard directly: copy the link in your browser, click, done.
    pasteGrabButton.setColour (juce::TextButton::buttonColourId, Colours::accent);
    pasteGrabButton.onClick = [this]
    {
        const auto clip = juce::SystemClipboard::getTextFromClipboard().trim();
        urlBox.setText (clip, false);
        grab (clip);
    };
    addAndMakeVisible (pasteGrabButton);

    grabButton.onClick = [this] { grab (urlBox.getText()); };
    addAndMakeVisible (grabButton);

    statusLabel.setFont (juce::FontOptions (13.0f));
    statusLabel.setColour (juce::Label::textColourId, Colours::text);
    addAndMakeVisible (statusLabel);

    progressBar.setPercentageDisplay (false);
    addAndMakeVisible (progressBar);

    hintLabel.setText ("Drag a file onto a track. Double-click to show in Finder.", juce::dontSendNotification);
    hintLabel.setFont (juce::FontOptions (12.0f));
    hintLabel.setColour (juce::Label::textColourId, Colours::dim);
    addAndMakeVisible (hintLabel);

    viewport.setViewedComponent (&fileList, false);
    viewport.setScrollBarsShown (true, false);
    addAndMakeVisible (viewport);

    openFolderButton.onClick = [] { Downloader::getOutputFolder().createDirectory(); Downloader::getOutputFolder().startAsProcess(); };
    addAndMakeVisible (openFolderButton);

    refreshButton.onClick = [this] { refreshFiles(); };
    addAndMakeVisible (refreshButton);

    setSize (560, 420);
    timerCallback();
    startTimerHz (15);
}

void YTGrabEditor::grab (const juce::String& rawUrl)
{
    // Strip stray backslashes that zsh adds when you paste a URL into Terminal.
    const auto url = rawUrl.trim().removeCharacters ("\\");

    if (! url.startsWithIgnoreCase ("http"))
    {
        localError = "That doesn't look like a link. Copy the YouTube URL first.";
        return;
    }

    localError.clear();
    ytProcessor.downloader.enqueue (url);
    urlBox.clear();
}

void YTGrabEditor::refreshFiles()
{
    auto files = Downloader::getOutputFolder().findChildFiles (juce::File::findFiles, false, "*.mp3");

    std::sort (files.begin(), files.end(), [] (const juce::File& a, const juce::File& b)
               { return a.getLastModificationTime() > b.getLastModificationTime(); });

    fileList.setFiles (files, viewport.getMaximumVisibleWidth());
}

void YTGrabEditor::timerCallback()
{
    const auto s = ytProcessor.downloader.getStatus();

    auto msg = s.message;
    if (s.queued > 0)
        msg += "   (" + juce::String (s.queued) + " more queued)";

    const bool showLocalError = localError.isNotEmpty() && ! s.busy;
    statusLabel.setText (showLocalError ? localError : msg, juce::dontSendNotification);
    statusLabel.setColour (juce::Label::textColourId, (showLocalError || s.isError) ? Colours::error : Colours::text);

    progressValue = (double) s.progress;
    progressBar.setVisible (s.busy);

    if (s.completedCount != lastCompleted)
    {
        lastCompleted = s.completedCount;
        refreshFiles();
    }
}

void YTGrabEditor::paint (juce::Graphics& g)
{
    g.fillAll (Colours::bg);

    g.setColour (Colours::text);
    g.setFont (juce::FontOptions (20.0f, juce::Font::bold));
    g.drawText ("YT Grab", 16, 12, 200, 28, juce::Justification::centredLeft);

    g.setColour (Colours::dim);
    g.setFont (juce::FontOptions (12.0f));
    g.drawText ("YouTube link to MP3, straight into Live", 110, 12, 300, 28, juce::Justification::centredLeft);

    g.setColour (Colours::panel);
    g.fillRect (viewport.getBounds().expanded (1));
}

void YTGrabEditor::resized()
{
    auto area = getLocalBounds().reduced (16);
    area.removeFromTop (34);

    auto row = area.removeFromTop (38);
    pasteGrabButton.setBounds (row.removeFromRight (120));
    row.removeFromRight (6);
    grabButton.setBounds (row.removeFromRight (60));
    row.removeFromRight (6);
    urlBox.setBounds (row);

    area.removeFromTop (8);
    auto statusRow = area.removeFromTop (22);
    progressBar.setBounds (statusRow.removeFromRight (140).reduced (0, 3));
    statusLabel.setBounds (statusRow);

    area.removeFromTop (8);
    auto bottom = area.removeFromBottom (30);
    openFolderButton.setBounds (bottom.removeFromLeft (110));
    bottom.removeFromLeft (6);
    refreshButton.setBounds (bottom.removeFromLeft (80));

    area.removeFromBottom (8);
    hintLabel.setBounds (area.removeFromTop (20));
    area.removeFromTop (4);
    viewport.setBounds (area);

    fileList.setSize (viewport.getMaximumVisibleWidth(), fileList.getHeight());
}
