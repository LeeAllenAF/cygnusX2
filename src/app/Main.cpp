#include "agent/Service.h"
#include "app/MainWindow.h"
#include "app/Studio.h"
#include "core/Log.h"
#include "core/Version.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <filesystem>

namespace cygnus {

namespace {

// Started with --smoke-test, the app opens its window, checks that it shows, and quits: exit code 0 if it did. CI and
// ctest use it to prove that the app runs.
bool isSmokeTest()
{
    return juce::JUCEApplicationBase::getCommandLineParameterArray().contains("--smoke-test");
}

// Started with --silent, the app opens no audio device, MIDI port or window: a copy for agents to try things on, with its
// agent port on 5866. --project <folder> gives it a project folder; without one it works in a fresh one in the temp folder.
bool isSilent()
{
    return juce::JUCEApplicationBase::getCommandLineParameterArray().contains("--silent") && !isSmokeTest();
}

juce::File projectArgument()
{
    const auto arguments = juce::JUCEApplicationBase::getCommandLineParameterArray();
    const auto at = arguments.indexOf("--project");
    if (at < 0 || at + 1 >= arguments.size())
        return {};
    return juce::File::getCurrentWorkingDirectory().getChildFile(arguments[at + 1].unquoted());
}

std::filesystem::path pathOf(const juce::File& folder)
{
#if JUCE_WINDOWS
    return std::filesystem::path { folder.getFullPathName().toWideCharPointer() };
#else
    return std::filesystem::path { folder.getFullPathName().toStdString() };
#endif
}

// Where the app's log goes: %LOCALAPPDATA%\CygnusX2\logs on Windows (see .claude/rules/logging-and-telemetry.md). A silent
// copy's goes to the temp folder, so its runs never push the app's own out of the newest ten.
std::filesystem::path logFolder()
{
    if (isSilent())
        return pathOf(juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("CygnusX2").getChildFile("silent logs"));
#if JUCE_WINDOWS
    return pathOf(juce::File::getSpecialLocation(juce::File::windowsLocalAppData).getChildFile("CygnusX2").getChildFile("logs"));
#else
    return pathOf(juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("CygnusX2").getChildFile("logs"));
#endif
}

// The studio as the agent port reaches it.
class StudioHost final : public agent::Host
{
public:
    explicit StudioHost(Studio& studio) : studio_(studio) {}

    History& history() override { return studio_.history(); }
    engine::Engine& engine() override { return studio_.engine(); }
    std::shared_ptr<const AudioData> audio(std::uint64_t recording) override { return studio_.audio(recording); }
    bool clickOn() const override { return studio_.clickOn(); }
    void setClick(bool on) override
    {
        if (on != studio_.clickOn())
            studio_.toggleClick();
    }
    void setRecording(bool on) override
    {
        if (on != studio_.engine().readout().recording)
            studio_.toggleRecording();
    }
    // Asked only of a silent copy. The quit is posted, so the answer goes out first.
    void quit() override { juce::JUCEApplicationBase::quit(); }

private:
    Studio& studio_;
};

} // namespace

class Application final : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override { return JUCE_APPLICATION_NAME_STRING; }
    const juce::String getApplicationVersion() override { return describe(version()); }

    // One copy at a time: later the app holds the audio interface and the MIDI ports, and a second copy would open them
    // again. Starting it again brings the open one forward instead. The smoke test and a silent copy open neither, so they
    // may run beside a copy that is open; otherwise the smoke test would only find that copy and prove nothing.
    bool moreThanOneInstanceAllowed() override { return isSmokeTest() || isSilent(); }

    void anotherInstanceStarted(const juce::String&) override
    {
        if (window != nullptr)
            window->toFront(true);
    }

    void initialise(const juce::String&) override
    {
        const auto silent = isSilent();
        juce::File folder;
        if (silent)
        {
            folder = projectArgument();
            if (folder == juce::File {})
            {
                // A fresh folder of its own, which goes again when the copy quits.
                folder = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("CygnusX2").getNonexistentChildFile("silent project", {}, false);
                madeFolder = folder;
            }
            folder.createDirectory();
        }

        // The smoke test writes no log: a test writes only to temporary files.
        if (!isSmokeTest())
        {
            log::use(std::make_shared<log::FileSink>(logFolder()));
            std::vector<log::Field> fields { { "version", describe(version()) }, { "mode", silent ? "silent" : "app" } };
            if (silent)
                fields.push_back({ "project", folder.getFullPathName().toStdString() });
            log::info("app", "started", std::move(fields));
        }
        studio = std::make_unique<Studio>(!isSmokeTest() && !silent, folder);
        // A silent copy shows no window: it would take the keyboard from the person playing.
        if (!silent)
            window = std::make_unique<MainWindow>(getApplicationName(), *studio);

        // The agent port. If its port is taken, the app carries on without one; the log says so.
        if (!isSmokeTest())
        {
            host = std::make_unique<StudioHost>(*studio);
            agent::Options options;
            options.mode = silent ? "silent" : "app";
            port = std::make_unique<agent::Service>(*host, options);
            if (!port->start(silent ? agent::Service::silentPort : agent::Service::appPort))
                port = nullptr; // no one can reach it, so it need not follow every change
        }

        if (isSmokeTest())
            juce::Timer::callAfterDelay(500, [this] {
                setApplicationReturnValue(window != nullptr && window->isShowing() ? 0 : 1);
                quit();
            });
    }

    void shutdown() override
    {
        port = nullptr; // before the studio, which it reaches
        host = nullptr;
        window = nullptr;
        studio = nullptr;
        if (madeFolder != juce::File {})
            madeFolder.deleteRecursively();
        log::info("app", "stopped");
        log::use(nullptr);
    }

    void systemRequestedQuit() override { quit(); }

private:
    std::unique_ptr<Studio> studio;
    std::unique_ptr<MainWindow> window;
    std::unique_ptr<StudioHost> host;
    std::unique_ptr<agent::Service> port;
    juce::File madeFolder; // a silent copy's own project folder, removed when it quits
};

} // namespace cygnus

START_JUCE_APPLICATION(cygnus::Application)
