#pragma once
// The big tree in the cafe garden (plot level).

#include "Config.h"
#include "Layout.h"

namespace team02 {

void drawBigTree(const Layout& layout);

// Only the trunk blocks the visitor; the crown is far overhead.
void addBigTreeCollider(Context& ctx, const Layout& layout);

}  // namespace team02
