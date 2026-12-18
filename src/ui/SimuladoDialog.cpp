#include "ui/SimuladoDialog.h"

#include <QColor>
#include <QDir>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMessageBox>
#include <QVBoxLayout>

namespace concuser {

SimuladoDialog::SimuladoDialog(
    const Database& db,
    const QString& editaisDir,
    const QString& defaultPackageCode,
    QWidget* parent)
    : QDialog(parent), m_db(db), m_editaisDir(editaisDir), m_defaultPackageCode(defaultPackageCode) {
    setWindowTitle(QStringLiteral("Novo Simulado — Concuser"));
    resize(820, 620);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(16, 14, 16, 14);
    root->setSpacing(12);

    m_tabs = new QTabWidget(this);
    auto* customTab = new QWidget(m_tabs);
    auto* editalTab = new QWidget(m_tabs);
    setupCustomTab(customTab);
    setupEditalTab(editalTab);

    m_tabs->addTab(customTab, QStringLiteral("Simulado Personalizado"));
    m_tabs->addTab(editalTab, QStringLiteral("Automático por Edital"));
    root->addWidget(m_tabs, 1);

    auto* btnRow = new QHBoxLayout();
    btnRow->addStretch();
    auto* cancelBtn = new QPushButton(QStringLiteral("Cancelar"), this);
    m_startBtn = new QPushButton(QStringLiteral("Iniciar Simulado"), this);
    m_startBtn->setObjectName(QStringLiteral("PrimaryButton"));
    btnRow->addWidget(cancelBtn);
    btnRow->addWidget(m_startBtn);
    root->addLayout(btnRow);

    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_startBtn, &QPushButton::clicked, this, &SimuladoDialog::acceptAndBuild);
    connect(m_tabs, &QTabWidget::currentChanged, this, [this](int idx) {
        if (idx == 0) {
            refreshCustomPreview();
        } else {
            refreshEditalCoverage();
        }
    });

    reloadCustomTaxonomies();
    loadAvailableEditais();
    refreshCustomPreview();
}

