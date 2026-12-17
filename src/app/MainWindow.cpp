#include "app/MainWindow.h"

#include "core/Version.h"

#include <juce_audio_utils/juce_audio_utils.h>

#include <algorithm>
#include <array>

namespace cygnus {

namespace {

const juce::Colour background { 0xff0e1116 };
const juce::Colour title { 0xffe8ecf2 };
const juce::Colour quiet { 0xff8a94a6 };
const juce::Colour warning { 0xffffb74d };
const juce::Colour recordRed { 0xffef5350 };

enum class Plays : std::uint8_t
{
    synth,
    kit,
};

// A key of the computer's keyboard that plays a note on one of the demo tracks.
struct NoteKey
{
    int key;
    Plays plays;
    int note;
};

// The letters play the synth like a piano's keys, from middle C; the numbers play the kit's four drums.
const std::array<NoteKey, 17> noteKeys { {
    { 'A', Plays::synth, 60 }, { 'W', Plays::synth, 61 }, { 'S', Plays::synth, 62 }, { 'E', Plays::synth, 63 }, { 'D', Plays::synth, 64 },
    { 'F', Plays::synth, 65 }, { 'T', Plays::synth, 66 }, { 'G', Plays::synth, 67 }, { 'Y', Plays::synth, 68 }, { 'H', Plays::synth, 69 },
    { 'U', Plays::synth, 70 }, { 'J', Plays::synth, 71 }, { 'K', Plays::synth, 72 }, { '1', Plays::kit, 36 },   { '2', Plays::kit, 38 },
    { '3', Plays::kit, 42 },   { '4', Plays::kit, 39 },
} };

// What a track plays, for its line in the window.
juce::String playsText(const Project& project, engine::TrackPlay::What what, std::uint64_t clip)
{
    if (what == engine::TrackPlay::What::song)
        return "the song";
    if (what == engine::TrackPlay::What::stopped)
        return "nothing";
    const auto place = project.clip(clip);
    return "clip \"" + juce::String(place ? place->clip().content.name : std::string { "?" }) + "\"";
}

class Content final : public juce::Component, private juce::Timer
{
public:
    explicit Content(Studio& studio) : studio_(studio)
    {
        // Fits the smallest screen chosen for the beta, 1280 by 720, with room for the title bar and the taskbar.
        setSize(1100, 620);
        setWantsKeyboardFocus(true);
        settings_.setEnabled(studio_.host() != nullptr);
        settings_.onClick = [this] { openSettings(); };
        addAndMakeVisible(settings_);
        startTimerHz(15);
    }

    void resized() override { settings_.setBounds(getWidth() - 236, 16, 220, 32); }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(background);
        auto area = getLocalBounds().reduced(32, 20);

        g.setColour(title);
        g.setFont(juce::FontOptions { 36.0f });
        g.drawText("CygnusX2", area.removeFromTop(46), juce::Justification::centredLeft);
        g.setColour(quiet);
        g.setFont(juce::FontOptions { 15.0f });
        g.drawText(describe(version()), area.removeFromTop(20), juce::Justification::centredLeft);
        area.removeFromTop(16);

        const auto readout = studio_.engine().readout();
        const auto line = [&](const juce::String& text, juce::Colour colour, int height = 26) {
            g.setColour(colour);
            g.drawText(text, area.removeFromTop(height), juce::Justification::centredLeft);
        };

        g.setFont(juce::FontOptions { 18.0f });
        if (auto* host = studio_.host(); host == nullptr)
            line("Audio: none (the smoke test opens no device)", quiet);
        else if (studio_.deviceProblem().isNotEmpty())
            line("Audio: " + studio_.deviceProblem(), warning);
        else
            line("Audio: " + host->describe() + ", load " + juce::String(juce::roundToInt(readout.peakLoad * 100.0f)) + "%", title);

        const auto where = studio_.project().time.meters.position(static_cast<Ticks>(readout.ticks));
        line(juce::String(readout.recording ? "Recording" : readout.playing ? "Playing" : "Stopped") + ", bar " + juce::String(where.bar + 1) + ", beat "
                 + juce::String(where.beat + 1) + (studio_.clickOn() ? ", click on" : ""),
             readout.recording ? recordRed : title);
        area.removeFromTop(10);

        // The tracks, with their regions and whether they record.
        g.setFont(juce::FontOptions { 16.0f });
        for (const auto& track : studio_.project().tracks)
        {
            juce::String text = juce::String(track.name) + (track.kind == TrackKind::audio ? " (audio)" : "") + ": " + juce::String(track.regions.size())
                                + (track.regions.size() == 1 ? " region" : " regions");
            if (!track.clips.empty())
                text << ", " << juce::String(track.clips.size()) << (track.clips.size() == 1 ? " clip" : " clips");
            const auto plays = studio_.engine().plays(track.id);
            if (plays.what != engine::TrackPlay::What::song || plays.waiting)
                text << ", playing " << playsText(studio_.project(), plays.what, plays.clip);
            if (plays.waiting)
                text << ", then " << playsText(studio_.project(), plays.next, plays.nextClip);
            if (track.armed)
                text << ", armed" << (track.monitor ? ", monitoring" : "");
            line(text, track.armed ? recordRed : title, 22);
        }
        area.removeFromTop(10);
        if (studio_.message().isNotEmpty())
            line(studio_.message(), warning, 24);
        area.removeFromTop(6);

