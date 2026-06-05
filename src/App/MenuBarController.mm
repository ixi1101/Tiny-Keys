#include "MenuBarController.h"

#import <Cocoa/Cocoa.h>

namespace tinykeys
{

namespace
{

NSString* toNSString (const juce::String& text)
{
    return [NSString stringWithUTF8String: text.toRawUTF8()];
}

NSImage* createPianoStatusImage()
{
    NSImage* image = [[NSImage alloc] initWithSize: NSMakeSize (18.0, 18.0)];
    [image lockFocus];

    [[NSColor blackColor] setStroke];
    [[NSColor blackColor] setFill];

    NSBezierPath* outline = [NSBezierPath bezierPathWithRoundedRect: NSMakeRect (1.5, 2.5, 15.0, 13.0)
                                                            xRadius: 2.0
                                                            yRadius: 2.0];
    [outline setLineWidth: 1.7];
    [outline stroke];

    NSBezierPath* divider = [NSBezierPath bezierPath];
    [divider moveToPoint: NSMakePoint (1.5, 10.5)];
    [divider lineToPoint: NSMakePoint (16.5, 10.5)];
    [divider setLineWidth: 1.4];
    [divider stroke];

    for (const auto x : { 4.5, 7.0, 9.5, 12.0, 14.5 })
    {
        NSBezierPath* separator = [NSBezierPath bezierPath];
        [separator moveToPoint: NSMakePoint (x, 2.5)];
        [separator lineToPoint: NSMakePoint (x, 10.5)];
        [separator setLineWidth: 1.1];
        [separator stroke];
    }

    for (const auto x : { 3.7, 6.2, 11.2, 13.7 })
        [[NSBezierPath bezierPathWithRoundedRect: NSMakeRect (x, 8.0, 1.8, 7.5)
                                         xRadius: 0.6
                                         yRadius: 0.6] fill];

    [image unlockFocus];
    [image setTemplate: YES];

    return [image autorelease];
}

} // namespace

} // namespace tinykeys

@interface TinyKeysMenuTarget : NSObject
- (instancetype)initWithOwner:(tinykeys::MenuBarController*)owner;
- (void)runCommand:(id)sender;
@end

@implementation TinyKeysMenuTarget
{
    tinykeys::MenuBarController* owner;
}

- (instancetype)initWithOwner:(tinykeys::MenuBarController*)ownerIn
{
    self = [super init];

    if (self != nil)
        owner = ownerIn;

    return self;
}

- (void)runCommand:(id)sender
{
    if (owner != nullptr && [sender respondsToSelector: @selector (tag)])
        owner->handleCommand (static_cast<tinykeys::MenuCommand> ([sender tag]));
}

@end

namespace tinykeys
{

struct MenuBarController::Impl
{
    explicit Impl (MenuBarController& ownerIn)
        : owner (ownerIn)
    {
        target = [[TinyKeysMenuTarget alloc] initWithOwner: &owner];
        statusItem = [[[NSStatusBar systemStatusBar] statusItemWithLength: NSSquareStatusItemLength] retain];
        statusItem.button.title = @"";
        statusItem.button.image = createPianoStatusImage();
        statusItem.button.imagePosition = NSImageOnly;
        statusItem.button.toolTip = @"Tiny Keys";
    }

    ~Impl()
    {
        if (statusItem != nil)
        {
            [[NSStatusBar systemStatusBar] removeStatusItem: statusItem];
            [statusItem release];
            statusItem = nil;
        }

        [target release];
        target = nil;
    }

    void setTooltip (const juce::String& tooltip)
    {
        statusItem.button.toolTip = toNSString (tooltip);
    }

