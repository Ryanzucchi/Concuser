#include "ui/MainWindow.h"

#include "core/SeedLoader.h"
#include "ui/PackageManagerDialog.h"
#include "ui/PerformanceDialog.h"
#include "ui/SimuladoDialog.h"
#include "ui/Theme.h"

#include <QApplication>
#include <QCloseEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QSettings>
#include <QStatusBar>
#include <QVBoxLayout>

namespace concuser {

MainWindow::MainWindow(
    Database& db,
    const QString& editaisDir,
    const QString& initialPackageCode,
    QWidget* parent)
    : QMainWindow(parent), m_db(db), m_editaisDir(editaisDir) {
    setWindowTitle(QStringLiteral("Concuser — Plataforma Local de Questões"));
    resize(1420, 880);
    setupUi();
    m_homeView->refresh(initialPackageCode);
    reloadPackages(initialPackageCode);
    reloadDisciplines();
    reloadQuestionList();
    refreshStatsBanner();
    m_stack->setCurrentWidget(m_homeView);
}

void MainWindow::setupUi() {
    m_stack = new QStackedWidget(this);
    setCentralWidget(m_stack);

    m_homeView = new HomeView(m_db, m_stack);
    m_workspacePage = new QWidget(m_stack);
    m_recallView = new ActiveRecallView(m_stack);
    m_recallReturnPage = m_homeView;
    m_stack->addWidget(m_homeView);
    m_stack->addWidget(m_workspacePage);
    m_stack->addWidget(m_recallView);

    auto* root = new QVBoxLayout(m_workspacePage);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // Top Navigation & Filter Bar
    auto* topBar = new QFrame(m_workspacePage);
    topBar->setObjectName(QStringLiteral("TopBar"));
    auto* topLayout = new QHBoxLayout(topBar);
    topLayout->setContentsMargins(12, 8, 12, 8);
    topLayout->setSpacing(8);

    m_homeBtn = new QPushButton(QStringLiteral("← Início"), topBar);
    m_homeBtn->setToolTip(QStringLiteral("Voltar à tela inicial"));

    auto* brandLabel = new QLabel(QStringLiteral("Concuser"), topBar);
    brandLabel->setObjectName(QStringLiteral("BrandLabel"));

    m_modePill = new QLabel(QStringLiteral("Modo Estudo"), topBar);
    m_modePill->setObjectName(QStringLiteral("ModePill"));

    m_packageCombo = new QComboBox(topBar);
    m_packageCombo->setMinimumWidth(190);
    m_packageCombo->setMaximumWidth(260);
    m_packageCombo->setToolTip(QStringLiteral("Filtrar questões por pacote / concurso"));

    m_disciplineCombo = new QComboBox(topBar);
    m_disciplineCombo->setMinimumWidth(165);
    m_disciplineCombo->setMaximumWidth(230);
    m_disciplineCombo->setToolTip(QStringLiteral("Filtrar questões por disciplina"));

    m_prevBtn = new QPushButton(QStringLiteral("←"), topBar);
    m_prevBtn->setToolTip(QStringLiteral("Questão anterior (Alt+←)"));
    m_prevBtn->setFixedWidth(36);

    m_questionCombo = new QComboBox(topBar);
    m_questionCombo->setMinimumWidth(190);
    m_questionCombo->setToolTip(QStringLiteral("Ir diretamente para uma questão"));

    m_nextBtn = new QPushButton(QStringLiteral("→"), topBar);
    m_nextBtn->setToolTip(QStringLiteral("Próxima questão (Alt+→)"));
    m_nextBtn->setFixedWidth(36);

    m_statsLabel = new QLabel(topBar);
    m_statsLabel->setObjectName(QStringLiteral("StatsLabel"));

    m_simuladoBtn = new QPushButton(QStringLiteral("Novo Simulado"), topBar);
    m_simuladoBtn->setObjectName(QStringLiteral("PrimaryButton"));
    m_simuladoBtn->setToolTip(QStringLiteral("Montar simulado personalizado ou automático orientado por edital"));

    m_perfBtn = new QPushButton(QStringLiteral("Desempenho"), topBar);
    m_perfBtn->setToolTip(QStringLiteral("Painel de desempenho, erros recorrentes, histórico e cobertura do edital"));

    m_packagesBtn = new QPushButton(QStringLiteral("Pacotes"), topBar);
    m_packagesBtn->setToolTip(QStringLiteral("Gerenciar pacotes de questões, importar JSON e fazer backup SQLite"));

    m_themeBtn = new QPushButton(QStringLiteral("Escuro"), topBar);
    m_themeBtn->setCheckable(true);
    m_themeBtn->setToolTip(QStringLiteral("Alternar tema claro / escuro"));
    {
        QSettings settings;
        const bool dark = settings.value(QStringLiteral("ui/darkMode"), false).toBool();
        m_themeBtn->setChecked(dark);
    }

    m_toggleScratchpadBtn = new QPushButton(QStringLiteral("Rascunho"), topBar);
    m_toggleScratchpadBtn->setCheckable(true);
    m_toggleScratchpadBtn->setChecked(true);

    topLayout->addWidget(m_homeBtn);
    topLayout->addWidget(brandLabel);
    topLayout->addWidget(m_modePill);
    topLayout->addWidget(m_packageCombo);
    topLayout->addWidget(m_disciplineCombo);
    topLayout->addWidget(m_prevBtn);
    topLayout->addWidget(m_questionCombo, 1);
    topLayout->addWidget(m_nextBtn);
    topLayout->addWidget(m_statsLabel);
    topLayout->addWidget(m_simuladoBtn);
    topLayout->addWidget(m_perfBtn);
    topLayout->addWidget(m_packagesBtn);
    topLayout->addWidget(m_themeBtn);
    topLayout->addWidget(m_toggleScratchpadBtn);
    root->addWidget(topBar);

    // Active Simulado / Exam Banner (hidden in free study mode)
    m_examBar = new QFrame(m_workspacePage);
    m_examBar->setStyleSheet(QStringLiteral(
        "QFrame { background-color: #1e293b; color: #f8fafc; border-bottom: 1px solid #0f172a; }"));
    auto* examLayout = new QHBoxLayout(m_examBar);
    examLayout->setContentsMargins(14, 7, 14, 7);
    examLayout->setSpacing(12);

    m_examInfoLabel = new QLabel(m_examBar);
    m_examInfoLabel->setStyleSheet(QStringLiteral("color: #f8fafc; font-weight: 700; font-size: 13px;"));
    m_examClockLabel = new QLabel(m_examBar);
    m_examClockLabel->setStyleSheet(QStringLiteral(
        "background: #334155; color: #fde68a; padding: 3px 10px; border-radius: 5px; font-family: monospace; font-weight: 700;"));
    m_finishExamBtn = new QPushButton(QStringLiteral("Finalizar e Corrigir Prova"), m_examBar);
    m_finishExamBtn->setStyleSheet(QStringLiteral(
        "QPushButton { background: #16a34a; color: #ffffff; border: 1px solid #15803d; padding: 5px 14px; font-weight: 700; }"
        "QPushButton:hover { background: #15803d; }"));
    m_exitExamBtn = new QPushButton(QStringLiteral("Voltar ao Estudo Livre"), m_examBar);

    examLayout->addWidget(m_examInfoLabel, 1);
    examLayout->addWidget(m_examClockLabel);
    examLayout->addWidget(m_finishExamBtn);
    examLayout->addWidget(m_exitExamBtn);
    m_examBar->setVisible(false);
    root->addWidget(m_examBar);

    // Exam clock timer
    m_examClockTimer = new QTimer(this);
    m_examClockTimer->setInterval(1000);
    connect(m_examClockTimer, &QTimer::timeout, this, &MainWindow::updateExamBanner);

    // Main Splitter: Question (Left) | Scratchpad (Right)
    m_splitter = new QSplitter(Qt::Horizontal, m_workspacePage);
    m_splitter->setChildrenCollapsible(false);

    m_questionView = new QuestionView(m_splitter);
    m_scratchpadPanel = new ScratchpadPanel(m_splitter);

    m_splitter->addWidget(m_questionView);
    m_splitter->addWidget(m_scratchpadPanel);
    m_splitter->setStretchFactor(0, 62);
    m_splitter->setStretchFactor(1, 38);
    m_splitter->setSizes({860, 520});
    root->addWidget(m_splitter, 1);

    statusBar()->showMessage(QStringLiteral("Pronto · Banco local SQLite carregado"));

    // Connections
    connect(m_packageCombo, &QComboBox::currentIndexChanged, this, [this]() {
        if (m_examModeActive || m_customSessionActive) {
            return;
        }
        m_scratchpadPanel->flushSave();
        reloadDisciplines();
        reloadQuestionList();
    });

    connect(m_disciplineCombo, &QComboBox::currentIndexChanged, this, [this]() {
        if (m_examModeActive || m_customSessionActive) {
            return;
        }
        m_scratchpadPanel->flushSave();
        reloadQuestionList();
    });

    connect(m_questionCombo, &QComboBox::activated, this, [this](int idx) {
        if (idx >= 0 && idx < m_summaries.size()) {
            loadQuestionAtIndex(idx);
        }
    });

    connect(m_prevBtn, &QPushButton::clicked, this, [this]() {
        if (m_currentIndex > 0) {
            loadQuestionAtIndex(m_currentIndex - 1);
        }
    });

    connect(m_nextBtn, &QPushButton::clicked, this, [this]() {
        if (m_currentIndex + 1 < m_summaries.size()) {
            loadQuestionAtIndex(m_currentIndex + 1);
        }
    });

    connect(m_homeBtn, &QPushButton::clicked, this, &MainWindow::goHome);
    connect(m_toggleScratchpadBtn, &QPushButton::toggled, m_scratchpadPanel, &QWidget::setVisible);
    connect(m_simuladoBtn, &QPushButton::clicked, this, [this]() { openSimuladoDialog(); });
    connect(m_perfBtn, &QPushButton::clicked, this, &MainWindow::openPerformanceDialog);
    connect(m_packagesBtn, &QPushButton::clicked, this, &MainWindow::openPackageManagerDialog);
    connect(m_themeBtn, &QPushButton::toggled, this, &MainWindow::toggleDarkMode);
    connect(m_finishExamBtn, &QPushButton::clicked, this, &MainWindow::finalizeExam);
    connect(m_exitExamBtn, &QPushButton::clicked, this, &MainWindow::exitSimuladoToFreeStudy);

    connect(m_homeView, &HomeView::startFreeStudyRequested, this, &MainWindow::openFreeStudy);
    connect(m_homeView, &HomeView::startOrgaoStudyRequested, this, &MainWindow::openOrgaoSession);
    connect(m_homeView, &HomeView::startNewSimuladoRequested, this, &MainWindow::openSimuladoDialog);
    connect(m_homeView, &HomeView::startActiveRecallRequested, this, &MainWindow::openActiveRecallForPackage);
    connect(m_homeView, &HomeView::startWrongDrillRequested, this, &MainWindow::openWrongDrill);
    connect(m_homeView, &HomeView::startBookmarksDrillRequested, this, &MainWindow::openBookmarksDrill);
    connect(m_homeView, &HomeView::openPerformanceRequested, this, &MainWindow::openPerformanceDialog);
    connect(m_homeView, &HomeView::openPackagesRequested, this, &MainWindow::openPackageManagerDialog);
    connect(m_homeView, &HomeView::darkModeToggled, this, &MainWindow::toggleDarkMode);

    connect(m_questionView, &QuestionView::answerSubmitted, this, &MainWindow::handleAnswerSubmitted);
    connect(m_questionView, &QuestionView::examSelectionChanged, this, &MainWindow::handleExamSelectionChanged);
    connect(m_questionView, &QuestionView::bookmarkToggled, this, &MainWindow::handleBookmarkToggled);
    connect(m_questionView, &QuestionView::activeRecallRequested, this, &MainWindow::openActiveRecallForQuestion);
    connect(m_scratchpadPanel, &ScratchpadPanel::saveRequested, this, &MainWindow::handleSaveScratchpad);

    connect(m_recallView, &ActiveRecallView::backRequested, this, [this]() {
        m_stack->setCurrentWidget(m_recallReturnPage ? m_recallReturnPage : static_cast<QWidget*>(m_homeView));
    });
    connect(m_recallView, &ActiveRecallView::levelCompleted, this, [this](int level, double pct) {
        if (pct >= 65.0) {
            m_sessionXp += 15 * level;
            refreshStatsBanner();
        }
    });
}

void MainWindow::reloadPackages(const QString& selectPackageCode) {
    const QString target = !selectPackageCode.isEmpty()
        ? selectPackageCode
        : m_packageCombo->currentData().toString();

    m_packageCombo->blockSignals(true);
    m_packageCombo->clear();
    m_packageCombo->addItem(QStringLiteral("Pacote: Todos"), QString());

    const auto packages = m_db.listPackages();
    for (const auto& pkg : packages) {
        m_packageCombo->addItem(
            QStringLiteral("%1 (%2)").arg(pkg.name).arg(pkg.questionCount),
            pkg.code);
    }

    int restoreIdx = target.isEmpty() ? -1 : m_packageCombo->findData(target);
    if (restoreIdx < 0 && selectPackageCode.isEmpty() && target.isEmpty() && packages.size() > 1) {
        for (int i = 0; i < packages.size(); ++i) {
            if (!packages.at(i).code.startsWith(QStringLiteral("seed_"))) {
                restoreIdx = m_packageCombo->findData(packages.at(i).code);
                break;
            }
        }
    }
    m_packageCombo->setCurrentIndex(restoreIdx >= 0 ? restoreIdx : 0);
    m_packageCombo->blockSignals(false);
}

void MainWindow::reloadDisciplines() {
    const QString prev = m_disciplineCombo->currentData().toString();
    const QString pkgFilter = m_packageCombo->currentData().toString();
    m_disciplineCombo->blockSignals(true);
    m_disciplineCombo->clear();
    m_disciplineCombo->addItem(QStringLiteral("Disciplina: Todas"), QString());

    const auto disciplines = m_db.listDisciplinesWithCounts(pkgFilter);
    for (const auto& [name, count] : disciplines) {
        m_disciplineCombo->addItem(QStringLiteral("%1 (%2)").arg(name).arg(count), name);
    }

    const int restoreIdx = prev.isEmpty() ? 0 : m_disciplineCombo->findData(prev);
    m_disciplineCombo->setCurrentIndex(restoreIdx >= 0 ? restoreIdx : 0);
    m_disciplineCombo->blockSignals(false);
}

void MainWindow::reloadQuestionList(int64_t preserveQuestionId) {
    const QString disciplineFilter = m_disciplineCombo->currentData().toString();
    const QString packageFilter = m_packageCombo->currentData().toString();
    m_summaries = m_db.listQuestionSummaries(disciplineFilter, packageFilter);

    refreshQuestionSelectorLabels();

    if (m_summaries.isEmpty()) {
        m_currentIndex = -1;
        m_prevBtn->setEnabled(false);
        m_nextBtn->setEnabled(false);
        statusBar()->showMessage(QStringLiteral("Nenhuma questão encontrada para o filtro selecionado."));
        return;
    }

    int targetIdx = 0;
    if (preserveQuestionId > 0) {
        for (int i = 0; i < m_summaries.size(); ++i) {
            if (m_summaries.at(i).id == preserveQuestionId) {
                targetIdx = i;
                break;
            }
        }
    }

    loadQuestionAtIndex(targetIdx);
}

void MainWindow::refreshQuestionSelectorLabels() {
    m_questionCombo->blockSignals(true);
    m_questionCombo->clear();

    for (int i = 0; i < m_summaries.size(); ++i) {
        const QuestionSummary& s = m_summaries.at(i);
        QString statusIcon = QStringLiteral("○");
        if (m_examModeActive) {
            if (m_examAnswers.contains(s.id)) {
                statusIcon = QStringLiteral("[%1]").arg(m_examAnswers.value(s.id).label);
            }
        } else if (s.hasAttempts) {
            statusIcon = s.lastAttemptCorrect ? QStringLiteral("✓") : QStringLiteral("✗");
        }
        const QString noteIcon = s.hasScratchpad ? QStringLiteral(" ✎") : QString();
        const QString starIcon = s.isBookmarked ? QStringLiteral(" ★") : QString();
        const QString label = QStringLiteral("%1 Q%2 · %3%4%5")
                                  .arg(statusIcon)
                                  .arg(i + 1)
                                  .arg(s.primaryDiscipline, noteIcon, starIcon);
        m_questionCombo->addItem(label, static_cast<qlonglong>(s.id));
    }

    if (m_currentIndex >= 0 && m_currentIndex < m_questionCombo->count()) {
        m_questionCombo->setCurrentIndex(m_currentIndex);
    }
    m_questionCombo->blockSignals(false);
}

void MainWindow::loadQuestionAtIndex(int index) {
    if (index < 0 || index >= m_summaries.size()) {
        return;
    }

    // Track elapsed seconds on previous exam question before switching
    if (m_examModeActive && m_currentIndex >= 0 && m_currentIndex < m_summaries.size() && m_questionTimer.isValid()) {
        const int64_t prevId = m_summaries.at(m_currentIndex).id;
        if (m_examAnswers.contains(prevId)) {
            m_examAnswers[prevId].elapsedSeconds += static_cast<int>(m_questionTimer.elapsed() / 1000);
        }
    }

    m_scratchpadPanel->flushSave();
    m_currentIndex = index;

    const QuestionSummary& summary = m_summaries.at(index);
    const std::optional<Question> question = m_db.getQuestionById(summary.id);
    if (!question.has_value()) {
        statusBar()->showMessage(QStringLiteral("Erro ao carregar a questão #%1.").arg(summary.id));
        return;
    }

    const bool bookmarked = m_db.isBookmarked(summary.id);
    if (m_examModeActive) {
        const int64_t draftAltId = m_examAnswers.contains(summary.id)
            ? m_examAnswers.value(summary.id).alternativeId
            : 0;
        m_questionView->setQuestion(
            *question,
            index + 1,
            m_summaries.size(),
            std::nullopt,
            0,
            QuestionView::Mode::Exam,
            draftAltId,
            bookmarked);
    } else {
        const std::optional<AttemptRecord> latest = m_db.getLatestAttempt(summary.id);
        m_questionView->setQuestion(
            *question,
            index + 1,
            m_summaries.size(),
            latest,
            summary.attemptCount,
            QuestionView::Mode::Study,
            0,
            bookmarked);
    }

    const ScratchpadData pad = m_db.loadScratchpad(summary.id);
    m_scratchpadPanel->loadScratchpad(pad);

    m_questionCombo->blockSignals(true);
    m_questionCombo->setCurrentIndex(index);
    m_questionCombo->blockSignals(false);

    m_prevBtn->setEnabled(index > 0);
    m_nextBtn->setEnabled(index + 1 < m_summaries.size());
    m_questionTimer.restart();
}

void MainWindow::refreshStatsBanner() {
    const StudyStats stats = m_db.getStudyStats();
    const GamificationStats gs = m_db.getGamificationStats(20);
    const QString comboText = m_sessionStreak >= 2
        ? QStringLiteral(" · 🔥 %1x").arg(m_sessionStreak)
        : QString();
    m_statsLabel->setText(
        QStringLiteral("Nv.%1 · %2/%3 (%4%)%5")
            .arg(gs.level)
            .arg(stats.answeredDistinctQuestions)
            .arg(stats.totalQuestions)
            .arg(QString::number(stats.accuracyPercent(), 'f', 0))
            .arg(comboText));
    m_statsLabel->setToolTip(
        QStringLiteral("Nível %1 (%2) · %3 XP\nQuestões resolvidas: %4/%5\nTentativas: %6 (%7 acertos, %8 erros · %9%)\nXP nesta sessão: +%10")
            .arg(gs.level)
            .arg(gs.levelTitle)
            .arg(gs.totalXp)
            .arg(stats.answeredDistinctQuestions)
            .arg(stats.totalQuestions)
            .arg(stats.totalAttempts)
            .arg(stats.correctAttempts)
            .arg(stats.wrongAttempts)
            .arg(QString::number(stats.accuracyPercent(), 'f', 1))
            .arg(m_sessionXp));
}

void MainWindow::handleAnswerSubmitted(int64_t questionId, int64_t altId, const QString& label, bool isCorrect) {
    const int elapsedSec = m_questionTimer.isValid()
        ? static_cast<int>(m_questionTimer.elapsed() / 1000)
        : 0;

    QString err;
    if (!m_db.recordAttempt(questionId, altId, label, isCorrect, QStringLiteral("study"), elapsedSec, &err)) {
        QMessageBox::warning(this, QStringLiteral("Erro ao salvar tentativa"), err);
        return;
    }

    if (m_currentIndex >= 0 && m_currentIndex < m_summaries.size()
        && m_summaries.at(m_currentIndex).id == questionId) {
        m_summaries[m_currentIndex].hasAttempts = true;
        m_summaries[m_currentIndex].attemptCount++;
        m_summaries[m_currentIndex].lastAttemptCorrect = isCorrect;
        refreshQuestionSelectorLabels();
    }

    if (isCorrect) {
        m_sessionStreak++;
        m_sessionXp += 30;
    } else {
        m_sessionStreak = 0;
        m_sessionXp += 10;
    }

    refreshStatsBanner();
    statusBar()->showMessage(
        isCorrect
            ? QStringLiteral("✓ Acertou (%1) em %2s · +30 XP%3")
                  .arg(label)
                  .arg(elapsedSec)
                  .arg(m_sessionStreak >= 2 ? QStringLiteral(" · 🔥 Combo %1x!").arg(m_sessionStreak) : QString())
            : QStringLiteral("✗ Errou (%1) em %2s · +10 XP — confira o diagnóstico abaixo").arg(label).arg(elapsedSec),
        5000);
}

void MainWindow::handleExamSelectionChanged(int64_t questionId, int64_t altId, const QString& label) {
    ExamDraftAnswer draft = m_examAnswers.value(questionId);
    draft.alternativeId = altId;
    draft.label = label;
    if (m_questionTimer.isValid()) {
        draft.elapsedSeconds += static_cast<int>(m_questionTimer.elapsed() / 1000);
        m_questionTimer.restart();
    }
    m_examAnswers.insert(questionId, draft);
    refreshQuestionSelectorLabels();
    updateExamBanner();
}

void MainWindow::handleSaveScratchpad(const ScratchpadData& data) {
    QString err;
    if (!m_db.saveScratchpad(data, &err)) {
        statusBar()->showMessage(QStringLiteral("Erro ao salvar rascunho: %1").arg(err), 5000);
        return;
    }

    const bool hasContent = !data.typedNotes.trimmed().isEmpty()
        || (!data.strokesJson.isEmpty() && data.strokesJson != QStringLiteral("[]"));

    if (m_currentIndex >= 0 && m_currentIndex < m_summaries.size()
        && m_summaries.at(m_currentIndex).id == data.questionId
        && m_summaries.at(m_currentIndex).hasScratchpad != hasContent) {
        m_summaries[m_currentIndex].hasScratchpad = hasContent;
        refreshQuestionSelectorLabels();
    }
}

void MainWindow::openSimuladoDialog(const QString& overridePkgCode) {
    if (m_examModeActive) {
        const auto ans = QMessageBox::question(
            this,
            QStringLiteral("Prova em andamento"),
            QStringLiteral("Há um simulado em Modo Prova em andamento. Deseja descartar o simulado atual e iniciar outro?"));
        if (ans != QMessageBox::Yes) {
            return;
        }
    }

    m_scratchpadPanel->flushSave();
    const QString defaultPkg = !overridePkgCode.isEmpty()
        ? overridePkgCode
        : m_packageCombo->currentData().toString();
    SimuladoDialog dlg(m_db, m_editaisDir, defaultPkg, this);
    if (dlg.exec() != QDialog::Accepted) {
        return;
    }

    const SimuladoLaunchConfig cfg = dlg.resultConfig();
    if (cfg.questions.isEmpty()) {
        return;
    }

    m_stack->setCurrentWidget(m_workspacePage);
    if (cfg.examMode) {
        startExamMode(cfg.title, cfg.configJson, cfg.questions);
    } else {
        startCustomStudySession(cfg.title, cfg.questions);
    }
}

void MainWindow::startExamMode(
    const QString& title,
    const QString& configJson,
    const QVector<QuestionSummary>& questions) {
    m_scratchpadPanel->flushSave();
    m_examModeActive = true;
    m_customSessionActive = true;
    m_activeSessionTitle = title;
    m_activeSessionConfigJson = configJson;
    m_examAnswers.clear();
    m_summaries = questions;
    m_currentIndex = -1;

    m_packageCombo->setEnabled(false);
    m_disciplineCombo->setEnabled(false);

    m_modePill->setText(QStringLiteral("Modo Prova"));
    m_modePill->setStyleSheet(QStringLiteral(
        "background-color: #fef3c7; color: #92400e; padding: 3px 9px; border-radius: 10px; font-size: 12px; font-weight: 700;"));

    m_finishExamBtn->setVisible(true);
    m_examClockLabel->setVisible(true);
    m_examBar->setVisible(true);
    m_examTotalTimer.restart();
    m_examClockTimer->start();

    refreshQuestionSelectorLabels();
    updateExamBanner();
    loadQuestionAtIndex(0);
    statusBar()->showMessage(QStringLiteral("Modo Prova iniciado — correção somente ao clicar em Finalizar e Corrigir Prova."));
}

void MainWindow::startCustomStudySession(const QString& title, const QVector<QuestionSummary>& questions) {
    m_scratchpadPanel->flushSave();
    m_examModeActive = false;
    m_customSessionActive = true;
    m_activeSessionTitle = title;
    m_examClockTimer->stop();
    m_summaries = questions;
    m_currentIndex = -1;

    m_packageCombo->setEnabled(false);
    m_disciplineCombo->setEnabled(false);

    m_modePill->setText(QStringLiteral("Simulado Estudo"));
    m_modePill->setStyleSheet(QStringLiteral(
        "background-color: #dbeafe; color: #1e40af; padding: 3px 9px; border-radius: 10px; font-size: 12px; font-weight: 700;"));

    m_examInfoLabel->setText(QStringLiteral("Caderno em Modo Estudo: %1 (%2 questões)").arg(title).arg(questions.size()));
    m_finishExamBtn->setVisible(false);
    m_examClockLabel->setVisible(false);
    m_examBar->setVisible(true);

    refreshQuestionSelectorLabels();
    loadQuestionAtIndex(0);
}

void MainWindow::updateExamBanner() {
    if (!m_examModeActive) {
        return;
    }
    const int answered = m_examAnswers.size();
    const int total = m_summaries.size();
    m_examInfoLabel->setText(
        QStringLiteral("%1  ·  Respondidas: %2 / %3")
            .arg(m_activeSessionTitle)
            .arg(answered)
            .arg(total));

    const int secs = m_examTotalTimer.isValid() ? static_cast<int>(m_examTotalTimer.elapsed() / 1000) : 0;
    const int h = secs / 3600;
    const int m = (secs % 3600) / 60;
    const int s = secs % 60;
    m_examClockLabel->setText(
        QStringLiteral("⏱ %1:%2:%3")
            .arg(h, 2, 10, QLatin1Char('0'))
            .arg(m, 2, 10, QLatin1Char('0'))
            .arg(s, 2, 10, QLatin1Char('0')));
}

void MainWindow::finalizeExam() {
    if (!m_examModeActive) {
        return;
    }

    const int unanswered = m_summaries.size() - m_examAnswers.size();
    if (unanswered > 0) {
        const auto confirm = QMessageBox::question(
            this,
            QStringLiteral("Finalizar Simulado"),
            QStringLiteral("Você ainda tem %1 questão(ões) sem resposta marcada.\nDeseja finalizar e corrigir a prova agora?")
                .arg(unanswered));
        if (confirm != QMessageBox::Yes) {
            return;
        }
    }

    // Flush elapsed time on current question
    if (m_currentIndex >= 0 && m_currentIndex < m_summaries.size() && m_questionTimer.isValid()) {
        const int64_t curId = m_summaries.at(m_currentIndex).id;
        if (m_examAnswers.contains(curId)) {
            m_examAnswers[curId].elapsedSeconds += static_cast<int>(m_questionTimer.elapsed() / 1000);
        }
    }

    m_scratchpadPanel->flushSave();
    m_examClockTimer->stop();
    const int totalElapsedSec = m_examTotalTimer.isValid() ? static_cast<int>(m_examTotalTimer.elapsed() / 1000) : 0;

    QString err;
    const int64_t sessionId = m_db.createExamSession(
        m_activeSessionTitle,
        QStringLiteral("exam"),
        m_activeSessionConfigJson,
        &err);

    int correct = 0;
    int wrong = 0;
    int answered = 0;

    for (auto& summary : m_summaries) {
        if (!m_examAnswers.contains(summary.id)) {
            continue;
        }
        const ExamDraftAnswer& draft = m_examAnswers.value(summary.id);
        const auto qOpt = m_db.getQuestionById(summary.id);
        if (!qOpt.has_value()) {
            continue;
        }
        const Alternative* chosen = qOpt->findAlternativeById(draft.alternativeId);
        const bool isCorrect = (chosen != nullptr && chosen->isCorrect);
        m_db.recordAttempt(
            summary.id,
            draft.alternativeId,
            draft.label,
            isCorrect,
            QStringLiteral("exam"),
            draft.elapsedSeconds,
            &err,
            sessionId);

        summary.hasAttempts = true;
        summary.attemptCount++;
        summary.lastAttemptCorrect = isCorrect;
        answered++;
        if (isCorrect) {
            correct++;
        } else {
            wrong++;
        }
    }

    if (sessionId > 0) {
        m_db.finishExamSession(sessionId);
    }

    m_examModeActive = false;
    m_examAnswers.clear();

    m_modePill->setText(QStringLiteral("Revisão Pós-Prova"));
    m_modePill->setStyleSheet(QStringLiteral(
        "background-color: #dcfce7; color: #166534; padding: 3px 9px; border-radius: 10px; font-size: 12px; font-weight: 700;"));
    m_finishExamBtn->setVisible(false);
    m_examClockLabel->setVisible(false);
    m_examInfoLabel->setText(
        QStringLiteral("Revisão Pós-Prova: %1  ·  Resultado: %2/%3 acertos (%4%)")
            .arg(m_activeSessionTitle)
            .arg(correct)
            .arg(answered)
            .arg(answered > 0 ? QString::number((correct * 100.0) / answered, 'f', 1) : QStringLiteral("0.0")));

    refreshStatsBanner();
    refreshQuestionSelectorLabels();
    loadQuestionAtIndex(0);

    const double pct = answered > 0 ? (correct * 100.0) / answered : 0.0;
    QMessageBox::information(
        this,
        QStringLiteral("Resultado do Simulado"),
        QStringLiteral(
            "%1\n\n"
            "Respondidas: %2 de %3\n"
            "Acertos: %4\n"
            "Erros: %5\n"
            "Aproveitamento: %6%\n"
            "Tempo total: %7 min %8 seg\n\n"
            "Agora você está no modo Revisão Pós-Prova: navegue pelas questões para conferir o diagnóstico completo por alternativa.")
            .arg(m_activeSessionTitle)
            .arg(answered)
            .arg(m_summaries.size())
            .arg(correct)
            .arg(wrong)
            .arg(QString::number(pct, 'f', 1))
            .arg(totalElapsedSec / 60)
            .arg(totalElapsedSec % 60));
}

void MainWindow::exitSimuladoToFreeStudy() {
    if (m_examModeActive) {
        const auto confirm = QMessageBox::question(
            this,
            QStringLiteral("Sair do Modo Prova"),
            QStringLiteral("A prova ainda não foi corrigida. Deseja sair sem registrar as respostas marcadas?"));
        if (confirm != QMessageBox::Yes) {
            return;
        }
    }

    m_scratchpadPanel->flushSave();
    m_examClockTimer->stop();
    m_examModeActive = false;
    m_customSessionActive = false;
    m_examAnswers.clear();
    m_examBar->setVisible(false);

    m_packageCombo->setEnabled(true);
    m_disciplineCombo->setEnabled(true);
    m_modePill->setText(QStringLiteral("Modo Estudo"));
    m_modePill->setStyleSheet(QStringLiteral(
        "background-color: #dbeafe; color: #1e40af; padding: 3px 9px; border-radius: 10px; font-size: 12px; font-weight: 700;"));

    reloadQuestionList();
    refreshStatsBanner();
}

void MainWindow::openPerformanceDialog() {
    m_scratchpadPanel->flushSave();
    PerformanceDialog dlg(m_db, m_editaisDir, this);
    if (dlg.exec() == QDialog::Accepted && dlg.drillWrongRequested()) {
        const auto wrongQs = dlg.wrongQuestionsForDrill();
        if (!wrongQs.isEmpty()) {
            m_stack->setCurrentWidget(m_workspacePage);
            startCustomStudySession(QStringLiteral("Revisão de Questões Erradas"), wrongQs);
        }
    }
}

void MainWindow::goHome() {
    if (m_examModeActive) {
        const auto confirm = QMessageBox::question(
            this,
            QStringLiteral("Sair do Modo Prova"),
            QStringLiteral("A prova ainda não foi corrigida. Deseja voltar à Tela Inicial sem registrar as respostas marcadas?"));
        if (confirm != QMessageBox::Yes) {
            return;
        }
        m_examClockTimer->stop();
        m_examModeActive = false;
        m_customSessionActive = false;
        m_examAnswers.clear();
        m_examBar->setVisible(false);
        m_packageCombo->setEnabled(true);
        m_disciplineCombo->setEnabled(true);
    } else if (m_customSessionActive) {
        m_customSessionActive = false;
        m_examBar->setVisible(false);
        m_packageCombo->setEnabled(true);
        m_disciplineCombo->setEnabled(true);
    }

    m_scratchpadPanel->flushSave();
    m_homeView->refresh(m_packageCombo->currentData().toString());
    m_stack->setCurrentWidget(m_homeView);
}

void MainWindow::openFreeStudy(const QString& packageCode, const QString& discipline) {
    m_scratchpadPanel->flushSave();
    m_examModeActive = false;
    m_customSessionActive = false;
    m_examBar->setVisible(false);
    m_packageCombo->setEnabled(true);
    m_disciplineCombo->setEnabled(true);
    m_modePill->setText(QStringLiteral("Modo Estudo"));
    m_modePill->setStyleSheet(QStringLiteral(
        "background-color: #dbeafe; color: #1e40af; padding: 3px 9px; border-radius: 10px; font-size: 12px; font-weight: 700;"));

    m_packageCombo->blockSignals(true);
    const int pkgIdx = m_packageCombo->findData(packageCode);
    m_packageCombo->setCurrentIndex(pkgIdx >= 0 ? pkgIdx : 0);
    m_packageCombo->blockSignals(false);

    reloadDisciplines();
    m_disciplineCombo->blockSignals(true);
    const int discIdx = discipline.isEmpty() ? 0 : m_disciplineCombo->findData(discipline);
    m_disciplineCombo->setCurrentIndex(discIdx >= 0 ? discIdx : 0);
    m_disciplineCombo->blockSignals(false);

    reloadQuestionList();
    refreshStatsBanner();
    m_stack->setCurrentWidget(m_workspacePage);
}

void MainWindow::openOrgaoSession(const QString& packageCode, const QString& orgao, bool examMode) {
    ExamFilter f;
    f.packageCode = packageCode;
    f.orgao = orgao;
    f.limit = 0;
    f.shuffle = examMode;
    const auto qs = m_db.queryFilteredQuestions(f);
    if (qs.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("Prova"), QStringLiteral("Nenhuma questão encontrada para %1.").arg(orgao));
        return;
    }

