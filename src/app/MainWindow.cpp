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

// A key of the computer's keyboard that plays a note on a track.
struct NoteKey
{
    int key;
    std::uint64_t track;
    int note;
};

// The letters play the synth like a piano's keys, from middle C; the numbers play the kit's four drums.
const std::array<NoteKey, 17> noteKeys { {
    { 'A', Studio::synthTrack, 60 }, { 'W', Studio::synthTrack, 61 }, { 'S', Studio::synthTrack, 62 }, { 'E', Studio::synthTrack, 63 },
    { 'D', Studio::synthTrack, 64 }, { 'F', Studio::synthTrack, 65 }, { 'T', Studio::synthTrack, 66 }, { 'G', Studio::synthTrack, 67 },
    { 'Y', Studio::synthTrack, 68 }, { 'H', Studio::synthTrack, 69 }, { 'U', Studio::synthTrack, 70 }, { 'J', Studio::synthTrack, 71 },
    { 'K', Studio::synthTrack, 72 }, { '1', Studio::kitTrack, 36 }, { '2', Studio::kitTrack, 38 }, { '3', Studio::kitTrack, 42 },
    { '4', Studio::kitTrack, 39 },
} };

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
        auto area = getLocalBounds().reduced(32, 24);

        g.setColour(title);
        g.setFont(juce::FontOptions { 40.0f });
        g.drawText("CygnusX2", area.removeFromTop(52), juce::Justification::centredLeft);
        g.setColour(quiet);
        g.setFont(juce::FontOptions { 16.0f });
        g.drawText(describe(version()), area.removeFromTop(24), juce::Justification::centredLeft);
        area.removeFromTop(28);

        const auto readout = studio_.engine().readout();
        const auto line = [&](const juce::String& text, juce::Colour colour) {
            g.setColour(colour);
            g.drawText(text, area.removeFromTop(30), juce::Justification::centredLeft);
        };

        g.setFont(juce::FontOptions { 20.0f });
        if (auto* host = studio_.host(); host == nullptr)
            line("Audio: none (the smoke test opens no device)", quiet);
        else if (studio_.deviceProblem().isNotEmpty())
            line("Audio: " + studio_.deviceProblem(), warning);
        else
            line("Audio: " + host->describe() + ", load " + juce::String(juce::roundToInt(readout.peakLoad * 100.0f)) + "%", title);

        const auto where = studio_.project().time.meters.position(static_cast<Ticks>(readout.ticks));
        line(juce::String(readout.playing ? "Playing" : "Stopped") + ", bar " + juce::String(where.bar + 1) + ", beat " + juce::String(where.beat + 1)
                 + (studio_.clickOn() ? ", click on" : ""),
             title);
        area.removeFromTop(24);

        g.setFont(juce::FontOptions { 17.0f });
        for (const auto* help : { "Space: play or stop.   Home: back to the start.   C: the click.",
                                  "A to K: the synth, like a piano's keys from middle C.   1 to 4: the kit's kick, snare, hat and clap.",
                                  "A MIDI keyboard plays the synth once its input is turned on in the settings." })
            line(help, quiet);
    }

    bool keyPressed(const juce::KeyPress& key) override
    {
        if (key == juce::KeyPress::spaceKey)
            studio_.playOrStop();
        else if (key == juce::KeyPress::homeKey)
            studio_.backToStart();
        else if (key.getTextCharacter() == 'c' || key.getTextCharacter() == 'C')
            studio_.toggleClick();
        else
            return isNoteKey(key);
        repaint();
        return true;
    }

    // A note starts when its key goes down and stops when it comes up, so it lasts as long as it is held.
    bool keyStateChanged(bool) override
    {
        bool any = false;
        for (std::size_t i = 0; i < noteKeys.size(); ++i)
        {
            const auto down = juce::KeyPress::isKeyCurrentlyDown(noteKeys[i].key);
            if (down != held_[i])
            {
                held_[i] = down;
                studio_.engine().note(noteKeys[i].track, noteKeys[i].note, 0.8f, down);
                any = true;
            }
        }
        return any;
    }

private:
    static bool isNoteKey(const juce::KeyPress& key)
    {
        const auto character = static_cast<int>(juce::CharacterFunctions::toUpperCase(key.getTextCharacter()));
        return std::any_of(noteKeys.begin(), noteKeys.end(), [&](const NoteKey& noteKey) { return noteKey.key == character; });
    }

    void timerCallback() override { repaint(); }

    void openSettings()
    {
        auto* host = studio_.host();
        if (host == nullptr)
            return;
        auto selector = std::make_unique<juce::AudioDeviceSelectorComponent>(host->devices(), 0, 0, 2, 2, true, false, true, false);
        selector->setSize(560, 460);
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
