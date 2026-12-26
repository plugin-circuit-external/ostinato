// What the editor (ui.wasm) and the plugin (module.wasm) exchange beside parameters and states, as frames of the kit's protocol.
// All of it is in the original's State, as atomics.
#pragma once

#include <wclap_juce/file_sync.h>
#include <wclap_juce/protocol.h>

namespace ostinato_sync
{
enum Type : std::uint8_t
{
    kFile = juce::webclap::protocol::firstPluginType, // both ways: a preset of the user, see file_sync.h
    kFiles,                                           // to the editor: that were all
    kRecord,                                          // both ways: u8, the record button is on
    kRest,                                            // to the plugin: record a rest
    kStep                                             // to the editor: i32, the step that is played, -1 for none
};

/** The folder of FileButton::getPresetsDir(). */
inline juce::File getPresetsFolder()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Ostinato/Presets");
}
} // namespace ostinato_sync
