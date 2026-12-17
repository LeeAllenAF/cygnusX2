#pragma once

#include "app/Studio.h"

#include <juce_gui_basics/juce_gui_basics.h>

namespace cygnus {

// The app's one window. Until the interface is designed, it shows what the engine is doing and plays from the keyboard.
class MainWindow final : public juce::DocumentWindow
{
public:
    MainWindow(const juce::String& name, Studio& studio);

    void closeButtonPressed() override;

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainWindow)
};

} // namespace cygnus