    m_stack->setCurrentWidget(m_workspacePage);
    if (examMode) {
        startExamMode(QStringLiteral("Prova %1 (%2q)").arg(orgao).arg(qs.size()), QStringLiteral("{}"), qs);
    } else {
        startCustomStudySession(QStringLiteral("Questões %1 (%2q)").arg(orgao).arg(qs.size()), qs);
    }
}

void MainWindow::openWrongDrill() {
    const auto wrongQs = m_db.listWrongQuestionSummaries();
    if (wrongQs.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("Treinar Erradas"), QStringLiteral("Você não tem questões erradas pendentes!"));
        return;
    }
    m_stack->setCurrentWidget(m_workspacePage);
    startCustomStudySession(QStringLiteral("Treino de Erradas (%1q)").arg(wrongQs.size()), wrongQs);
}

void MainWindow::openBookmarksDrill() {
    ExamFilter f;
    f.onlyBookmarked = true;
    f.limit = 0;
    f.shuffle = false;
    const auto qs = m_db.queryFilteredQuestions(f);
    if (qs.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("Favoritas"), QStringLiteral("Nenhuma questão marcada como favorita (★)."));
        return;
    }
    m_stack->setCurrentWidget(m_workspacePage);
    startCustomStudySession(QStringLiteral("Revisão de Favoritas ★ (%1q)").arg(qs.size()), qs);
}

