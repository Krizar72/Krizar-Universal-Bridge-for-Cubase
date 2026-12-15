# Krizar Universal Bridge for Cubase

**VST3 for Steinberg Cubase · macOS · Apple silicon · 0.2.0 beta**

[Published builds](https://github.com/Krizar72/Krizar-Universal-Bridge-for-Cubase/releases) · [Italiano](docs/Italiano.md) · [Build and test](docs/Build.md) · [Support via PayPal](SUPPORT.md)

Use older Intel-only Mac VST3 effects and instruments in **Cubase on Apple silicon**. Insert **Krizar Bridge FX** on an audio channel or add **Krizar Bridge Instrument** to an instrument track. Each loaded plug-in runs in a separate Intel process under Rosetta. Cubase stays native.

## Beta testing

Version 0.2.0 opens the original editor when you load a guest or reopen its insert. The bridge collapses to a small bar. **Editor** brings the separate window back, **Controls** shows the selector and alternative knobs. Closing the insert hides the guest editor and keeps the audio running. Restart the DAW after updating.

The bridge sends guest edits and parameter names to the host. A separate VST3 test host received edits from the Intel instrument fixture and a simulated drag in the original Dirty Filter Plus editor. The test also verified playback and state recall.

On macOS 26.7.4, the original DirtyFilterPlus and HoRNet3XOver windows passed separate window-level tests with simulated app switches. The earlier 0.1.0 build processed and exported both effects in native Cubase Pro 15. DirtyFilterPlus also passed automation and project recall checks there. Instrument tests used a synthetic guest in a separate test host. Compatibility depends on the guest, its licensing software and the host. Work on a copy of your project and keep a rendered track for future sessions.

## Install

You need an Apple silicon Mac, macOS 13.5 or later with [Rosetta available](https://support.apple.com/en-us/102527), Cubase running natively and a separately installed, authorised 64-bit Intel Mac VST3. Apple has announced changes to Rosetta availability after macOS 27.

1. Quit Cubase.
2. [Build the bridge locally](docs/Build.md) or extract the **macOS.zip** package from the release page. GitHub’s source ZIP needs compilation.
3. In the folder containing both VST3 bundles, run **Install.command**. It checks Rosetta and copies both bundles to your user VST3 folder. It stops if either already exists.
4. Launch Cubase in native mode. Open **Studio → VST Plug-in Manager** and rescan if necessary.
5. Search for **Krizar Bridge** and add the appropriate version.

These builds have local ad hoc signatures and lack Apple notarization. macOS may block downloaded copies. Prefer a local build and leave macOS security protections enabled. For upgrades or removal, quit the host and move the two Krizar Bridge bundles out of `~/Library/Audio/Plug-Ins/VST3`. Keep your original plug-ins installed.

## Load a plug-in

1. Click **Scan**. The list includes Intel-only bundles from `~/Library/Audio/Plug-Ins/VST3` (U) and `/Library/Audio/Plug-Ins/VST3` (S). Both effects and instruments appear. Architecture is checked before loading.
2. Select a plug-in and click **Load** with playback stopped. Loading the wrong type displays an error. Loading a new guest or reloading starts it at its defaults.
3. Enable **W** in Cubase and start playback. Move a knob in the original editor.
4. Stop, disable **W**, enable **R** and play back the passage. Host automation controls the guest. The full **Controls** panel is still available for manual mapping checks.
5. Save the project. State recall depends on the original guest, its relative path and the guest’s own state support.

## Limits of this beta

- The first 64 parameters keep their original bridge IDs in guest order. Recording from the plug-in window requires an automatable parameter and edit events from the guest. Some hosts cache names or show numbered controls. Check the mapping when changing plug-ins or versions. Values on the bridge use percentages.

- One guest per instance. First matching class in a bundle. Main mono/stereo bus only. No sidechains, multiple outputs, VST2, AU, 32-bit or Windows plug-ins. Native and universal guests are omitted from the list.
- Short MIDI input messages only, up to 512 per 2,048-frame chunk. No SysEx or MIDI output. Tempo and position forwarding depend on the host. Controls update at block boundaries.
- Synchronous IPC can cause audio dropouts. The host waits up to 50 ms per live chunk or 2 s offline for a response. An unresponsive guest can make loading take about 10 seconds. A failed effect passes dry audio and a failed instrument falls silent. Lower monitoring volume before reloading.
- Guest state is limited to 8 MiB. A failed save may leave the last captured state. Latency is read at load time. Test recall and export before relying on a project.
- A separate process provides crash isolation, not a security sandbox. Only open trusted plug-ins and projects.

## Licence and support

Free software under [AGPL-3.0-only](LICENSE). See [third-party notices](NOTICE.md). No guest plug-ins are bundled. [Optional PayPal tips](SUPPORT.md) support development.