void SimuladoDialog::setupCustomTab(QWidget* tab) {
    auto* layout = new QVBoxLayout(tab);
    layout->setContentsMargins(14, 14, 14, 14);
    layout->setSpacing(10);

    auto* form = new QFormLayout();
    form->setSpacing(8);

    m_customModeCombo = new QComboBox(tab);
    m_customModeCombo->addItem(QStringLiteral("Modo Prova (correção somente ao finalizar)"), true);
    m_customModeCombo->addItem(QStringLiteral("Modo Estudo (correção imediata por questão)"), false);
    form->addRow(QStringLiteral("Modo de resolução:"), m_customModeCombo);

    m_customPkgCombo = new QComboBox(tab);
    m_customPkgCombo->addItem(QStringLiteral("Todos os pacotes"), QString());
    for (const auto& pkg : m_db.listPackages()) {
        m_customPkgCombo->addItem(
            QStringLiteral("%1 (%2 questões)").arg(pkg.name).arg(pkg.questionCount),
            pkg.code);
    }
    if (!m_defaultPackageCode.isEmpty()) {
        const int idx = m_customPkgCombo->findData(m_defaultPackageCode);
        if (idx >= 0) {
            m_customPkgCombo->setCurrentIndex(idx);
        }
    }
    form->addRow(QStringLiteral("Pacote:"), m_customPkgCombo);

    auto* rowFilters = new QHBoxLayout();
    m_customBancaCombo = new QComboBox(tab);
    m_customOrgaoCombo = new QComboBox(tab);
    m_customDiffCombo = new QComboBox(tab);
    m_customDiffCombo->addItem(QStringLiteral("Dificuldade: Todas"), QString());
    m_customDiffCombo->addItem(QStringLiteral("Fácil"), QStringLiteral("facil"));
    m_customDiffCombo->addItem(QStringLiteral("Média"), QStringLiteral("media"));
    m_customDiffCombo->addItem(QStringLiteral("Difícil"), QStringLiteral("dificil"));
    rowFilters->addWidget(m_customBancaCombo, 1);
    rowFilters->addWidget(m_customOrgaoCombo, 1);
    rowFilters->addWidget(m_customDiffCombo, 1);
    form->addRow(QStringLiteral("Filtros:"), rowFilters);

    auto* rowQty = new QHBoxLayout();
    m_customCountSpin = new QSpinBox(tab);
    m_customCountSpin->setRange(1, 300);
    m_customCountSpin->setValue(20);
    m_customShuffleCheck = new QCheckBox(QStringLiteral("Embaralhar questões"), tab);
    m_customShuffleCheck->setChecked(true);
    m_customOnlyPendingCheck = new QCheckBox(QStringLiteral("Não respondidas/erradas"), tab);
    m_customOnlyBookmarkedCheck = new QCheckBox(QStringLiteral("Apenas favoritas (★)"), tab);
    rowQty->addWidget(m_customCountSpin);
    rowQty->addSpacing(10);
    rowQty->addWidget(m_customShuffleCheck);
    rowQty->addWidget(m_customOnlyPendingCheck);
    rowQty->addWidget(m_customOnlyBookmarkedCheck);
    rowQty->addStretch();
    form->addRow(QStringLiteral("Quantidade:"), rowQty);

    layout->addLayout(form);

    // Disciplines checklist
    auto* discHeader = new QHBoxLayout();
    auto* discLabel = new QLabel(QStringLiteral("Disciplinas (desmarque todas para incluir qualquer disciplina):"), tab);
    discLabel->setObjectName(QStringLiteral("SectionSubTitle"));
    auto* allBtn = new QPushButton(QStringLiteral("Marcar todas"), tab);
    auto* noneBtn = new QPushButton(QStringLiteral("Limpar"), tab);
    discHeader->addWidget(discLabel);
    discHeader->addStretch();
    discHeader->addWidget(allBtn);
    discHeader->addWidget(noneBtn);
    layout->addLayout(discHeader);

    m_customDiscList = new QListWidget(tab);
    layout->addWidget(m_customDiscList, 1);

    m_customPreviewLabel = new QLabel(tab);
    m_customPreviewLabel->setStyleSheet(QStringLiteral(
        "background: #eff6ff; color: #1e40af; padding: 8px 12px; border-radius: 6px; font-weight: 600;"));
    layout->addWidget(m_customPreviewLabel);

    connect(m_customPkgCombo, &QComboBox::currentIndexChanged, this, [this]() {
        reloadCustomTaxonomies();
        refreshCustomPreview();
    });
    connect(m_customBancaCombo, &QComboBox::currentIndexChanged, this, &SimuladoDialog::refreshCustomPreview);
    connect(m_customOrgaoCombo, &QComboBox::currentIndexChanged, this, &SimuladoDialog::refreshCustomPreview);
    connect(m_customDiffCombo, &QComboBox::currentIndexChanged, this, &SimuladoDialog::refreshCustomPreview);
    connect(m_customCountSpin, &QSpinBox::valueChanged, this, &SimuladoDialog::refreshCustomPreview);
    connect(m_customOnlyPendingCheck, &QCheckBox::toggled, this, &SimuladoDialog::refreshCustomPreview);
    connect(m_customOnlyBookmarkedCheck, &QCheckBox::toggled, this, &SimuladoDialog::refreshCustomPreview);
    connect(m_customDiscList, &QListWidget::itemChanged, this, &SimuladoDialog::refreshCustomPreview);

    connect(allBtn, &QPushButton::clicked, this, [this]() {
        m_customDiscList->blockSignals(true);
        for (int i = 0; i < m_customDiscList->count(); ++i) {
            m_customDiscList->item(i)->setCheckState(Qt::Checked);
        }
        m_customDiscList->blockSignals(false);
        refreshCustomPreview();
    });
    connect(noneBtn, &QPushButton::clicked, this, [this]() {
        m_customDiscList->blockSignals(true);
        for (int i = 0; i < m_customDiscList->count(); ++i) {
            m_customDiscList->item(i)->setCheckState(Qt::Unchecked);
        }
        m_customDiscList->blockSignals(false);
        refreshCustomPreview();
    });
}

