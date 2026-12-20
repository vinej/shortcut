// QTC-13 { the program's settings and data folder, in the user's standard places, never beside its code; a level
// RICA launches (a branch, the candidate) is given its own data folder: it never works on production's. } QTC-13
#pragma once

#include <QString>

namespace app::paths {

/// The level RICA launched ("main", a branch), or empty: production, started by the user.
QString level();
/// The data folder: the level's (RICA_LEVEL_DATA_DIR), or the user's standard one. Made if missing.
QString dataFolder();
/// The settings file: in the level's data folder, or in the user's standard place for settings.
QString settingsFile();

} // namespace app::paths