    void setMenu (TinyKeysEngine::Snapshot snapshot)
    {
        NSMenu* menu = [[NSMenu alloc] initWithTitle: @"Tiny Keys"];
        [menu setAutoenablesItems: NO];

        addDisabledItem (menu, "Mode: " + toDisplayString (snapshot.mode));
        addDisabledItem (menu, "Plugin: " + snapshot.pluginName);
        addDisabledItem (menu, "MIDI: " + snapshot.midiInputName);
        addDisabledItem (menu, "Audio: " + snapshot.audioOutputName);
        addDisabledItem (menu, "Sample rate: " + juce::String (snapshot.sampleRate, 0));
        addDisabledItem (menu, "Buffer size: " + juce::String (snapshot.bufferSize));
        [menu addItem: [NSMenuItem separatorItem]];

        addCommandItem (menu,
                        "Set Active",
                        MenuCommand::SetActive,
                        snapshot.pluginLoaded,
                        snapshot.mode == EngineMode::Active);
        addCommandItem (menu,
                        "Set Soft Standby",
                        MenuCommand::SetSoftStandby,
                        snapshot.pluginLoaded,
                        snapshot.mode == EngineMode::SoftStandby);
        addCommandItem (menu,
                        "Set Full Standby",
                        MenuCommand::SetFullStandby,
                        snapshot.pluginLoaded,
                        snapshot.mode == EngineMode::FullStandby);
        [menu addItem: [NSMenuItem separatorItem]];

        addCommandItem (menu, "Show Plugin Editor", MenuCommand::ShowPluginEditor, snapshot.pluginLoaded, false);
        addCommandItem (menu, "Panic", MenuCommand::Panic, snapshot.pluginLoaded, false);
        addCommandItem (menu, "Settings", MenuCommand::Settings, true, false);
        [menu addItem: [NSMenuItem separatorItem]];
        addCommandItem (menu, "Quit", MenuCommand::Quit, true, false);

        statusItem.menu = menu;
        [menu release];
    }

    void addDisabledItem (NSMenu* menu, const juce::String& title)
    {
        NSMenuItem* item = [[NSMenuItem alloc] initWithTitle: toNSString (title)
                                                      action: nil
                                               keyEquivalent: @""];
        [item setEnabled: NO];
        [menu addItem: item];
        [item release];
    }

    void addCommandItem (NSMenu* menu, const juce::String& title, MenuCommand command, bool enabled, bool checked)
    {
        NSMenuItem* item = [[NSMenuItem alloc] initWithTitle: toNSString (title)
                                                      action: @selector (runCommand:)
                                               keyEquivalent: @""];
        [item setTarget: target];
        [item setTag: static_cast<NSInteger> (command)];
        [item setEnabled: enabled];
        [item setState: checked ? NSControlStateValueOn : NSControlStateValueOff];
        [menu addItem: item];
        [item release];
    }

    MenuBarController& owner;
    NSStatusItem* statusItem = nil;
    TinyKeysMenuTarget* target = nil;
};

MenuBarController::MenuBarController (TinyKeysEngine& engineIn,
                                      std::function<void()> showSettings,
                                      std::function<void()> showPluginEditor,
                                      std::function<void()> quit)
    : engine (engineIn),
      showSettingsCallback (std::move (showSettings)),
      showPluginEditorCallback (std::move (showPluginEditor)),
      quitCallback (std::move (quit)),
      impl (std::make_unique<Impl> (*this))
{
    engine.addListener (*this);
    engineChanged();
}

MenuBarController::~MenuBarController()
{
    engine.removeListener (*this);
}

void MenuBarController::handleCommand (MenuCommand command)
{
    switch (command)
    {
        case MenuCommand::SetActive:
            engine.setMode (EngineMode::Active);
            break;

        case MenuCommand::SetSoftStandby:
            engine.setMode (EngineMode::SoftStandby);
            break;

        case MenuCommand::SetFullStandby:
            engine.setMode (EngineMode::FullStandby);
            break;

        case MenuCommand::ShowPluginEditor:
            if (showPluginEditorCallback != nullptr)
                showPluginEditorCallback();
            break;

        case MenuCommand::Panic:
            engine.panic();
            break;

        case MenuCommand::Settings:
            if (showSettingsCallback != nullptr)
                showSettingsCallback();
            break;

        case MenuCommand::Quit:
            if (quitCallback != nullptr)
                quitCallback();
            break;
    }

    refreshMenu();
}

void MenuBarController::engineChanged()
{
    refreshMenu();
}

void MenuBarController::refreshMenu()
{
    const auto snapshot = engine.getSnapshot();
    impl->setTooltip ("Tiny Keys - " + toDisplayString (snapshot.mode));
    impl->setMenu (snapshot);
}

} // namespace tinykeys
