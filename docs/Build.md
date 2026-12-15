# Krizar Universal Bridge for Cubase · Build and test 0.2.0

## Build on Apple silicon

Use Xcode Command Line Tools with the macOS 14 SDK or later, CMake 3.22+ and a macOS SDK with both arm64 and x86_64 targets. Run these commands in Terminal from the root of the source tree.

```sh
./Scripts/build.command
```

By default CMake fetches JUCE 8.0.12 at the revision and SHA-256 in CMakeLists.txt. For an offline build from the full distribution, extract the dependency alongside the source folder first. From within SourceCode, run the following.

```sh
mkdir -p build/juce
tar -xzf ../JUCE-source.tar.gz -C build/juce --strip-components=1
JUCE_SOURCE_DIR="$PWD/build/juce" ./Scripts/build.command
```

The final line prints the package directory. The script builds the Intel executable and the two native plug-ins separately. It embeds KUBHost inside each VST3, signs the helper and then the bundle with local ad hoc signatures, and checks both. Use the finished package folder. The intermediate VST3 targets lack the helper. No files are installed during a build.

Optional environment variables include CMAKE for the executable, KUB_BUILD_DIR for an absolute build directory and KUB_JOBS for parallelism. When using a local JUCE source, supply JUCE_SOURCE_DIR on each build.

## Run integration checks

With Rosetta installed, build the test-only Intel instrument and run the verifier. Substitute the absolute printed directory for PACKAGE_DIRECTORY.

```sh
KUB_TESTS=ON ./Scripts/build.command
./Scripts/check.command "PACKAGE_DIRECTORY"
```

The test puts a synthetic instrument in a temporary home directory, exercises MIDI timing, automation, block splitting, save/restore on a new instance and the stopped-helper fallback. It opens the bridge panel and checks the automatic editor, dynamic titles and compact size. When the test instrument editor appears, it sends one gesture with two values. The test checks the exact sequence and verifies that playback produces no echo. The test guest exits deliberately on note 127. Never install it as a musical instrument.

To check installed effects, append their exact paths relative to the system (S/) or user (U/) VST3 folder. The test expects the default preset to alter a stereo 440 Hz tone.

```sh
./Scripts/check.command "PACKAGE_DIRECTORY" "S/DirtyFilterPlus.vst3" "U/HoRNet3XOver.vst3"
```

These checks use a JUCE VST3 host. They leave scheduling under real DAW load and compatibility with other hosts unverified.

### Guest editor check

With KUB_TESTS enabled, run this optional test on a Mac with a graphical session. Replace the sample path with a trusted Intel VST3 installed on the test Mac.

```sh
cmake --build build/x86_64 --target EditorCheck --config Release
build/x86_64/EditorCheck_artefacts/Release/EditorCheck "/Library/Audio/Plug-Ins/VST3/DirtyFilterPlus.vst3"
```

This Intel executable opens the real editor and checks its native window level. It simulates switching away and back, closing, and reopening. To check a DAW session, press **Editor**, click the mixer, switch to another application and return. The editor should stay above the DAW, hide while another app is active and stay closed after an explicit close.

## Compilazione in italiano

- Installa gli strumenti a riga di comando di Xcode e CMake 3.22 o successivo.
- Apri il Terminale nella cartella dei sorgenti che contiene CMakeLists.txt.
- Esegui `./Scripts/build.command` con una connessione Internet oppure usa i tre comandi per la compilazione offline riportati sopra.
- Apri la cartella indicata nell’ultima riga del Terminale.
- Chiudi Cubase.
- Avvia **Install.command** da quella cartella.

I due VST3 finali includono il processo Intel. I file intermedi generati da CMake sono incompleti. Il programma di verifica usa un host separato da Cubase. Il sintetizzatore usato per il test resta fuori dal pacchetto da installare.
