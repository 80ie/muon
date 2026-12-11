#pragma once

#include "panel/config.h"

#include <QString>

#include <optional>

// A key the file leaves out or gets wrong keeps its default, with a warning for a wrong one. An
// item placed again on the shelf, in a group too, is left out there with a warning, so the shelf
// is a tree. A file that does not parse gives none.
std::optional<Config> loadConfig(const QString& path);
bool saveConfig(const Config& config, const QString& path);
