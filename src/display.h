#pragma once

#include "dashboard.h"

namespace home_pixel {

bool beginDisplay(unsigned brightness);
void showDashboard(Theme theme, Connection connection, const Snapshot &snapshot, unsigned windowIndex);

}  // namespace home_pixel
