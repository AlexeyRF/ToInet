#pragma once
#include "utils.hpp"

namespace ui {

bool InitTrayAndMainWindow(HINSTANCE hInstance, bool showMainOnStart);
int RunEventLoop();
void ShowMainWindow();
void RefreshUiState();
void CleanupTray();

} // namespace ui
