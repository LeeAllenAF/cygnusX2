#pragma once

#include "core/Audio.h"

#include <optional>
#include <string_view>
#include <vector>

// What an agent hears: numbers about a stretch of rendered sound that it can reason with. Plain C++, run on the thread that
// asked, never on the message thread or the audio thread.
namespace cygnus::agent {

struct Band
{
    std::string_view name;
    double fromHz = 0.0, toHz = 0.0;
    double db = 0.0;      // its energy, as an RMS level in dBFS: a full-scale sine reads -3
    double percent = 0.0; // its share of all the energy from 20 Hz to 20 kHz
};

struct Hearing
{
    static constexpr double floorDb = -120.0;     // what silence reads
    static constexpr double thresholdDb = -60.0;  // where sound starts and ends

    double seconds = 0.0;
    std::vector<double> peakDb, rmsDb;  // each channel's, in dBFS
    std::optional<double> loudness;     // integrated loudness in LUFS (ITU-R BS.1770, gated); nothing when silent
    std::vector<Band> bands;            // eight, from sub to air
    std::optional<double> start, end;   // seconds from the start where it first and last reaches the threshold
    bool silent = true;                 // nothing reaches the threshold
};

Hearing hear(const AudioData& audio);

} // namespace cygnus::agent
