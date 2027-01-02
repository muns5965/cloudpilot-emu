#pragma once
// Experimental CellVic PDXK 1.5I support, compiled in by CELLVIC=1 only.
#include <vector>
#include <cstdlib>

inline bool cvProbePenDown;
inline bool cvProbePenChanged;
inline int cvProbeRawX;
inline int cvProbeRawY;

constexpr unsigned cvBootMarker = 0x0a520052;

// Set by the probe as it launches an application, when CELLVIC_APILOG is in the
// environment: every system call made from RAM is then written to stderr.
inline bool cvApiLog;

// CELLVIC_TRACE in the environment turns the SPI log on; looked up once.
inline bool cvTrace() {
    static const bool on = std::getenv("CELLVIC_TRACE") != nullptr;
    return on;
}

// fonts for the next boot, taken from an earlier firmware (see cvFont)
inline std::vector<unsigned char> cvFontFile;
