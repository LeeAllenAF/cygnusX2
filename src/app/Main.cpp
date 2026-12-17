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

// Where the app's log goes: %LOCALAPPDATA%\CygnusX2\logs on Windows (see .claude/rules/logging-and-telemetry.md).
std::filesystem::path logFolder()
{
#if JUCE_WINDOWS
    const auto folder = juce::File::getSpecialLocation(juce::File::windowsLocalAppData).getChildFile("CygnusX2").getChildFile("logs");
    return std::filesystem::path { folder.getFullPathName().toWideCharPointer() };
#else
    const auto folder = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("CygnusX2").getChildFile("logs");
    return std::filesystem::path { folder.getFullPathName().toStdString() };
#endif
}

} // namespace

class Application final : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override { return JUCE_APPLICATION_NAME_STRING; }
    const juce::String getApplicationVersion() override { return describe(version()); }

    // One copy at a time: later the app holds the audio interface and the MIDI ports, and a second copy would open them
    // again. Starting it again brings the open one forward instead. The smoke test opens neither, so it may run beside
    // a copy that is open; otherwise it would only find that copy and prove nothing.
    bool moreThanOneInstanceAllowed() override { return isSmokeTest(); }

    void anotherInstanceStarted(const juce::String&) override
    {
        if (window != nullptr)
            window->toFront(true);
    }

    void initialise(const juce::String&) override
    {
        // The smoke test writes no log: a test writes only to temporary files.
        if (!isSmokeTest())
        {
            log::use(std::make_shared<log::FileSink>(logFolder()));
            log::info("app", "started", { { "version", describe(version()) } });
        }
        studio = std::make_unique<Studio>(!isSmokeTest());
        window = std::make_unique<MainWindow>(getApplicationName(), *studio);

        if (isSmokeTest())
            juce::Timer::callAfterDelay(500, [this] {
                setApplicationReturnValue(window != nullptr && window->isShowing() ? 0 : 1);
                quit();
            });
    }

    void shutdown() override
    {
        window = nullptr;
        studio = nullptr;
        log::info("app", "stopped");
        log::use(nullptr);
    }

    void systemRequestedQuit() override { quit(); }

private:
    std::unique_ptr<Studio> studio;
    std::unique_ptr<MainWindow> window;
};

} // namespace cygnus

START_JUCE_APPLICATION(cygnus::Application)