void MainWindow::openActiveRecallForPackage(const QString& packageCode) {
    ExamFilter f;
    f.packageCode = packageCode;
    f.limit = 30;
    f.shuffle = true;
    const auto summaries = m_db.queryFilteredQuestions(f);
    QVector<Question> fullQuestions;
    fullQuestions.reserve(summaries.size());
    for (const auto& s : summaries) {
        if (auto q = m_db.getQuestionById(s.id)) {
            fullQuestions.append(*q);
        }
    }
    if (fullQuestions.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("Recordação Ativa"), QStringLiteral("Nenhuma questão disponível."));
        return;
    }
    m_recallReturnPage = m_homeView;
    m_recallView->setQuestionList(fullQuestions, 0);
    m_stack->setCurrentWidget(m_recallView);
}

void MainWindow::openActiveRecallForQuestion(const Question& question) {
    QVector<Question> list;
    int startIdx = 0;
    for (int i = 0; i < m_summaries.size(); ++i) {
        if (m_summaries.at(i).id == question.id) {
            startIdx = list.size();
            list.append(question);
        } else if (list.size() < 25) {
            if (auto q = m_db.getQuestionById(m_summaries.at(i).id)) {
                list.append(*q);
            }
        }
    }
    if (list.isEmpty()) {
        list.append(question);
        startIdx = 0;
    }
    m_recallReturnPage = m_workspacePage;
    m_recallView->setQuestionList(list, startIdx);
    m_stack->setCurrentWidget(m_recallView);
}

