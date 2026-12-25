# ZL Inflator

A WCLAP port of [ZL Inflator](https://github.com/ZL-Audio/ZLInflator) by zsliu98 (GPL-3.0-or-later, release 0.3.0). It is not an
official build.

Build: `scripts/build-port.sh ../zl-inflator` in `circuit-forge`. No submodules are needed.

## What works

`check-port.sh` passes. Tried by script in the kit's test page, in Chromium, WebKit and Firefox:

- the dials (not the second curve, which its style locks), the four switches, the three menus, a double click that resets a dial
- the curve and the meters; a click on a meter resets its peak
- the colours (double click on the logo) and the size, also after reopening
- loading a state with the editor open, automation by the host
- editing, resetting peaks and loading a state while the host runs no audio

The editor was compared with pictures of the unchanged 0.3.0, drawn natively with its own JUCE 7.0.9. The README's picture is of an
older version without Auto Gain. All parts are there; the text is a little lighter.

The sound of the unchanged original with its JUCE and of these sources with the kit's JUCE is identical to the bit: every pair of
styles, every oversampling with and without band split, automation, mono and stereo.

## What doesn't

- The original keeps colours and size in a file for all its instances, not in the state. Here they are kept as long as the plugin is
  loaded, and beyond that only if the host gives the plugin a folder.
- Reopened while the host runs no audio, the editor may have its first colours and size until audio runs again.
- Changing the oversampling changes the latency: a host may restart the plugin, which can interrupt the sound for a moment.
- As in the original, band split with oversampling has its two frequencies too high once the plugin has been restarted (or its
  project loaded), by up to the oversampling's factor: `prepare()` gives the filters the rate without oversampling. Choosing the
  oversampling anew corrects it until the next restart.

Not tested: the page in a native host, long sessions, touch.

## What was changed

- `PluginProcessor.cpp`: no editor with `ZLINFLATOR_HEADLESS`. `module.wasm` plays and has no editor, `ui.wasm` holds a second
  processor that is only edited and shown.
- `WaveShaper.h`: choosing the oversampling before the first `prepare()`, as a loaded state does, crashed. The latency is now reported
  in `prepare()` as well.
- `MeterSource.h`: `setLevels()`, with which the page's meters get the levels of the module.
- `combobox_look_and_feel.h`: menus open below their box, as they did with JUCE 7. JUCE 8 lays them over it.
- `state_definitions.h`: without an include that it doesn't use.

## Licences

- Open Sans SemiBold is Apache-2.0, from the font's own name table.
- The speaker in the logo is "volume-up" of Font Awesome Free 5 (CC BY 4.0). The README credits Font Awesome.
- The rest of the logos comes from the author, in the licensed repository. The README names no exception for them; those of the author's
  newer plugins do.
