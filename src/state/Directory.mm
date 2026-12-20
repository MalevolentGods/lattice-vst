#include "state/Library.h"
#import <Foundation/Foundation.h>

std::filesystem::path lattice::userDirectory() {
    @autoreleasepool {
        NSURL* url = [[NSFileManager.defaultManager URLsForDirectory:NSApplicationSupportDirectory
                                                           inDomains:NSUserDomainMask] firstObject];
        if (!url.fileSystemRepresentation)
            return {};
        return std::filesystem::path(url.fileSystemRepresentation) / "Lattice" / "Presets";
    }
}
