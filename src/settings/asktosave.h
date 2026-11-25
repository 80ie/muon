#pragma once

#include <functional>

class QWidget;

// Asks whether to keep the changes. Save calls `save`, which says whether it worked, and Discard
// calls `discard`; `then` follows either that worked. Cancel and a failed Save do not.
void askToSave(QWidget* parent, std::function<bool()> save, std::function<void()> discard,
    std::function<void()> then);
