# Krizar Universal Bridge for Cubase

**VST3 for Steinberg Cubase · macOS · Apple silicon · 0.1.0 beta**

[Download the macOS beta](https://github.com/Krizar72/Krizar-Universal-Bridge-for-Cubase/releases/tag/v0.1.0-beta) · [Italiano](docs/Italiano.md) · [Build and test](docs/Build.md) · [Support via PayPal](SUPPORT.md)

Use older Intel-only Mac VST3 effects and instruments in **Cubase on Apple silicon**. Insert **Krizar Bridge FX** on an audio channel or add **Krizar Bridge Instrument** to an instrument track. Each loaded plug-in runs in a separate Intel process under Rosetta. Cubase stays native.

## Beta testing

DirtyFilterPlus, HoRNet3XOver and a test instrument passed checks in a separate JUCE VST3 host on macOS 26.7.4. Testing inside Cubase is still pending. Compatibility depends on the guest, its licensing software and the host. Work on a copy of your project and keep a rendered track for future sessions.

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
3. Click **Open editor** to show the guest in a separate window. Closing that window leaves processing active.
4. For automation, use the numbered controls on the bridge. **Control 01** through **Control 64** follow guest parameter order. Check mappings after changing plug-ins or versions. Changes made inside the separate guest editor may not write host automation.
5. Save the project. State recall depends on the original guest, its relative path and the guest’s own state support.

## Limits of this beta

- One guest per instance. First matching class in a bundle. Main mono/stereo bus only. No sidechains, multiple outputs, VST2, AU, 32-bit or Windows plug-ins. Native and universal guests are omitted from the list.
- Short MIDI input messages only, up to 512 per 2,048-frame chunk. No SysEx or MIDI output. Tempo and position forwarding depend on the host. Controls update at block boundaries.
- Synchronous IPC can cause audio dropouts. The host waits up to 50 ms per live chunk or 2 s offline for a response. An unresponsive guest can make loading take about 10 seconds. A failed effect passes dry audio and a failed instrument falls silent. Lower monitoring volume before reloading.
- Guest state is limited to 8 MiB. A failed save may leave the last captured state. Latency is read at load time. Test recall and export before relying on a project.
- A separate process provides crash isolation, not a security sandbox. Only open trusted plug-ins and projects.

## Licence and support

Free software under [AGPL-3.0-only](LICENSE). See [third-party notices](NOTICE.md). No guest plug-ins are bundled. [Optional PayPal tips](SUPPORT.md) support development.
