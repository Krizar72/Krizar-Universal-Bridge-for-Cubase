// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#import <Cocoa/Cocoa.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <unistd.h>

namespace kub {
// The guest owns a separate NSWindow in the Intel process. AppKit activation
// alone cannot keep that window above a floating DAW mixer.
class EditorWindow final : public juce::DocumentWindow {
    const pid_t hostPid = getppid();
    bool requested = false;
    __strong id activationObserver = nil;

    NSWindow* nativeWindow() const {
        NSView* view = (__bridge NSView*) getWindowHandle();
        return view.window;
    }

    void raiseWithoutActivation() {
        auto* w = nativeWindow();
        // Keep clear of the higher modal-panel and menu levels.
        w.level = NSFloatingWindowLevel + 1;
        setVisible(true);
        [w orderFrontRegardless];
    }

    void placeOnDisplayOfClick() {
        auto* w = nativeWindow();
        const auto cursor = NSEvent.mouseLocation;
        for (NSScreen* screen in NSScreen.screens) {
            if (!NSPointInRect(cursor, screen.frame)) continue;
            if (screen == w.screen && NSIntersectsRect(screen.visibleFrame, w.frame)) return;
            auto frame = w.frame;
            auto area = screen.visibleFrame;
            frame.origin.x = NSMidX(area) - NSWidth(frame) / 2;
            frame.origin.y = NSMidY(area) - NSHeight(frame) / 2;
            [w setFrame:[w constrainFrameRect:frame toScreen:screen] display:NO];
            return;
        }
    }

public:
    explicit EditorWindow(juce::AudioPluginInstance& p)
        : DocumentWindow(p.getName(), juce::Colour(0xff171a22), closeButton) {
        setUsingNativeTitleBar(true);
        auto* panel = p.createEditorIfNeeded();
        if (!panel) panel = new juce::GenericAudioProcessorEditor(p);
        setContentOwned(panel, true);
        setResizable(panel->isResizable(), false);
        centreWithSize(panel->getWidth(), panel->getHeight());
        setAlwaysOnTop(true);
        auto* w = nativeWindow();
        w.hidesOnDeactivate = NO;
        w.collectionBehavior = NSWindowCollectionBehaviorMoveToActiveSpace
                             | NSWindowCollectionBehaviorFullScreenAuxiliary
                             | NSWindowCollectionBehaviorCanJoinAllApplications;
        juce::Component::SafePointer<EditorWindow> weakWindow(this);
        activationObserver = [NSWorkspace.sharedWorkspace.notificationCenter
            addObserverForName:NSWorkspaceDidActivateApplicationNotification
            object:nil queue:NSOperationQueue.mainQueue usingBlock:^(NSNotification* note) {
                NSRunningApplication* app = note.userInfo[NSWorkspaceApplicationKey];
                if (auto* editor = weakWindow.getComponent())
                    if (app) editor->foregroundChanged(app.processIdentifier);
            }];
    }

    ~EditorWindow() override {
        [NSWorkspace.sharedWorkspace.notificationCenter removeObserver:activationObserver];
        clearContentComponent();
    }

    std::function<void()> onClose;
    void present(bool focus=true) {
        requested = true;
        auto* w = nativeWindow();
        if (w.miniaturized) [w deminiaturize:nil];
        placeOnDisplayOfClick();
        raiseWithoutActivation();
        // Reopening an insert should leave keyboard focus with Cubase.
        if(!focus)return;
        if (@available(macOS 14.0, *)) [NSApp activate];
        else [NSApp activateIgnoringOtherApps:YES];
        [w makeKeyAndOrderFront:nil];
    }

    void foregroundChanged(pid_t pid) {
        if (!requested) return;
        if (pid != hostPid && pid != getpid()) {
            setVisible(false);
        } else if (!nativeWindow().miniaturized) {
            // Returning to the DAW must not take keyboard focus away from it.
            if (!isVisible() || pid == hostPid) raiseWithoutActivation();
        }
    }

    void closeButtonPressed() override {
        requested = false;
        if(onClose)onClose();
        setVisible(false);
    }
};
}