void MainWindow::handleBookmarkToggled(int64_t questionId, bool bookmarked) {
    QString err;
    if (!m_db.setBookmarked(questionId, bookmarked, &err)) {
        statusBar()->showMessage(QStringLiteral("Erro ao salvar favorita: %1").arg(err), 4000);
        return;
    }
    if (m_currentIndex >= 0 && m_currentIndex < m_summaries.size()
        && m_summaries.at(m_currentIndex).id == questionId) {
        m_summaries[m_currentIndex].isBookmarked = bookmarked;
        refreshQuestionSelectorLabels();
    }
}

void MainWindow::toggleDarkMode(bool enabled) {
    QSettings settings;
    settings.setValue(QStringLiteral("ui/darkMode"), enabled);
    qApp->setStyleSheet(appStylesheet(enabled));
    m_themeBtn->blockSignals(true);
    m_themeBtn->setChecked(enabled);
    m_themeBtn->blockSignals(false);
    m_homeView->setDarkToggleChecked(enabled);
}

void MainWindow::openPackageManagerDialog() {
    m_scratchpadPanel->flushSave();
    const int64_t currentId = (m_currentIndex >= 0 && m_currentIndex < m_summaries.size())
        ? m_summaries.at(m_currentIndex).id
        : 0;

    PackageManagerDialog dlg(m_db, this);
    dlg.exec();

    if (dlg.packagesChanged()) {
        if (!m_examModeActive && !m_customSessionActive) {
            reloadPackages(dlg.lastImportedCode());
            reloadDisciplines();
            reloadQuestionList(currentId);
        }
        refreshStatsBanner();
        m_homeView->refresh(dlg.lastImportedCode());
    }
}

