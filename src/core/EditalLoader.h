#pragma once

#include "core/Database.h"
#include "core/Models.h"

#include <QString>
#include <optional>

namespace concuser {

class EditalLoader {
public:
    // Loads a structured JSON edital blueprint (e.g., data/editais/trt23_2026_tec_ti.json).
    static std::optional<EditalBlueprint> loadFromJson(const QString& jsonPath, QString* errorOut = nullptr);

    // Extracts text locally from a PDF edital (via pdftotext) and matches disciplines against the local DB.
    static std::optional<EditalBlueprint> loadFromPdf(
        const QString& pdfPath,
        const Database& db,
        QString* errorOut = nullptr);

    // Builds an edital-oriented exam proportional to discipline weights, explicitly reporting missing gaps without inventing questions.
    static EditalCoverageReport buildCoverageAndExam(
        const Database& db,
        const EditalBlueprint& blueprint,
        int desiredTotalQuestions,
        const QString& packageCodeFilter = QString(),
        bool shuffle = true);
};

} // namespace concuser
