#pragma once
#include "engine/Exchange.h"
#include <string>
namespace lattice {
bool route(Performance&, int, Send);
std::string warning(const Activity&);
inline constexpr char routingHelp[] =
    "Route MIDI to a monitored instrument track. If unsupported, select Audio only.";
inline constexpr const char* outputs[] = {"Audio only", "MIDI only", "Both"};
} // namespace lattice
