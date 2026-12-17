#include "app/MainWindow.h"

#include "core/Version.h"

namespace cygnus {

namespace {

const juce::Colour background { 0xff0e1116 };
const juce::Colour title { 0xffe8ecf2 };
const juce::Colour quiet { 0xff8a94a6 };

class Content final : public juce::Component
{
public:
    Content() { setSize(1200, 760); }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(background);
        auto area = getLocalBounds().withSizeKeepingCentre(getWidth(), 120);

        g.setColour(title);
        g.setFont(juce::FontOptions { 56.0f });
        g.drawText("CygnusX2", area.removeFromTop(72), juce::Justification::centred);

        g.setColour(quiet);
        g.setFont(juce::FontOptions { 18.0f });
        g.drawText(describe(version()), area, juce::Justification::centred);
    }

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Content)
};

} // namespace

MainWindow::MainWindow(const juce::String& name)
    : DocumentWindow(name, background, DocumentWindow::allButtons)
{
    setUsingNativeTitleBar(true);
    setContentOwned(new Content, true);
    setResizable(true, true);
    centreWithSize(getWidth(), getHeight());
    setVisible(true);
}

void MainWindow::closeButtonPressed()
{
    juce::JUCEApplication::getInstance()->systemRequestedQuit();
}

} // namespace cygnus
