#pragma once

#include "core/Database.h"
#include "core/EditalLoader.h"
#include "core/Models.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QSpinBox>
#include <QTabWidget>
#include <QTableWidget>
#include <QVector>
#include <optional>

namespace concuser {

struct SimuladoLaunchConfig {
    QString title;
    bool examMode = true; // true = Modo Prova, false = Modo Estudo
    QVector<QuestionSummary> questions;
    QString configJson;
};

class SimuladoDialog : public QDialog {
    Q_OBJECT

public:
    explicit SimuladoDialog(
        const Database& db,
        const QString& editaisDir,
        const QString& defaultPackageCode = QString(),
        QWidget* parent = nullptr);

    SimuladoLaunchConfig resultConfig() const { return m_result; }

private:
    void setupCustomTab(QWidget* tab);
    void setupEditalTab(QWidget* tab);

    void reloadCustomTaxonomies();
    ExamFilter currentCustomFilter() const;
    void refreshCustomPreview();

    void loadAvailableEditais();
    void refreshEditalCoverage();
    void importPdfEdital();
    void acceptAndBuild();

    const Database& m_db;
    QString m_editaisDir;
    QString m_defaultPackageCode;
    SimuladoLaunchConfig m_result;

    QTabWidget* m_tabs = nullptr;
    QPushButton* m_startBtn = nullptr;

    // Tab 1: Personalizado
    QComboBox* m_customPkgCombo = nullptr;
    QComboBox* m_customModeCombo = nullptr;
    QComboBox* m_customBancaCombo = nullptr;
    QComboBox* m_customOrgaoCombo = nullptr;
    QComboBox* m_customDiffCombo = nullptr;
    QSpinBox* m_customCountSpin = nullptr;
    QCheckBox* m_customShuffleCheck = nullptr;
    QCheckBox* m_customOnlyPendingCheck = nullptr;
    QCheckBox* m_customOnlyBookmarkedCheck = nullptr;
    QListWidget* m_customDiscList = nullptr;
    QLabel* m_customPreviewLabel = nullptr;

    // Tab 2: Edital
    QComboBox* m_editalCombo = nullptr;
    QComboBox* m_editalPkgCombo = nullptr;
    QComboBox* m_editalModeCombo = nullptr;
    QSpinBox* m_editalCountSpin = nullptr;
    QLabel* m_editalSummaryLabel = nullptr;
    QTableWidget* m_editalTable = nullptr;
    QVector<EditalBlueprint> m_blueprints;
    std::optional<EditalCoverageReport> m_lastCoverage;
};

} // namespace concuser
