#pragma once
// Experimental CellVic PDXK 1.5I support, compiled in by CELLVIC=1 only.
#include <cstdlib>

inline bool cvProbePenDown;
inline bool cvProbePenChanged;
inline int cvProbeRawX;
inline int cvProbeRawY;

constexpr unsigned cvBootMarker = 0x0a520052;

// CELLVIC_TRACE in the environment turns the SPI log on; looked up once.
inline bool cvTrace() {
    static const bool on = std::getenv("CELLVIC_TRACE") != nullptr;
    return on;
}
