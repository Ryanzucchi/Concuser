#include "ui/HomeView.h"

#include <QColor>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QSettings>
#include <QSplitter>
#include <QVBoxLayout>

namespace concuser {

namespace {

QFrame* buildKpiBox(const QString& title, QLabel** outValueLabel, const QString& accentHex, QWidget* parent) {
    auto* card = new QFrame(parent);
    card->setStyleSheet(QStringLiteral(
        "QFrame { background: #ffffff; border: 1px solid #e2e8f0; border-top: 3px solid %1; border-radius: 8px; }")
                            .arg(accentHex));
    auto* lay = new QVBoxLayout(card);
    lay->setContentsMargins(12, 10, 12, 10);
    lay->setSpacing(3);

    auto* t = new QLabel(title, card);
    t->setStyleSheet(QStringLiteral("color: #64748b; font-size: 12px; font-weight: 600; border: none;"));
    auto* v = new QLabel(QStringLiteral("0"), card);
    v->setStyleSheet(QStringLiteral("color: #0f172a; font-size: 20px; font-weight: 800; border: none;"));
    lay->addWidget(t);
    lay->addWidget(v);

    *outValueLabel = v;
    return card;
}

} // namespace

HomeView::HomeView(const Database& db, QWidget* parent)
    : QWidget(parent), m_db(db) {
    setupUi();
}

void HomeView::setupUi() {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // Top Header
    auto* topBar = new QFrame(this);
    topBar->setObjectName(QStringLiteral("TopBar"));
    auto* topLay = new QHBoxLayout(topBar);
    topLay->setContentsMargins(18, 12, 18, 12);
    topLay->setSpacing(10);

    auto* titleBox = new QVBoxLayout();
    titleBox->setSpacing(2);
    auto* brand = new QLabel(QStringLiteral("Concuser"), topBar);
    brand->setObjectName(QStringLiteral("BrandLabel"));
    auto* sub = new QLabel(QStringLiteral("Escolha uma matéria, prova/órgão ou monte um simulado personalizado / por edital"), topBar);
    sub->setObjectName(QStringLiteral("MutedLabel"));
    titleBox->addWidget(brand);
    titleBox->addWidget(sub);

    m_packageCombo = new QComboBox(topBar);
    m_packageCombo->setMinimumWidth(260);
    m_packageCombo->setToolTip(QStringLiteral("Filtrar o painel inicial por pacote de questões"));

    m_perfBtn = new QPushButton(QStringLiteral("Desempenho"), topBar);
    m_packagesBtn = new QPushButton(QStringLiteral("Pacotes & Backup"), topBar);
    m_themeBtn = new QPushButton(QStringLiteral("Escuro"), topBar);
    m_themeBtn->setCheckable(true);
    {
        QSettings settings;
        m_themeBtn->setChecked(settings.value(QStringLiteral("ui/darkMode"), false).toBool());
    }

    topLay->addLayout(titleBox, 1);
    topLay->addWidget(m_packageCombo);
    topLay->addWidget(m_perfBtn);
    topLay->addWidget(m_packagesBtn);
    topLay->addWidget(m_themeBtn);
    root->addWidget(topBar);

    // Body container
    auto* body = new QWidget(this);
    auto* bodyLay = new QVBoxLayout(body);
    bodyLay->setContentsMargins(20, 16, 20, 18);
    bodyLay->setSpacing(14);

    // Gamification Hero Banner (XP, Level, Daily Goal, Streak, Badges)
    auto* heroCard = new QFrame(body);
    heroCard->setObjectName(QStringLiteral("HeroCard"));
    auto* heroLay = new QVBoxLayout(heroCard);
    heroLay->setContentsMargins(16, 12, 16, 12);
    heroLay->setSpacing(8);

    auto* heroTop = new QHBoxLayout();
    heroTop->setSpacing(12);

    m_levelBadgeLabel = new QLabel(QStringLiteral("Nível 1 · Iniciante"), heroCard);
    m_levelBadgeLabel->setStyleSheet(QStringLiteral(
        "background-color: #4f46e5; color: #ffffff; padding: 4px 12px; border-radius: 12px; font-size: 13px; font-weight: 800;"));

    m_xpTextLabel = new QLabel(QStringLiteral("0 XP (0 / 250 para Nível 2)"), heroCard);
    m_xpTextLabel->setObjectName(QStringLiteral("SectionSubTitle"));

    m_xpBar = new QProgressBar(heroCard);
    m_xpBar->setRange(0, 100);
    m_xpBar->setValue(0);
    m_xpBar->setFixedHeight(14);
    m_xpBar->setMinimumWidth(160);

    m_streakPillLabel = new QLabel(QStringLiteral("🔥 0 dia(s)"), heroCard);
    m_streakPillLabel->setStyleSheet(QStringLiteral(
        "background-color: #fef3c7; color: #92400e; padding: 4px 10px; border-radius: 10px; font-size: 12.5px; font-weight: 700;"));

    m_dailyGoalTextLabel = new QLabel(QStringLiteral("🎯 Meta Hoje: 0/20"), heroCard);
    m_dailyGoalTextLabel->setObjectName(QStringLiteral("SectionSubTitle"));

    m_dailyGoalBar = new QProgressBar(heroCard);
    m_dailyGoalBar->setRange(0, 100);
    m_dailyGoalBar->setValue(0);
    m_dailyGoalBar->setFixedHeight(14);
    m_dailyGoalBar->setMinimumWidth(130);
    m_dailyGoalBar->setStyleSheet(QStringLiteral(
        "QProgressBar::chunk { background-color: #16a34a; border-radius: 5px; }"));

    heroTop->addWidget(m_levelBadgeLabel);
    heroTop->addWidget(m_xpTextLabel);
    heroTop->addWidget(m_xpBar, 1);
    heroTop->addWidget(m_streakPillLabel);
    heroTop->addWidget(m_dailyGoalTextLabel);
    heroTop->addWidget(m_dailyGoalBar, 1);
    heroLay->addLayout(heroTop);

    m_badgesLabel = new QLabel(heroCard);
    m_badgesLabel->setTextFormat(Qt::RichText);
    m_badgesLabel->setWordWrap(true);
    heroLay->addWidget(m_badgesLabel);

    bodyLay->addWidget(heroCard);

    // KPI Row
    auto* kpiRow = new QHBoxLayout();
    kpiRow->setSpacing(10);
    kpiRow->addWidget(buildKpiBox(QStringLiteral("Questões Ativas"), &m_kpiTotalLabel, QStringLiteral("#2563eb"), body));
    kpiRow->addWidget(buildKpiBox(QStringLiteral("Já Resolvidas"), &m_kpiAnsweredLabel, QStringLiteral("#0284c7"), body));
    kpiRow->addWidget(buildKpiBox(QStringLiteral("Aproveitamento"), &m_kpiAccuracyLabel, QStringLiteral("#16a34a"), body));
    kpiRow->addWidget(buildKpiBox(QStringLiteral("Erradas Pendentes"), &m_kpiWrongLabel, QStringLiteral("#dc2626"), body));
    kpiRow->addWidget(buildKpiBox(QStringLiteral("Favoritas (★)"), &m_kpiBookmarkedLabel, QStringLiteral("#d97706"), body));
    bodyLay->addLayout(kpiRow);

    // Quick Action Bar
    auto* actionCard = new QFrame(body);
    actionCard->setObjectName(QStringLiteral("StatementCard"));
    auto* actionLay = new QHBoxLayout(actionCard);
    actionLay->setContentsMargins(14, 12, 14, 12);
    actionLay->setSpacing(10);

    m_freeStudyBtn = new QPushButton(QStringLiteral("▶ Estudo Livre (Todas)"), actionCard);
    m_freeStudyBtn->setObjectName(QStringLiteral("PrimaryButton"));

    m_simuladoBtn = new QPushButton(QStringLiteral("📝 Novo Simulado (Prova / Edital)"), actionCard);
    m_simuladoBtn->setObjectName(QStringLiteral("PrimaryButton"));

    m_recallBtn = new QPushButton(QStringLiteral("🧠 Recordação Ativa (Digitação)"), actionCard);
    m_recallBtn->setToolTip(QStringLiteral("Praticar escrevendo explicações e respostas com simplificação progressiva"));

    m_wrongDrillBtn = new QPushButton(QStringLiteral("✗ Treinar Erradas (0)"), actionCard);
    m_bookmarksBtn = new QPushButton(QStringLiteral("★ Revisar Favoritas (0)"), actionCard);

    actionLay->addWidget(m_freeStudyBtn);
    actionLay->addWidget(m_simuladoBtn);
    actionLay->addWidget(m_recallBtn);
    actionLay->addWidget(m_wrongDrillBtn);
    actionLay->addWidget(m_bookmarksBtn);
    actionLay->addStretch();
    bodyLay->addWidget(actionCard);

    // Main Split: Left = By Subject (Matéria), Right = By Exam / Órgão
    auto* splitter = new QSplitter(Qt::Horizontal, body);
    splitter->setChildrenCollapsible(false);

    // Left: Matérias
    auto* leftCard = new QFrame(splitter);
    leftCard->setObjectName(QStringLiteral("StatementCard"));
    auto* leftLay = new QVBoxLayout(leftCard);
    leftLay->setContentsMargins(14, 12, 14, 12);
    leftLay->setSpacing(8);

    auto* leftHeaderRow = new QHBoxLayout();
    auto* leftTitle = new QLabel(QStringLiteral("Estudar por Matéria (Disciplina)"), leftCard);
    leftTitle->setObjectName(QStringLiteral("PanelTitle"));
    m_discSearchEdit = new QLineEdit(leftCard);
    m_discSearchEdit->setPlaceholderText(QStringLiteral("Filtrar matéria..."));
    m_discSearchEdit->setClearButtonEnabled(true);
    m_discSearchEdit->setMaximumWidth(210);
    leftHeaderRow->addWidget(leftTitle);
    leftHeaderRow->addStretch();
    leftHeaderRow->addWidget(m_discSearchEdit);
    leftLay->addLayout(leftHeaderRow);

    m_disciplinesTable = new QTableWidget(leftCard);
    m_disciplinesTable->setAlternatingRowColors(true);
    m_disciplinesTable->setColumnCount(4);
    m_disciplinesTable->setHorizontalHeaderLabels({
        QStringLiteral("Matéria"),
        QStringLiteral("Questões"),
        QStringLiteral("Aproveitamento"),
        QStringLiteral("Ação")
    });
    m_disciplinesTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_disciplinesTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_disciplinesTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_disciplinesTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    m_disciplinesTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_disciplinesTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_disciplinesTable->verticalHeader()->setVisible(false);
    leftLay->addWidget(m_disciplinesTable, 1);

    // Right: Provas / Órgãos
    auto* rightCard = new QFrame(splitter);
    rightCard->setObjectName(QStringLiteral("StatementCard"));
    auto* rightLay = new QVBoxLayout(rightCard);
    rightLay->setContentsMargins(14, 12, 14, 12);
    rightLay->setSpacing(8);

    auto* rightHeaderRow = new QHBoxLayout();
    auto* rightTitle = new QLabel(QStringLiteral("Estudar por Prova / Órgão"), rightCard);
    rightTitle->setObjectName(QStringLiteral("PanelTitle"));
    m_orgaoSearchEdit = new QLineEdit(rightCard);
    m_orgaoSearchEdit->setPlaceholderText(QStringLiteral("Filtrar prova/órgão..."));
    m_orgaoSearchEdit->setClearButtonEnabled(true);
    m_orgaoSearchEdit->setMaximumWidth(200);
    rightHeaderRow->addWidget(rightTitle);
    rightHeaderRow->addStretch();
    rightHeaderRow->addWidget(m_orgaoSearchEdit);
    rightLay->addLayout(rightHeaderRow);

    m_orgaosTable = new QTableWidget(rightCard);
    m_orgaosTable->setAlternatingRowColors(true);
    m_orgaosTable->setColumnCount(3);
    m_orgaosTable->setHorizontalHeaderLabels({
        QStringLiteral("Órgão / Prova"),
        QStringLiteral("Questões"),
        QStringLiteral("Ações")
    });
    m_orgaosTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_orgaosTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_orgaosTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_orgaosTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_orgaosTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_orgaosTable->verticalHeader()->setVisible(false);
    rightLay->addWidget(m_orgaosTable, 1);

    splitter->addWidget(leftCard);
    splitter->addWidget(rightCard);
    splitter->setStretchFactor(0, 56);
    splitter->setStretchFactor(1, 44);
    bodyLay->addWidget(splitter, 1);

    root->addWidget(body, 1);

    // Signals
    connect(m_packageCombo, &QComboBox::currentIndexChanged, this, [this]() {
        reloadData();
    });
    connect(m_discSearchEdit, &QLineEdit::textChanged, this, [this](const QString& text) {
        const QString needle = text.trimmed().toLower();
        for (int r = 0; r < m_disciplinesTable->rowCount(); ++r) {
            const auto* it = m_disciplinesTable->item(r, 0);
            const bool match = needle.isEmpty() || (it && it->text().toLower().contains(needle));
            m_disciplinesTable->setRowHidden(r, !match);
        }
    });
    connect(m_orgaoSearchEdit, &QLineEdit::textChanged, this, [this](const QString& text) {
        const QString needle = text.trimmed().toLower();
        for (int r = 0; r < m_orgaosTable->rowCount(); ++r) {
            const auto* it = m_orgaosTable->item(r, 0);
            const bool match = needle.isEmpty() || (it && it->text().toLower().contains(needle));
            m_orgaosTable->setRowHidden(r, !match);
        }
    });
    connect(m_perfBtn, &QPushButton::clicked, this, &HomeView::openPerformanceRequested);
    connect(m_packagesBtn, &QPushButton::clicked, this, &HomeView::openPackagesRequested);
    connect(m_themeBtn, &QPushButton::toggled, this, &HomeView::darkModeToggled);

    connect(m_freeStudyBtn, &QPushButton::clicked, this, [this]() {
        emit startFreeStudyRequested(selectedPackageCode(), QString());
    });
    connect(m_simuladoBtn, &QPushButton::clicked, this, [this]() {
        emit startNewSimuladoRequested(selectedPackageCode());
    });
    connect(m_recallBtn, &QPushButton::clicked, this, [this]() {
        emit startActiveRecallRequested(selectedPackageCode());
    });
    connect(m_wrongDrillBtn, &QPushButton::clicked, this, &HomeView::startWrongDrillRequested);
    connect(m_bookmarksBtn, &QPushButton::clicked, this, &HomeView::startBookmarksDrillRequested);

    connect(m_disciplinesTable, &QTableWidget::cellDoubleClicked, this, [this](int row, int /*col*/) {
        if (row >= 0 && m_disciplinesTable->item(row, 0)) {
            emit startFreeStudyRequested(selectedPackageCode(), m_disciplinesTable->item(row, 0)->text());
        }
    });
}

void HomeView::setDarkToggleChecked(bool checked) {
    m_themeBtn->blockSignals(true);
    m_themeBtn->setChecked(checked);
    m_themeBtn->blockSignals(false);
}

QString HomeView::selectedPackageCode() const {
    return m_packageCombo->currentData().toString();
}

void HomeView::refresh(const QString& preferredPackageCode) {
    const QString prev = !preferredPackageCode.isEmpty()
        ? preferredPackageCode
        : m_packageCombo->currentData().toString();

    m_packageCombo->blockSignals(true);
    m_packageCombo->clear();
    m_packageCombo->addItem(QStringLiteral("Pacote: Todos"), QString());
    const auto pkgs = m_db.listPackages();
    for (const auto& p : pkgs) {
        m_packageCombo->addItem(
            QStringLiteral("%1 (%2)").arg(p.name).arg(p.questionCount),
            p.code);
    }
    int idx = prev.isEmpty() ? -1 : m_packageCombo->findData(prev);
    if (idx < 0 && preferredPackageCode.isEmpty() && prev.isEmpty() && pkgs.size() > 1) {
        for (int i = 0; i < pkgs.size(); ++i) {
            if (!pkgs.at(i).code.startsWith(QStringLiteral("seed_"))) {
                idx = m_packageCombo->findData(pkgs.at(i).code);
                break;
            }
        }
    }
    m_packageCombo->setCurrentIndex(idx >= 0 ? idx : 0);
    m_packageCombo->blockSignals(false);

    reloadData();
}

void HomeView::reloadData() {
    const QString pkg = selectedPackageCode();
    const StudyStats stats = m_db.getStudyStats();
    const GamificationStats gs = m_db.getGamificationStats(20);
    const int wrongPending = m_db.listWrongQuestionSummaries().size();
    const int bookmarkedCount = m_db.countBookmarkedQuestions();

    // Update Gamification Hero
    m_levelBadgeLabel->setText(QStringLiteral("Nível %1 · %2").arg(gs.level).arg(gs.levelTitle));
    m_xpTextLabel->setText(
        QStringLiteral("%1 XP (%2 / %3)")
            .arg(gs.totalXp)
            .arg(gs.currentLevelXp)
            .arg(gs.nextLevelXp));
    m_xpBar->setValue(gs.levelProgressPercent());
    m_xpBar->setFormat(QStringLiteral("%1%").arg(gs.levelProgressPercent()));

    m_streakPillLabel->setText(
        gs.streakDays > 0
            ? QStringLiteral("🔥 Ofensiva: %1 dia(s)").arg(gs.streakDays)
            : QStringLiteral("🔥 Comece sua ofensiva hoje!"));
    m_dailyGoalTextLabel->setText(QStringLiteral("🎯 Meta Hoje: %1/%2").arg(gs.todayAnswered).arg(gs.dailyGoal));
    m_dailyGoalBar->setValue(gs.dailyGoalPercent());
    m_dailyGoalBar->setFormat(QStringLiteral("%1%").arg(gs.dailyGoalPercent()));

    QString badgesHtml = QStringLiteral("<span style=\"font-weight:700; color:#64748b;\">Conquistas:</span> ");
    for (const auto& b : gs.badges) {
        if (b.unlocked) {
            badgesHtml += QStringLiteral(
                "<span title=\"%1\" style=\"background:#eef2ff; color:#3730a3; border:1px solid #c7d2fe; "
                "padding:2px 8px; border-radius:6px; font-size:12px; font-weight:700;\">%2 %3</span> ")
                              .arg(b.description.toHtmlEscaped(), b.icon, b.title.toHtmlEscaped());
        } else {
            badgesHtml += QStringLiteral(
                "<span title=\"%1\" style=\"background:#f1f5f9; color:#94a3b8; border:1px solid #e2e8f0; "
                "padding:2px 8px; border-radius:6px; font-size:12px;\">🔒 %2</span> ")
                              .arg(b.description.toHtmlEscaped(), b.title.toHtmlEscaped());
        }
    }
    m_badgesLabel->setText(badgesHtml);

    m_kpiTotalLabel->setText(QString::number(stats.totalQuestions));
    m_kpiAnsweredLabel->setText(QStringLiteral("%1/%2").arg(stats.answeredDistinctQuestions).arg(stats.totalQuestions));
    m_kpiAccuracyLabel->setText(
        stats.totalAttempts > 0 ? QStringLiteral("%1%").arg(QString::number(stats.accuracyPercent(), 'f', 1)) : QStringLiteral("—"));
    m_kpiWrongLabel->setText(QString::number(wrongPending));
    m_kpiBookmarkedLabel->setText(QString::number(bookmarkedCount));

    m_wrongDrillBtn->setText(QStringLiteral("✗ Treinar Erradas (%1)").arg(wrongPending));
    m_wrongDrillBtn->setEnabled(wrongPending > 0);
    m_bookmarksBtn->setText(QStringLiteral("★ Revisar Favoritas (%1)").arg(bookmarkedCount));
    m_bookmarksBtn->setEnabled(bookmarkedCount > 0);

    // Map discipline accuracy
    QHash<QString, double> accByDisc;
    for (const auto& b : m_db.getDisciplinePerformance()) {
        accByDisc.insert(b.name, b.accuracyPercent());
    }

    const auto discs = m_db.listDisciplinesWithCounts(pkg);
    m_disciplinesTable->setRowCount(discs.size());
    for (int i = 0; i < discs.size(); ++i) {
        const auto& [name, count] = discs.at(i);
        m_disciplinesTable->setItem(i, 0, new QTableWidgetItem(name));
        m_disciplinesTable->setItem(i, 1, new QTableWidgetItem(QString::number(count)));

        if (accByDisc.contains(name)) {
            const double pct = accByDisc.value(name);
            auto* pctItem = new QTableWidgetItem(QStringLiteral("%1%").arg(QString::number(pct, 'f', 0)));
            pctItem->setForeground(pct < 60.0 ? QColor(QStringLiteral("#dc2626"))
                : (pct < 80.0 ? QColor(QStringLiteral("#b45309")) : QColor(QStringLiteral("#15803d"))));
            m_disciplinesTable->setItem(i, 2, pctItem);
        } else {
            m_disciplinesTable->setItem(i, 2, new QTableWidgetItem(QStringLiteral("—")));
        }

        auto* btn = new QPushButton(QStringLiteral("Estudar"), m_disciplinesTable);
        connect(btn, &QPushButton::clicked, this, [this, pkg, name]() {
            emit startFreeStudyRequested(pkg, name);
        });
        m_disciplinesTable->setCellWidget(i, 3, btn);
        m_disciplinesTable->setRowHeight(i, 38);
    }

    // Populate Órgãos / Provas
    const auto orgaos = m_db.listOrgaosWithCounts(pkg);
    m_orgaosTable->setRowCount(orgaos.size());
    for (int i = 0; i < orgaos.size(); ++i) {
        const auto& [orgao, count] = orgaos.at(i);
        m_orgaosTable->setItem(i, 0, new QTableWidgetItem(orgao));
        m_orgaosTable->setItem(i, 1, new QTableWidgetItem(QString::number(count)));

        auto* cell = new QWidget(m_orgaosTable);
        auto* cellLay = new QHBoxLayout(cell);
        cellLay->setContentsMargins(4, 2, 4, 2);
        cellLay->setSpacing(6);

        auto* studyBtn = new QPushButton(QStringLiteral("Estudo"), cell);
        auto* examBtn = new QPushButton(QStringLiteral("Prova"), cell);
        connect(studyBtn, &QPushButton::clicked, this, [this, pkg, orgao]() {
            emit startOrgaoStudyRequested(pkg, orgao, false);
        });
        connect(examBtn, &QPushButton::clicked, this, [this, pkg, orgao]() {
            emit startOrgaoStudyRequested(pkg, orgao, true);
        });

        cellLay->addWidget(studyBtn);
        cellLay->addWidget(examBtn);
        m_orgaosTable->setCellWidget(i, 2, cell);
        m_orgaosTable->setRowHeight(i, 38);
    }
}

} // namespace concuser
