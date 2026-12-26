/*
    Ostinato as module.wasm: the original's processor, wrapped by the kit's plugin.cpp. OSTINATO_HEADLESS leaves out the editor,
    which is ui.wasm (editor.cpp). sync.h lists what the two exchange beside parameters and states.
*/

#include "sync.h"

#include "PluginProcessor.h"

#include <wclap_juce/plugin.h>

#include <clap/plugin-features.h>

namespace
{
using namespace ostinato_sync;

/** Runs on the main thread, while the audio thread may be processing. */
struct Page final : wclap_juce::PageExtension
{
    void receive (juce::AudioProcessor& processor, std::uint8_t type, const void* payload, std::size_t size) override
    {
        auto& state = static_cast<PluginProcessor&> (processor).getState();
        if (type == kFile)
            files.receive (payload, size);
        else if (type == kRecord && size == 1)
            state.recordButton = sentRecord = *static_cast<const std::uint8_t*> (payload) != 0;
        else if (type == kRest)
            state.recordedRest = true;
    }

    void opened() override
    {
        files.forget();
        justOpened = sendingFiles = true;
    }

    void update (juce::AudioProcessor& processor, const Sender& send) override
    {
        if (sendingFiles && files.sendChanges ([&] (const auto& frame)
                                               { send (kFile, frame.data(), frame.size()); },
                                               1 << 20))
        {
            sendingFiles = false;
            send (kFiles, nullptr, 0);
        }

        const auto& state = static_cast<PluginProcessor&> (processor).getState();
        const bool all = std::exchange (justOpened, false), record = state.recordButton;
        if (all || record != sentRecord)
        {
            sentRecord = record;
            const std::uint8_t on = record;
            send (kRecord, &on, sizeof (on));
        }

        const std::int32_t step = state.playing ? state.stepNum.load() : -1;
        if (all || step != sentStep)
        {
            sentStep = step;
            send (kStep, &step, sizeof (step));
        }
    }

private:
    wclap_juce::FileSync files { getPresetsFolder() };
    std::int32_t sentStep = -1;
    bool sentRecord = false, justOpened = false, sendingFiles = false;
};
} // namespace

std::unique_ptr<wclap_juce::PageExtension> wclap_juce::createPageExtension() { return std::make_unique<Page>(); }

const wclap_juce::PluginInfo& wclap_juce::getPluginInfo()
{
    static const char* const features[] = { CLAP_PLUGIN_FEATURE_NOTE_EFFECT, nullptr };

    static const PluginInfo info {
        "com.chunkymonkey.ostinato", // the original has no CLAP id
        "Ostinato",
        "chunkymonkey",
        "https://github.com/jacobweber/ostinato",
        JucePlugin_VersionString,
        "Arpeggiator with a grid of steps and voices",
        features,
        "/ui/index.html",
        800,
        648
    };

    return info;
}