void SimuladoDialog::setupEditalTab(QWidget* tab) {
    auto* layout = new QVBoxLayout(tab);
    layout->setContentsMargins(14, 14, 14, 14);
    layout->setSpacing(10);

    auto* topRow = new QHBoxLayout();
    m_editalCombo = new QComboBox(tab);
    auto* pdfBtn = new QPushButton(QStringLiteral("Importar Edital PDF..."), tab);
    pdfBtn->setToolTip(QStringLiteral("Lê localmente um PDF de edital via pdftotext e mapeia as disciplinas no banco"));
    topRow->addWidget(new QLabel(QStringLiteral("Edital:"), tab));
    topRow->addWidget(m_editalCombo, 1);
    topRow->addWidget(pdfBtn);
    layout->addLayout(topRow);

    auto* optsRow = new QHBoxLayout();
    m_editalPkgCombo = new QComboBox(tab);
    m_editalPkgCombo->addItem(QStringLiteral("Banco: Todos os pacotes"), QString());
    for (const auto& pkg : m_db.listPackages()) {
        m_editalPkgCombo->addItem(pkg.name, pkg.code);
    }
    if (!m_defaultPackageCode.isEmpty()) {
        const int idx = m_editalPkgCombo->findData(m_defaultPackageCode);
        if (idx >= 0) {
            m_editalPkgCombo->setCurrentIndex(idx);
        }
    }

    m_editalModeCombo = new QComboBox(tab);
    m_editalModeCombo->addItem(QStringLiteral("Modo Prova"), true);
    m_editalModeCombo->addItem(QStringLiteral("Modo Estudo"), false);

    m_editalCountSpin = new QSpinBox(tab);
    m_editalCountSpin->setRange(5, 180);
    m_editalCountSpin->setValue(60);
    m_editalCountSpin->setSuffix(QStringLiteral(" questões"));

    optsRow->addWidget(m_editalPkgCombo, 2);
    optsRow->addWidget(m_editalModeCombo, 1);
    optsRow->addWidget(m_editalCountSpin);
    layout->addLayout(optsRow);

    m_editalSummaryLabel = new QLabel(tab);
    m_editalSummaryLabel->setWordWrap(true);
    m_editalSummaryLabel->setStyleSheet(QStringLiteral(
        "background: #f8fafc; border: 1px solid #cbd5e1; padding: 8px 12px; border-radius: 6px; font-weight: 600;"));
    layout->addWidget(m_editalSummaryLabel);

    m_editalTable = new QTableWidget(tab);
    m_editalTable->setColumnCount(6);
    m_editalTable->setHorizontalHeaderLabels({
        QStringLiteral("Bloco"),
        QStringLiteral("Disciplina"),
        QStringLiteral("Peso"),
        QStringLiteral("Meta"),
        QStringLiteral("No Banco"),
        QStringLiteral("Selecionadas / Lacuna")
    });
    m_editalTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_editalTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_editalTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_editalTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    m_editalTable->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    m_editalTable->horizontalHeader()->setSectionResizeMode(5, QHeaderView::ResizeToContents);
    m_editalTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_editalTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_editalTable->verticalHeader()->setVisible(false);
    layout->addWidget(m_editalTable, 1);

    connect(pdfBtn, &QPushButton::clicked, this, &SimuladoDialog::importPdfEdital);
    connect(m_editalCombo, &QComboBox::currentIndexChanged, this, &SimuladoDialog::refreshEditalCoverage);
    connect(m_editalPkgCombo, &QComboBox::currentIndexChanged, this, &SimuladoDialog::refreshEditalCoverage);
    connect(m_editalCountSpin, &QSpinBox::valueChanged, this, &SimuladoDialog::refreshEditalCoverage);
}

