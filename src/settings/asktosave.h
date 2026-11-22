#pragma once

#include <functional>

class PaletteEditor;
class QWidget;

// Calls `then` at once when the palette has no unsaved changes. Otherwise asks to save them, and
// calls `then` after Save has worked or Discard has reverted. Cancel and a failed Save do not.
void askToSave(QWidget* parent, PaletteEditor& editor, std::function<void()> then);
