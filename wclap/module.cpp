/*
    ZL Inflator as module.wasm: the original's processor, wrapped by the kit's plugin.cpp. ZLINFLATOR_HEADLESS leaves out the
    editor, which is ui.wasm (editor.cpp). sync.h lists what the two exchange beside parameters and states.
*/

#include "sync.h"

#include <wclap_juce/plugin.h>

#include <clap/plugin-features.h>

namespace
{
using namespace zl_sync;

/** Runs on the main thread, while the audio thread may be processing. */
struct Page final : wclap_juce::PageExtension
{
    void receive (juce::AudioProcessor& processor, std::uint8_t type, const void* payload, std::size_t size) override
    {
        if (type == kFile)
        {
            files.receive (payload, size);
        }
        else if (ResetPeak reset {}; type == kResetPeak && read (payload, size, reset) && reset.meter < numMeters)
        {
            getMeter (static_cast<ZLInflatorAudioProcessor&> (processor), reset.meter).resetPeakMax();
            resetCounts[reset.meter] = reset.count;
        }
    }

    void opened() override
    {
        files.forget();
        justOpened = true;
        resetCounts = {};
    }

    void update (juce::AudioProcessor& processor, const Sender& send) override
    {
        if (justOpened)
        {
            if (! files.sendChanges ([&] (const auto& frame) { send (kFile, frame.data(), frame.size()); }, 1 << 20))
                return;
            send (kReady, nullptr, 0);
        }

        const auto levels = takeLevels (static_cast<ZLInflatorAudioProcessor&> (processor));
        auto isPlaying = false; // the page's meters fall without news, also when the levels repeat exactly
        for (const auto& meter : levels.meters)
            for (size_t i = 0; i < levels.numChannels; ++i)
                isPlaying |= meter.rms[i] > -100.0f;
        if (std::exchange (justOpened, false) || isPlaying || levels != sent)
        {
            sent = levels;
            send (kLevels, &levels, sizeof (levels));
        }
    }

private:
    Levels takeLevels (ZLInflatorAudioProcessor& p) const
    {
        Levels levels {};
        for (size_t m = 0; m < numMeters; ++m)
        {
            auto& source = getMeter (p, m);
            source.setDecayRate (1000.0f); // the page's meters decay, these are the bare measurements
            const auto rms = source.getDisplayRMS(), peak = source.getDisplayPeak(), peakMax = source.getPeakMax();
            source.resetBuffer();

            levels.numChannels = (uint32_t) juce::jmin (maxChannels, rms.size());
            for (size_t i = 0; i < levels.numChannels; ++i)
            {
                levels.meters[m].rms[i] = rms[i];
                levels.meters[m].peak[i] = peak[i];
                levels.meters[m].peakMax[i] = peakMax[i];
            }
            levels.meters[m].resetCount = resetCounts[m];
        }
        return levels;
    }

    wclap_juce::FileSync files { getSettingsFolder() };
    Levels sent {};
    std::array<uint32_t, numMeters> resetCounts {};
    bool justOpened = false;
};
} // namespace

std::unique_ptr<wclap_juce::PageExtension> wclap_juce::createPageExtension() { return std::make_unique<Page>(); }

const wclap_juce::PluginInfo& wclap_juce::getPluginInfo()
{
    static const char* const features[] = { CLAP_PLUGIN_FEATURE_AUDIO_EFFECT, CLAP_PLUGIN_FEATURE_DISTORTION, nullptr };

    static const PluginInfo info {
        "com.ZL.ZLInflator", // the original's bundle id, it has no CLAP
        JucePlugin_Name,
        JucePlugin_Manufacturer,
        "https://github.com/ZL-Audio/ZLInflator",
        JucePlugin_VersionString,
        "Distortion and saturation to increase loudness",
        features,
        "/ui/index.html",
        (std::uint32_t) zlstate::windowW::defaultV,
        (std::uint32_t) zlstate::windowH::defaultV
    };

    return info;
}
