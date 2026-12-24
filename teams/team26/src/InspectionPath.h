#pragma once

// Inspection path. MyZone calls these functions by these names.

#include <citylab/CityLab.h>

namespace team26 {

struct InspectionPath {
    bool showCurve = false;
};

inline void initInspectionPath(InspectionPath&, float halfWidth, float halfDepth, float gateWidth) {
    (void)halfWidth;
    (void)halfDepth;
    (void)gateWidth;
}

inline void resetInspectionPath(InspectionPath& path) { path.showCurve = false; }

inline void updateInspectionPath(InspectionPath&, const citylab::Frame&) {}

inline void onInspectionKey(InspectionPath& path, int key) {
    if (key == 'p') path.showCurve = !path.showCurve;
}

inline void drawInspectionPath(const InspectionPath&) {}

}  // namespace team26
