#include "Scene.h"

// Menu order. Each scene file defines its own const Scene.
extern const Scene TRACER;
extern const Scene LANTERNS;
extern const Scene TIDE;
extern const Scene BLOOM;
extern const Scene PEAK;

namespace scenes {

namespace {
const Scene* const ALL[COUNT] = {&TRACER, &LANTERNS, &TIDE, &BLOOM, &PEAK};
}  // namespace

const Scene& at(uint8_t index) { return *ALL[index < COUNT ? index : 0]; }

}  // namespace scenes