void SimuladoDialog::reloadCustomTaxonomies() {
    const QString pkg = m_customPkgCombo->currentData().toString();

    m_customBancaCombo->blockSignals(true);
    m_customBancaCombo->clear();
    m_customBancaCombo->addItem(QStringLiteral("Banca: Todas"), QString());
    for (const QString& b : m_db.listTaxonomiesByKind(QStringLiteral("banca"), pkg)) {
        m_customBancaCombo->addItem(b, b);
    }
    m_customBancaCombo->blockSignals(false);

    m_customOrgaoCombo->blockSignals(true);
    m_customOrgaoCombo->clear();
    m_customOrgaoCombo->addItem(QStringLiteral("Órgão: Todos"), QString());
    for (const QString& o : m_db.listTaxonomiesByKind(QStringLiteral("orgao"), pkg)) {
        m_customOrgaoCombo->addItem(o, o);
    }
    m_customOrgaoCombo->blockSignals(false);

    m_customDiscList->blockSignals(true);
    m_customDiscList->clear();
    for (const auto& [disc, count] : m_db.listDisciplinesWithCounts(pkg)) {
        auto* item = new QListWidgetItem(QStringLiteral("%1 (%2)").arg(disc).arg(count), m_customDiscList);
        item->setData(Qt::UserRole, disc);
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(Qt::Unchecked);
    }
    m_customDiscList->blockSignals(false);
}

ExamFilter SimuladoDialog::currentCustomFilter() const {
    ExamFilter f;
    f.packageCode = m_customPkgCombo->currentData().toString();
    f.banca = m_customBancaCombo->currentData().toString();
    f.orgao = m_customOrgaoCombo->currentData().toString();
    f.difficulty = m_customDiffCombo->currentData().toString();
    f.limit = m_customCountSpin->value();
    f.shuffle = m_customShuffleCheck->isChecked();
    f.onlyUnansweredOrWrong = m_customOnlyPendingCheck->isChecked();
    f.onlyBookmarked = m_customOnlyBookmarkedCheck->isChecked();

    for (int i = 0; i < m_customDiscList->count(); ++i) {
        const auto* item = m_customDiscList->item(i);
        if (item->checkState() == Qt::Checked) {
            f.disciplines.append(item->data(Qt::UserRole).toString());
        }
    }
    return f;
}

void SimuladoDialog::refreshCustomPreview() {
    const ExamFilter f = currentCustomFilter();
    const int avail = m_db.countFilteredQuestions(f);
    const int willUse = std::min(avail, f.limit);

    if (avail == 0) {
        m_customPreviewLabel->setText(QStringLiteral("Nenhuma questão encontrada para os filtros selecionados."));
        m_customPreviewLabel->setStyleSheet(QStringLiteral(
            "background: #fef2f2; color: #991b1b; padding: 8px 12px; border-radius: 6px; font-weight: 600;"));
    } else {
        m_customPreviewLabel->setText(
            QStringLiteral("Disponíveis no banco: %1 questões · Este simulado usará %2 questão(ões).")
                .arg(avail)
                .arg(willUse));
        m_customPreviewLabel->setStyleSheet(QStringLiteral(
            "background: #eff6ff; color: #1e40af; padding: 8px 12px; border-radius: 6px; font-weight: 600;"));
    }
    if (m_tabs->currentIndex() == 0) {
        m_startBtn->setEnabled(willUse > 0);
    }
}

