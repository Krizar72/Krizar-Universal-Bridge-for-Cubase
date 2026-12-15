// SPDX-License-Identifier: AGPL-3.0-only
// Intel-only test executable. No DAW, file writes or system settings required.
#include "EditorWindow.h"
#include <iostream>
using namespace juce;

static void check(bool passed, const char* message) {
    if (!passed) throw std::runtime_error(message);
}

static void testEditor(const String& path) {
    VST3PluginFormat format;
    OwnedArray<PluginDescription> types;
    format.findAllTypesForFile(types, path);
    check(!types.isEmpty(), "VST3 not found");
    String error;
    auto guest = format.createInstanceFromDescription(*types[0], 44100, 512, error);
    check(guest != nullptr, "VST3 init failed");
    guest->prepareToPlay(44100, 512);
    {
        kub::EditorWindow editor(*guest);
        editor.present();
        MessageManager::getInstance()->runDispatchLoopUntil(350);
        NSView* view = (__bridge NSView*) editor.getWindowHandle();
        auto* w = view.window;
        auto floating = [w] {
            return w.visible && w.level > NSFloatingWindowLevel && w.level < NSModalPanelWindowLevel;
        };
        check(w && floating(), "initial stacking level");
        check(w.frame.size.width > 0 && w.frame.size.height > 0, "window size");
        check(!w.hidesOnDeactivate, "hidden on DAW activation");
        check((w.collectionBehavior & NSWindowCollectionBehaviorFullScreenAuxiliary) != 0, "full screen");
        auto* content = editor.getContentComponent();
        check(content && content->isShowing(), "missing editor");
        std::cout << guest->getName() << " " << content->getWidth() << "x" << content->getHeight()
                  << " native=" << (dynamic_cast<GenericAudioProcessorEditor*>(content)==nullptr)
                  << " level=" << w.level << " floating=" << NSFloatingWindowLevel
                  << " modal=" << NSModalPanelWindowLevel << std::endl;
        // Simulate the workspace events delivered to the helper's observer.
        editor.foregroundChanged(getppid());
        check(floating(), "DAW foreground");
        editor.foregroundChanged(-1);
        check(!w.visible, "editor covered a different app");
        editor.foregroundChanged(getppid());
        check(floating(), "return to DAW");
        editor.closeButtonPressed();
        editor.foregroundChanged(getppid());
        check(!w.visible, "explicitly closed editor reappeared");
        editor.present();
        check(floating(), "reopen");
        editor.present();
        check(view.window == w && floating(), "duplicate or hidden editor");
        editor.closeButtonPressed();
        std::cout << "PASS foreground, suspend, restore, close, reopen" << std::endl;
    }
    guest->releaseResources();
}

int main(int argc, char** argv) try {
    @autoreleasepool {
        check(argc > 1, "EditorCheck /absolute/guest.vst3 ...");
        ScopedJuceInitialiser_GUI gui;
        [NSApp setActivationPolicy:NSApplicationActivationPolicyAccessory];
        for (int i=1; i<argc; ++i) testEditor(String::fromUTF8(argv[i]));
    }
    return 0;
} catch(const std::exception& error) {
    std::cerr << "FAIL " << error.what() << std::endl;
    return 1;
}
