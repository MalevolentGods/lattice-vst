#import <AppKit/AppKit.h>
void* makeParent() {
    [NSApplication sharedApplication];
    return [[NSView alloc] initWithFrame:NSMakeRect(0, 0, 1620, 1140)];
}
void closeParent(void* view) {
    [(NSView*)view release];
}
