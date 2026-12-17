#pragma once

#include "core/Database.h"
#include "core/Models.h"

#include <QString>

namespace concuser {

class SeedLoader {
public:
    // Imports or updates a JSON question package idempotently, preserving existing user attempts and scratchpads.
    static PackageImportResult importPackageFile(Database& db, const QString& jsonPath);
};

} // namespace concuser