void SimuladoDialog::loadAvailableEditais() {
    m_blueprints.clear();
    m_editalCombo->blockSignals(true);
    m_editalCombo->clear();

    QDir dir(m_editaisDir);
    if (dir.exists()) {
        for (const QString& fn : dir.entryList({QStringLiteral("*.json")}, QDir::Files, QDir::Name)) {
            QString err;
            auto bp = EditalLoader::loadFromJson(dir.filePath(fn), &err);
            if (bp.has_value()) {
                m_blueprints.append(*bp);
                const QString label = QStringLiteral("%1 — %2 (%3)")
                                          .arg(bp->orgao, bp->cargo, bp->banca);
                m_editalCombo->addItem(label, m_blueprints.size() - 1);
            }
        }
    }

    m_editalCombo->blockSignals(false);
    if (!m_blueprints.isEmpty()) {
        m_editalCountSpin->setValue(m_blueprints.first().totalExamQuestions);
    }
    refreshEditalCoverage();
}

void SimuladoDialog::importPdfEdital() {
    const QString path = QFileDialog::getOpenFileName(
        this,
        QStringLiteral("Selecionar PDF de Edital"),
        QString(),
        QStringLiteral("Arquivos PDF (*.pdf);;Todos os arquivos (*)"));
    if (path.isEmpty()) {
        return;
    }

    QString err;
    auto bp = EditalLoader::loadFromPdf(path, m_db, &err);
    if (!bp.has_value()) {
        QMessageBox::warning(this, QStringLiteral("Leitura do Edital PDF"), err);
        return;
    }

    m_blueprints.append(*bp);
    const int idx = m_blueprints.size() - 1;
    m_editalCombo->addItem(
        QStringLiteral("[PDF] %1 (%2 disciplinas detectadas)").arg(bp->orgao).arg(bp->disciplines.size()),
        idx);
    m_editalCombo->setCurrentIndex(m_editalCombo->count() - 1);
    refreshEditalCoverage();
}

void SimuladoDialog::refreshEditalCoverage() {
    m_editalTable->setRowCount(0);
    m_lastCoverage.reset();

    const int bpIdx = m_editalCombo->currentData().toInt();
    if (m_editalCombo->count() == 0 || bpIdx < 0 || bpIdx >= m_blueprints.size()) {
        m_editalSummaryLabel->setText(QStringLiteral("Nenhum edital carregado. Clique em 'Importar Edital PDF...' para analisar um edital local."));
        if (m_tabs->currentIndex() == 1) {
            m_startBtn->setEnabled(false);
        }
        return;
    }

    const EditalBlueprint& bp = m_blueprints.at(bpIdx);
    const QString pkg = m_editalPkgCombo->currentData().toString();
    const int desired = m_editalCountSpin->value();

    EditalCoverageReport rep = EditalLoader::buildCoverageAndExam(m_db, bp, desired, pkg, true);
    m_lastCoverage = rep;

    m_editalTable->setRowCount(rep.items.size());
    for (int i = 0; i < rep.items.size(); ++i) {
        const auto& it = rep.items.at(i);
        m_editalTable->setItem(i, 0, new QTableWidgetItem(it.blockName));
        m_editalTable->setItem(i, 1, new QTableWidgetItem(it.discipline));
        m_editalTable->setItem(i, 2, new QTableWidgetItem(QString::number(it.weight)));
        m_editalTable->setItem(i, 3, new QTableWidgetItem(QString::number(it.targetCount)));
        m_editalTable->setItem(i, 4, new QTableWidgetItem(QString::number(it.availableInDb)));

        const QString selText = it.missingCount > 0
            ? QStringLiteral("%1 (faltam %2)").arg(it.selectedCount).arg(it.missingCount)
            : QStringLiteral("%1 (OK)").arg(it.selectedCount);
        auto* statusItem = new QTableWidgetItem(selText);
        if (it.missingCount > 0) {
            statusItem->setForeground(QColor(QStringLiteral("#b45309")));
            statusItem->setBackground(QColor(QStringLiteral("#fef3c7")));
        } else {
            statusItem->setForeground(QColor(QStringLiteral("#15803d")));
        }
        m_editalTable->setItem(i, 5, statusItem);
    }

    if (rep.totalMissing > 0) {
        m_editalSummaryLabel->setText(
            QStringLiteral("Cobertura parcial: %1 de %2 questões disponíveis no banco (faltam %3 em temas com lacuna — nenhuma questão foi inventada).")
                .arg(rep.totalSelected)
                .arg(rep.totalTarget)
                .arg(rep.totalMissing));
        m_editalSummaryLabel->setStyleSheet(QStringLiteral(
            "background: #fffbeb; color: #92400e; border: 1px solid #fde68a; padding: 8px 12px; border-radius: 6px; font-weight: 600;"));
    } else {
        m_editalSummaryLabel->setText(
            QStringLiteral("Cobertura completa: %1 de %2 questões selecionadas proporcionalmente aos pesos do edital.")
                .arg(rep.totalSelected)
                .arg(rep.totalTarget));
        m_editalSummaryLabel->setStyleSheet(QStringLiteral(
            "background: #ecfdf5; color: #166534; border: 1px solid #bbf7d0; padding: 8px 12px; border-radius: 6px; font-weight: 600;"));
    }

    if (m_tabs->currentIndex() == 1) {
        m_startBtn->setEnabled(rep.totalSelected > 0);
    }
}

