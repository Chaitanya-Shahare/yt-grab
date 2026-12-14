#include "Downloader.h"

Downloader::Downloader() : juce::Thread ("YT Grab downloader") {}

Downloader::~Downloader()
{
    signalThreadShouldExit();
    {
        const juce::ScopedLock sl (lock);
        if (activeProcess != nullptr)
            activeProcess->kill();   // unblocks the pipe read in process()
    }
    notify();
    stopThread (5000);
}

juce::File Downloader::getOutputFolder()
{
    // Advanced: launch the DAW with YTGRAB_OUTPUT_DIR set to save somewhere else.
    const auto custom = juce::SystemStats::getEnvironmentVariable ("YTGRAB_OUTPUT_DIR", {});
    if (juce::File::isAbsolutePath (custom))
        return juce::File (custom);

    return juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("YT Grab");
}

juce::File Downloader::findTool (const juce::String& name)
{
    // Ableton is launched from Finder, so it doesn't have your shell PATH.
    const auto home = juce::File::getSpecialLocation (juce::File::userHomeDirectory);
    const juce::File candidates[] = {
        juce::File ("/opt/homebrew/bin").getChildFile (name),
        juce::File ("/usr/local/bin").getChildFile (name),
        home.getChildFile (".local/bin").getChildFile (name),
        juce::File ("/usr/bin").getChildFile (name),
    };

    for (auto& f : candidates)
        if (f.existsAsFile())
            return f;

    return {};
}

void Downloader::enqueue (const juce::String& url)
{
    {
        const juce::ScopedLock sl (lock);
        queue.add (url);
        status.queued = queue.size();
    }

    if (! isThreadRunning())
        startThread();

    notify();
}

Downloader::Status Downloader::getStatus() const
{
    const juce::ScopedLock sl (lock);
    return status;
}

void Downloader::setStatus (const juce::String& msg, float progress, bool busy, bool isError)
{
    const juce::ScopedLock sl (lock);
    status.message = msg;
    status.progress = progress;
    status.busy = busy;
    status.isError = isError;
    status.queued = queue.size();
}

void Downloader::run()
{
    while (! threadShouldExit())
    {
        juce::String url;
        {
            const juce::ScopedLock sl (lock);
            if (! queue.isEmpty())
            {
                url = queue[0];
                queue.remove (0);
                status.queued = queue.size();
            }
        }

        if (url.isEmpty())
            wait (-1);
        else
            process (url);
    }
}

void Downloader::process (const juce::String& url)
{
    const auto ytdlp = findTool ("yt-dlp");
    const auto ffmpeg = findTool ("ffmpeg");

    if (! ytdlp.existsAsFile())
        return setStatus ("yt-dlp not found. In Terminal run: brew install yt-dlp", 0.0f, false, true);

    if (! ffmpeg.existsAsFile())
        return setStatus ("ffmpeg not found. In Terminal run: brew install ffmpeg", 0.0f, false, true);

    const auto folder = getOutputFolder();
    folder.createDirectory();

    setStatus ("Starting...", -1.0f, true);

    juce::StringArray args;
    args.add ("/usr/bin/env");
    args.add ("PATH=/opt/homebrew/bin:/usr/local/bin:/usr/bin:/bin:/usr/sbin:/sbin");
    args.add ("PYTHONUNBUFFERED=1"); // otherwise progress arrives all at once at the end
    args.add (ytdlp.getFullPathName());
    args.addArray ({ "-x", "--audio-format", "mp3", "--audio-quality", "0",
                     "--no-playlist", "--no-mtime", "--newline", "--progress",
                     "--ffmpeg-location", ffmpeg.getParentDirectory().getFullPathName(),
                     "-o", folder.getFullPathName() + "/%(title)s.%(ext)s",
                     "-O", "after_move:YTGRAB::%(filepath)s",
                     "--", url });

    juce::ChildProcess proc;
    if (! proc.start (args, juce::ChildProcess::wantStdOut | juce::ChildProcess::wantStdErr))
        return setStatus ("Couldn't start yt-dlp.", 0.0f, false, true);

    {
        const juce::ScopedLock sl (lock);
        activeProcess = &proc;
    }

    juce::String finalPath, lastError;
    std::string lineBytes;

    auto handleLine = [&] (const juce::String& line)
    {
        if (line.startsWith ("YTGRAB::"))
        {
            finalPath = line.fromFirstOccurrenceOf ("YTGRAB::", false, false).trim();
        }
        else if (line.startsWith ("ERROR:"))
        {
            lastError = line.fromFirstOccurrenceOf ("ERROR:", false, false).trim();
        }
        else if (line.startsWith ("[download]") && line.containsChar ('%'))
        {
            const auto pct = line.fromFirstOccurrenceOf ("]", false, false).trim()
                                 .upToFirstOccurrenceOf ("%", false, false).getFloatValue();

            if (pct >= 100.0f)
                setStatus ("Converting to MP3...", -1.0f, true);
            else
                setStatus ("Downloading... " + juce::String (juce::roundToInt (pct)) + "%", pct / 100.0f, true);
        }
    };

    // Read one byte at a time: ChildProcess uses fread(), which would otherwise
    // block until a whole buffer fills and make the progress bar jump.
    char c;
    while (! threadShouldExit() && proc.readProcessOutput (&c, 1) == 1)
    {
        if (c == '\n' || c == '\r')
        {
            if (! lineBytes.empty())
                handleLine (juce::String::fromUTF8 (lineBytes.data(), (int) lineBytes.size()));
            lineBytes.clear();
        }
        else
        {
            lineBytes.push_back (c);
        }
    }

    if (! lineBytes.empty())
        handleLine (juce::String::fromUTF8 (lineBytes.data(), (int) lineBytes.size()));

    proc.waitForProcessToFinish (10000);
    const auto exitCode = proc.getExitCode();

    {
        const juce::ScopedLock sl (lock);
        activeProcess = nullptr;
    }

    if (threadShouldExit())
        return;

    if (exitCode == 0 && finalPath.isNotEmpty())
    {
        setStatus ("Done: " + juce::File (finalPath).getFileNameWithoutExtension(), 1.0f, false);
        const juce::ScopedLock sl (lock);
        ++status.completedCount;
    }
    else
    {
        if (lastError.isEmpty())
            lastError = "yt-dlp failed (exit code " + juce::String ((int) exitCode) + ").";

        if (lastError.contains ("403"))
            lastError += "  Try updating: brew upgrade yt-dlp";

        setStatus (lastError, 0.0f, false, true);
    }
}
