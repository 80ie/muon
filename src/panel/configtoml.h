#pragma once

#include "panel/config.h"

#include <QString>

#include <optional>
#include <string_view>

// The edge's name in the file, as in `[shelf.left]`.
std::string_view edgeName(Qt::Edge edge);
std::optional<Qt::Edge> edgeNamed(std::string_view name);

// A key the file leaves out or gets wrong keeps its default, with a warning for a wrong one. An
// item placed again, on any shelf or in a group, is left out there with a warning, so each shelf
// is a tree. A file that does not parse gives none.
std::optional<Config> loadConfig(const QString& path);
bool saveConfig(const Config& config, const QString& path);