void SimuladoDialog::acceptAndBuild() {
    if (m_tabs->currentIndex() == 0) {
        const ExamFilter f = currentCustomFilter();
        const QVector<QuestionSummary> qs = m_db.queryFilteredQuestions(f);
        if (qs.isEmpty()) {
            QMessageBox::information(this, QStringLiteral("Simulado"), QStringLiteral("Nenhuma questão corresponde aos filtros."));
            return;
        }
        m_result.examMode = m_customModeCombo->currentData().toBool();
        m_result.questions = qs;
        m_result.title = f.disciplines.size() == 1
            ? QStringLiteral("Simulado — %1 (%2q)").arg(f.disciplines.first()).arg(qs.size())
            : QStringLiteral("Simulado Personalizado (%1q)").arg(qs.size());

        QJsonObject cfg;
        cfg.insert(QStringLiteral("type"), QStringLiteral("custom"));
        cfg.insert(QStringLiteral("package"), f.packageCode);
        cfg.insert(QStringLiteral("banca"), f.banca);
        cfg.insert(QStringLiteral("difficulty"), f.difficulty);
        cfg.insert(QStringLiteral("count"), qs.size());
        m_result.configJson = QString::fromUtf8(QJsonDocument(cfg).toJson(QJsonDocument::Compact));
        accept();
    } else {
        if (!m_lastCoverage.has_value() || m_lastCoverage->selectedQuestions.isEmpty()) {
            QMessageBox::information(this, QStringLiteral("Simulado por Edital"), QStringLiteral("Nenhuma questão disponível para este edital."));
            return;
        }
        m_result.examMode = m_editalModeCombo->currentData().toBool();
        m_result.questions = m_lastCoverage->selectedQuestions;
        m_result.title = QStringLiteral("Simulado Edital — %1 (%2q)")
                             .arg(m_lastCoverage->blueprint.orgao)
                             .arg(m_result.questions.size());

        QJsonObject cfg;
        cfg.insert(QStringLiteral("type"), QStringLiteral("edital"));
        cfg.insert(QStringLiteral("edital_code"), m_lastCoverage->blueprint.code);
        cfg.insert(QStringLiteral("target"), m_lastCoverage->totalTarget);
        cfg.insert(QStringLiteral("selected"), m_lastCoverage->totalSelected);
        cfg.insert(QStringLiteral("missing"), m_lastCoverage->totalMissing);
        m_result.configJson = QString::fromUtf8(QJsonDocument(cfg).toJson(QJsonDocument::Compact));
        accept();
    }
}

} // namespace concuser
