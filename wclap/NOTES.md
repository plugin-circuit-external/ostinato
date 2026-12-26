# Ostinato

A WCLAP port of [Ostinato](https://github.com/jacobweber/ostinato) by Jacob Weber (GPL-3.0, release v0.0.13). It is not an
official build.

Build: `scripts/build-port.sh ../ostinato` in `circuit-forge`. No submodules are needed.

## What works

`check-port.sh` passes. Tried by script in the kit's test page: the grid, all menus, modes, keys, random settings, recording with
rests, presets, import and export, states with the editor open and after reopening, with the audio running and suspended.

The original's own tests pass. The notes were compared with the original's, both built natively with the same JUCE: eight settings
in 14 scenes (without transport, stopped, playing, tempo changes, loops, jumps, states) at 44.1 to 192 kHz with blocks of 1 to
1000 samples. They are the same but for the changes below. (With "Stretch/shrink
voice and step pattern" the original crashes in one scene, so only a part could be compared.)

## What was changed

In the engine:

- Notes that sound are ended after a reset or a restart by the host, and when the last key is released in the block in which the
  song starts. They kept sounding.
- Steps play at positions below 0, while the host counts in, and one exactly at the end of a block belongs to the next block.
  Rounding could put it a sample early, which one of the original's tests expected; it has the exact position now.
- After a jump ahead it goes on from there. It played all steps in between at once.
- Stretching with one step or one voice divided by zero. After a change of the steps or keys it could write outside the voices, which made
  the original crash, or end a note before it started, so that it kept sounding.
- A key held while recording ends and released with the pedal down gets its note off when the pedal goes up. It got none.
- Held notes are sorted by note, then channel. The comparison contradicted itself with more than one channel.
- Without a position or tempo from the host it plays as when the song is stopped, at 120.
- The audio thread doesn't allocate, also while recording.

In the editor:

- Loading a preset or a state keeps its number of voices. The editor changed it with the scale.
- A file that is no preset changes nothing. It reset all settings. Damaged ones can't write outside the steps.
- Preset names lose characters a file name can't have, and replacing a preset asks first.
- "Open Presets Folder" is left out, there is no folder to open. "Export Settings" downloads a file.

`createEditor()` returns nothing with `OSTINATO_HEADLESS`: `module.wasm` plays and has no editor, `ui.wasm` holds a second
processor that is only edited and shown. The silent audio input and output are left out.

`wclap/shim/readerwriterqueue.h` stands in for moodycamel's queue, which has no semaphores for WebAssembly.

## What doesn't work

Presets are files in the plugin's memory. They are lost with the plugin's instance, unless they are exported; the state keeps the
settings.
