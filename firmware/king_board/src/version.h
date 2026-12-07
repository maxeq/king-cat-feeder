#pragma once

// Semantic versioning: MAJOR.MINOR.PATCH. Bump together with CHANGELOG.md and a git tag.
#define FW_VERSION "0.2.0"

// Set at build time: --build-property "compiler.cpp.extra_flags=-DFW_GIT=\"<hash>\""
#ifndef FW_GIT
#define FW_GIT "dev"
#endif

// The build time, defined once in king_board.ino. scripts/ota.sh passes it as -DFW_BUILT_AT (UTC),
// which changes the flags and so rebuilds everything: then it is always right. A plain build falls
// back to __DATE__ __TIME__ of the sketch file, which arduino-cli reuses from its cache when the
// sketch didn't change, so there it can be older than the build.
extern const char FW_BUILT[];
