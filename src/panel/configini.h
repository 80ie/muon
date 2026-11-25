#pragma once

#include "panel/config.h"

#include <QString>

#include <optional>

// The config of the `config.ini` that jian wrote before `config.toml`: its panel group, and a
// group for each item, keyed by type. None, with a warning, for a file that cannot be read or
// has a bad panel value.
std::optional<Config> importConfigIni(const QString& path);
