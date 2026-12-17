#include "agent/Listen.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <numbers>

namespace cygnus::agent {

namespace {

double toDb(double amplitude)
{
    return amplitude > 0.0 ? std::max(Hearing::floorDb, 20.0 * std::log10(amplitude)) : Hearing::floorDb;
}

// A biquad filter, run along one channel.
struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    double z1 = 0, z2 = 0;

    double run(double x)
    {
        const auto y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
};

// The K-weighting of ITU-R BS.1770 at any sample rate: a shelf that lifts the highs, then a high pass. At 48 kHz these are
// the standard's own coefficients.
std::array<Biquad, 2> kWeighting(double sampleRate)
{
    constexpr auto pi = std::numbers::pi;
    std::array<Biquad, 2> filters;
    {
        const double f0 = 1681.974450955533, gain = 3.999843853973347, q = 0.7071752369554196;
        const auto k = std::tan(pi * f0 / sampleRate);
        const auto vh = std::pow(10.0, gain / 20.0);
        const auto vb = std::pow(vh, 0.4996667741545416);
        const auto a0 = 1.0 + k / q + k * k;
        filters[0] = { (vh + vb * k / q + k * k) / a0, 2.0 * (k * k - vh) / a0, (vh - vb * k / q + k * k) / a0, 2.0 * (k * k - 1.0) / a0,
                       (1.0 - k / q + k * k) / a0 };
    }
    {
        const double f0 = 38.13547087602444, q = 0.5003270373238773;
        const auto k = std::tan(pi * f0 / sampleRate);
        const auto a0 = 1.0 + k / q + k * k;
        filters[1] = { 1.0, -2.0, 1.0, 2.0 * (k * k - 1.0) / a0, (1.0 - k / q + k * k) / a0 };
    }
    return filters;
}

// Integrated loudness: the mean square of each 400 ms block, overlapping by 75%, gated at -70 LUFS and then at 10 LU
// below the mean of what passed.
std::optional<double> loudness(const AudioData& audio)
{
    const auto frames = static_cast<std::size_t>(audio.frames());
    if (frames == 0)
        return std::nullopt;
    std::vector<double> squares(frames, 0.0); // summed over the channels
    for (const auto& channel : audio.channels)
    {
        auto filters = kWeighting(audio.sampleRate);
        for (std::size_t i = 0; i < frames; ++i)
        {
            const auto y = filters[1].run(filters[0].run(channel[i]));
            squares[i] += y * y;
        }
    }

    const auto block = std::min(frames, static_cast<std::size_t>(0.4 * audio.sampleRate));
    const auto step = std::max<std::size_t>(1, block / 4);
    std::vector<double> powers;
    for (std::size_t at = 0; at + block <= frames; at += step)
    {
        double sum = 0.0;
        for (std::size_t i = at; i < at + block; ++i)
            sum += squares[i];
        powers.push_back(sum / static_cast<double>(block));
    }
    const auto lufs = [](double power) { return -0.691 + 10.0 * std::log10(power); };
    const auto meanAbove = [&](double gate) -> std::optional<double> {
        double sum = 0.0;
        int count = 0;
        for (const auto power : powers)
            if (power > 0.0 && lufs(power) > gate)
            {
                sum += power;
                ++count;
            }
        return count == 0 ? std::nullopt : std::optional<double> { sum / count };
    };
    const auto absolute = meanAbove(-70.0);
    if (!absolute)
        return std::nullopt;
    const auto relative = meanAbove(lufs(*absolute) - 10.0);
    return lufs(relative.value_or(*absolute));
}

// An in-place radix-2 FFT. The size is a power of two.
void fft(std::vector<std::complex<double>>& data)
{
    const auto n = data.size();
    for (std::size_t i = 1, j = 0; i < n; ++i)
    {
        auto bit = n >> 1;
        for (; (j & bit) != 0; bit >>= 1)
            j ^= bit;
        j ^= bit;
        if (i < j)
            std::swap(data[i], data[j]);
    }
    for (std::size_t length = 2; length <= n; length <<= 1)
    {
        const auto angle = -2.0 * std::numbers::pi / static_cast<double>(length);
        const std::complex<double> turn { std::cos(angle), std::sin(angle) };
        for (std::size_t i = 0; i < n; i += length)
        {
            std::complex<double> w { 1.0, 0.0 };
            for (std::size_t k = 0; k < length / 2; ++k)
            {
                const auto even = data[i + k];
                const auto odd = data[i + k + length / 2] * w;
                data[i + k] = even + odd;
                data[i + k + length / 2] = even - odd;
                w *= turn;
            }
        }
    }
}

struct BandEdge
{
    std::string_view name;
    double from, to;
};

constexpr std::array<BandEdge, 8> bandEdges { {
    { "sub", 20, 60 },
    { "bass", 60, 150 },
    { "low-mid", 150, 400 },
    { "mid", 400, 1000 },
    { "upper-mid", 1000, 2500 },
    { "presence", 2500, 6000 },
    { "brilliance", 6000, 12000 },
    { "air", 12000, 20000 },
} };

// Energy in each band, from the average spectrum of the channels' mean, in frames of 4096 with a Hann window.
std::vector<Band> bands(const AudioData& audio)
{
    constexpr std::size_t size = 4096;
    constexpr std::size_t hop = size / 2;
    const auto frames = static_cast<std::size_t>(audio.frames());
    std::array<double, size / 2 + 1> spectrum {};
    std::array<double, size> window {};
    for (std::size_t i = 0; i < size; ++i)
        window[i] = 0.5 - 0.5 * std::cos(2.0 * std::numbers::pi * static_cast<double>(i) / static_cast<double>(size));

    std::vector<std::complex<double>> data(size);
    std::size_t count = 0;
    for (std::size_t at = 0; at == 0 || at + size <= frames; at += hop)
    {
        for (std::size_t i = 0; i < size; ++i)
        {
            double sample = 0.0;
            if (at + i < frames)
                for (const auto& channel : audio.channels)
                    sample += channel[at + i];
            sample /= static_cast<double>(std::max<std::size_t>(audio.channels.size(), 1));
            data[i] = { sample * window[i], 0.0 };
        }
        fft(data);
        for (std::size_t k = 0; k <= size / 2; ++k)
            spectrum[k] += std::norm(data[k]);
        ++count;
        if (frames < size)
            break;
    }

    // One side of the spectrum of a Hann-windowed frame holds N * N * 3/16 times the signal's mean square.
    const auto scale = 1.0 / (static_cast<double>(size) * static_cast<double>(size) * 3.0 / 16.0 * static_cast<double>(std::max<std::size_t>(count, 1)));
    const auto binHz = audio.sampleRate / static_cast<double>(size);
    std::vector<Band> out;
    double total = 0.0;
    for (const auto& edge : bandEdges)
    {
        double power = 0.0;
        for (std::size_t k = 1; k <= size / 2; ++k)
        {
            const auto hz = static_cast<double>(k) * binHz;
            if (hz >= edge.from && hz < edge.to)
                power += spectrum[k] * scale;
        }
        total += power;
        out.push_back({ edge.name, edge.from, edge.to, power, 0.0 });
    }
    for (auto& band : out)
    {
        band.percent = total > 0.0 ? 100.0 * band.db / total : 0.0;
        band.db = band.db > 0.0 ? std::max(Hearing::floorDb, 10.0 * std::log10(band.db)) : Hearing::floorDb;
    }
    return out;
}

} // namespace

Hearing hear(const AudioData& audio)
{
    Hearing hearing;
    const auto frames = static_cast<std::size_t>(audio.frames());
    hearing.seconds = audio.sampleRate > 0.0 ? static_cast<double>(frames) / audio.sampleRate : 0.0;

    const auto threshold = std::pow(10.0, Hearing::thresholdDb / 20.0);
    std::optional<std::size_t> first, last;
    for (const auto& channel : audio.channels)
    {
        double peak = 0.0, sum = 0.0;
        for (std::size_t i = 0; i < frames; ++i)
        {
            const auto level = std::abs(static_cast<double>(channel[i]));
            peak = std::max(peak, level);
            sum += level * level;
            if (level >= threshold)
            {
                if (!first || i < *first)
                    first = i;
                if (!last || i > *last)
                    last = i;
            }
        }
        hearing.peakDb.push_back(toDb(peak));
        hearing.rmsDb.push_back(toDb(frames == 0 ? 0.0 : std::sqrt(sum / static_cast<double>(frames))));
    }
    hearing.silent = !first.has_value();
    if (first && audio.sampleRate > 0.0)
    {
        hearing.start = static_cast<double>(*first) / audio.sampleRate;
        hearing.end = static_cast<double>(*last + 1) / audio.sampleRate;
    }
    hearing.loudness = loudness(audio);
    hearing.bands = bands(audio);
    return hearing;
}

} // namespace cygnus::agent