        g.setFont(juce::FontOptions { 15.0f });
        for (const auto* help : { "Space: play or stop.   Home: back to the start.   C: the click.   R: record.   Ctrl+Z, Ctrl+Y: undo, redo.   Ctrl+S: save.",
                                  "F1: arm the synth.   F2: arm the audio track.   F3: hear the audio track's input.   F4: an echo on the synth.   B: bounce the synth to audio.",
                                  "F5: launch scene 1.   F6: every track back to the song.   F7: the synth's clip in scene 1 into the song.   F8: stop the synth's clip.",
                                  "A to K: the synth, like a piano's keys from middle C.   1 to 4: the kit's kick, snare, hat and clap.",
                                  "A MIDI keyboard plays the synth once its input is turned on in the settings." })
            line(help, quiet, 22);
    }

    bool keyPressed(const juce::KeyPress& key) override
    {
        const auto character = juce::CharacterFunctions::toUpperCase(key.getTextCharacter());
        const auto command = key.getModifiers().isCommandDown();
        if (key == juce::KeyPress::spaceKey)
            studio_.playOrStop();
        else if (key == juce::KeyPress::homeKey)
            studio_.backToStart();
        else if (command && key.getKeyCode() == 'Z')
            key.getModifiers().isShiftDown() ? studio_.redo() : studio_.undo();
        else if (command && key.getKeyCode() == 'Y')
            studio_.redo();
        else if (command && key.getKeyCode() == 'S')
            studio_.save();
        else if (key == juce::KeyPress::F1Key)
            studio_.toggleArmed(studio_.synthTrack());
        else if (key == juce::KeyPress::F2Key)
            studio_.toggleArmed(studio_.audioTrack());
        else if (key == juce::KeyPress::F3Key)
            studio_.toggleMonitor(studio_.audioTrack());
        else if (key == juce::KeyPress::F4Key)
            studio_.toggleEcho(studio_.synthTrack());
        else if (key == juce::KeyPress::F5Key)
            studio_.launchScene(0);
        else if (key == juce::KeyPress::F6Key)
            studio_.backToSong();
        else if (key == juce::KeyPress::F7Key)
            studio_.toSong(studio_.synthTrack(), 0);
        else if (key == juce::KeyPress::F8Key)
            studio_.stopClip(studio_.synthTrack());
        else if (character == 'C')
            studio_.toggleClick();
        else if (character == 'R')
            studio_.toggleRecording();
        else if (character == 'B')
            studio_.bounce(studio_.synthTrack());
        else
            return isNoteKey(static_cast<int>(character));
        repaint();
        return true;
    }

    // A note starts when its key goes down and stops when it comes up, so it lasts as long as it is held.
    bool keyStateChanged(bool) override
    {
        bool any = false;
        for (std::size_t i = 0; i < noteKeys.size(); ++i)
        {
            const auto down = juce::KeyPress::isKeyCurrentlyDown(noteKeys[i].key) && !juce::ModifierKeys::getCurrentModifiers().isCommandDown();
            if (down != held_[i])
            {
                held_[i] = down;
                const auto track = noteKeys[i].plays == Plays::synth ? studio_.synthTrack() : studio_.kitTrack();
                studio_.engine().note(track, noteKeys[i].note, 0.8f, down);
                any = true;
            }
        }
        return any;
    }

private:
    static bool isNoteKey(int character)
    {
        return std::any_of(noteKeys.begin(), noteKeys.end(), [&](const NoteKey& noteKey) { return noteKey.key == character; });
    }

    void timerCallback() override { repaint(); }

    void openSettings()
    {
        auto* host = studio_.host();
        if (host == nullptr)
            return;
        auto selector = std::make_unique<juce::AudioDeviceSelectorComponent>(host->devices(), 0, 8, 2, 2, true, false, true, false);
        selector->setSize(560, 520);
        juce::DialogWindow::LaunchOptions options;
        options.content.setOwned(selector.release());
        options.dialogTitle = "Audio and MIDI";
        options.dialogBackgroundColour = background;
        options.resizable = true;
        options.launchAsync();
    }

    Studio& studio_;
    juce::TextButton settings_ { "Audio and MIDI settings" };
    std::array<bool, noteKeys.size()> held_ {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Content)
};

} // namespace

MainWindow::MainWindow(const juce::String& name, Studio& studio)
    : DocumentWindow(name, background, DocumentWindow::allButtons)
{
    setUsingNativeTitleBar(true);
    setContentOwned(new Content(studio), true);
    setResizable(true, true);
    setResizeLimits(640, 400, 10000, 10000);
    centreWithSize(getWidth(), getHeight());
    setVisible(true);
    if (auto* content = getContentComponent())
        content->grabKeyboardFocus();
}

void MainWindow::closeButtonPressed()
{
    juce::JUCEApplication::getInstance()->systemRequestedQuit();
}

} // namespace cygnus