void MainWindow::closeEvent(QCloseEvent* event) {
    m_scratchpadPanel->flushSave();
    QMainWindow::closeEvent(event);
}

void MainWindow::keyPressEvent(QKeyEvent* event) {
    if (qobject_cast<QPlainTextEdit*>(focusWidget()) != nullptr) {
        QMainWindow::keyPressEvent(event);
        return;
    }

    if (event->modifiers() == Qt::NoModifier) {
        const QString text = event->text().trimmed().toUpper();
        if (text == QStringLiteral("A") || text == QStringLiteral("B")
            || text == QStringLiteral("C") || text == QStringLiteral("D")
            || text == QStringLiteral("E") || text == QStringLiteral("1")
            || text == QStringLiteral("2") || text == QStringLiteral("3")
            || text == QStringLiteral("4") || text == QStringLiteral("5")) {
            m_questionView->selectAlternativeByShortcut(text);
            event->accept();
            return;
        }
        if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
            m_questionView->triggerSubmit();
            event->accept();
            return;
        }
    } else if (event->modifiers() == Qt::AltModifier) {
        if (event->key() == Qt::Key_Left && m_currentIndex > 0) {
            loadQuestionAtIndex(m_currentIndex - 1);
            event->accept();
            return;
        }
        if (event->key() == Qt::Key_Right && m_currentIndex + 1 < m_summaries.size()) {
            loadQuestionAtIndex(m_currentIndex + 1);
            event->accept();
            return;
        }
    }

    QMainWindow::keyPressEvent(event);
}

} // namespace concuser
