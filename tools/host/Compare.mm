// Manual, silent visual review. Each process hosts one local instrument or effect.
#include "ModuleHost.h"
#include "pluginterfaces/gui/iplugview.h"
#include "public.sdk/source/vst/hosting/module.h"
#include "public.sdk/source/vst/hosting/plugprovider.h"
#import <Cocoa/Cocoa.h>
#import <QuartzCore/QuartzCore.h>
#include <cmath>
using namespace host;

@interface ComparePanel : NSObject <NSWindowDelegate>
@property(nonatomic, assign) NSView* mask;
@property(nonatomic, assign) NSView* canvas;
@property(nonatomic, assign) BOOL playing;
@end
@implementation ComparePanel
- (void)toggle:(NSButton*)sender {
    self.playing = !self.playing;
    sender.title = self.playing ? @"Stop" : @"Play";
}
- (void)cover:(NSButton*)sender {
    self.mask.hidden = !self.mask.hidden;
    sender.title = self.mask.hidden ? @"Cover name" : @"Reveal name";
}
- (void)gray:(NSButton*)sender {
    CIFilter* filter = [CIFilter filterWithName:@"CIColorControls"];
    [filter setValue:@0 forKey:@"inputSaturation"];
    BOOL color = self.canvas.contentFilters.count == 0;
    self.canvas.contentFilters = color ? @[ filter ] : @[];
    sender.title = color ? @"Color" : @"Grayscale";
}
- (void)windowWillClose:(NSNotification*)note {
    [NSApp stop:nil];
}
@end

struct Frame : IPlugFrame {
    __weak NSView* canvas;
    __weak NSView* mask;
    tresult PLUGIN_API queryInterface(const TUID, void** out) override {
        *out = nullptr;
        return kNoInterface;
    }
    uint32 PLUGIN_API addRef() override { return 1; }
    uint32 PLUGIN_API release() override { return 1; }
    tresult PLUGIN_API resizeView(IPlugView* view, ViewRect* size) override {
        if (view->onSize(size) != kResultOk)
            return kResultFalse;
        double z = size->getWidth() / canvas.frame.size.width;
        auto f = mask.frame;
        [canvas setFrameSize:NSMakeSize(size->getWidth(), size->getHeight())];
        mask.frame = NSMakeRect(f.origin.x * z, f.origin.y * z, f.size.width * z, f.size.height * z);
        [canvas scrollPoint:NSMakePoint(0, size->getHeight() -
                                               canvas.enclosingScrollView.contentSize.height)];
        return kResultOk;
    }
};
int main(int argc, char** argv) {
    @autoreleasepool {
        if (argc != 4)
            return 1;
        [NSApplication sharedApplication];
        [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
        std::string why;
        auto module = VST3::Hosting::Module::create(argv[1], why);
        if (!module) {
            fprintf(stderr, "%s\n", why.c_str());
            return 2;
        }
        HostApplication host;
        PluginContextFactory::instance().setPluginContext(&host);
        auto factory = module->getFactory();
        auto classes = factory.classInfos();
        auto entry =
            std::ranges::find_if(classes, [](auto& c) { return c.category() == "Audio Module Class"; });
        if (entry == classes.end())
            return 3;
        PlugProvider provider(factory, *entry, true);
        if (!provider.initialize())
            return 4;
        auto component = provider.getComponentPtr();
        auto controller = provider.getControllerPtr();
        FUnknownPtr<IAudioProcessor> proc(component);
        ProcessSetup setup{kRealtime, kSample32, 256, 48000};
        if (!proc || proc->setupProcessing(setup) != kResultOk ||
            component->setActive(true) != kResultOk || proc->setProcessing(true) != kResultOk)
            return 5;
        auto view = owned(controller->createView(ViewType::kEditor));
        ViewRect r;
        if (!view || view->getSize(&r) != kResultOk)
            return 6;
        double w = r.getWidth(), h = r.getHeight();
        auto screen = NSScreen.mainScreen.visibleFrame;
        double visible = std::min(h, screen.size.height - 85);
        auto window =
            [[NSWindow alloc] initWithContentRect:NSMakeRect(0, 0, w, visible + 40)
                                        styleMask:NSWindowStyleMaskTitled | NSWindowStyleMaskClosable |
                                                  NSWindowStyleMaskMiniaturizable
                                          backing:NSBackingStoreBuffered
                                            defer:NO];
        window.releasedWhenClosed = NO;
        window.title = [NSString stringWithFormat:@"Review %s", argv[2]];
        auto panel = [ComparePanel new];
        window.delegate = panel;
        auto scroll = [[NSScrollView alloc] initWithFrame:NSMakeRect(0, 0, w, visible)];
        scroll.hasVerticalScroller = YES;
        scroll.scrollerStyle = NSScrollerStyleOverlay;
        auto canvas = [[NSView alloc] initWithFrame:NSMakeRect(0, 0, w, h)];
        canvas.wantsLayer = YES;
        panel.canvas = canvas;
        scroll.documentView = canvas;
        [window.contentView addSubview:scroll];
        [canvas scrollPoint:NSMakePoint(0, h - visible)];
        Frame frame;
        frame.canvas = canvas;
        scroll.hasHorizontalScroller = YES;
        view->setFrame(&frame);
        if (view->attached((__bridge void*)canvas, kPlatformTypeNSView) != kResultOk)
            return 7;
        double x = std::atoi(argv[3]);
        auto mask = [[NSView alloc] initWithFrame:NSMakeRect(x, h - 49, 180, 44)];
        panel.mask = mask;
        frame.mask = mask;
        mask.wantsLayer = YES;
        mask.layer.backgroundColor = NSColor.darkGrayColor.CGColor;
        [canvas addSubview:mask];
        int index = 0;
        auto button = [&](NSString* label, SEL action) {
            auto b = [NSButton buttonWithTitle:label target:panel action:action];
            b.frame = NSMakeRect(12 + index++ * 150, visible + 4, 140, 32);
            [window.contentView addSubview:b];
        };
        button(@"Play", @selector(toggle:));
        button(@"Reveal name", @selector(cover:));
        button(@"Grayscale", @selector(gray:));
        [window center];
        [window makeKeyAndOrderFront:nil];
        Block block(256);
        float source[2][256]{};
        float* channels[] = {source[0], source[1]};
        AudioBusBuffers in;
        in.numChannels = 2;
        in.channelBuffers32 = channels;
        if (component->getBusCount(kAudio, kInput)) {
            block.data.numInputs = 1;
            block.data.inputs = &in;
        }
        int64 sample = 0;
        auto tick = [&]() {
            for (int i = 0; i < 4; ++i) {
                lattice::Context c = timeline::at({}, int(sample));
                c.playing = panel.playing;
                block.context(c);
                for (int j = 0; j < 256; ++j)
                    source[0][j] = source[1][j] = c.playing ? .1f * std::sin((sample + j) * .035) : 0.f;
                if (proc->process(block.data) != kResultOk)
                    fprintf(stderr, "process rejected\n");
                if (c.playing)
                    sample += 256;
            }
        };
        auto timer = [NSTimer scheduledTimerWithTimeInterval:1024. / 48000
                                                     repeats:YES
                                                       block:^(NSTimer*) {
                                                         tick();
                                                       }];
        [NSApp run];
        [timer invalidate];
        view->removed();
        view->setFrame(nullptr);
        proc->setProcessing(false);
        component->setActive(false);
        PluginContextFactory::instance().setPluginContext(nullptr);
    }
}
