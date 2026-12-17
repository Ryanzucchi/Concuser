#include "ui/QuestionView.h"

#include <QFileInfo>
#include <QHBoxLayout>
#include <QMouseEvent>
#include <QPixmap>
#include <QScrollBar>

namespace concuser {

namespace {

QString difficultyDisplay(const QString& diff) {
    if (diff == QStringLiteral("facil")) {
        return QStringLiteral("Fácil");
    }
    if (diff == QStringLiteral("dificil")) {
        return QStringLiteral("Difícil");
    }
    return QStringLiteral("Média");
}

QString formatDisplay(const QString& fmt) {
    if (fmt == QStringLiteral("true_false")) {
        return QStringLiteral("Certo / Errado");
    }
    if (fmt == QStringLiteral("essay")) {
        return QStringLiteral("Discursiva");
    }
    return QStringLiteral("Múltipla Escolha");
}

QString chipHtml(const QString& text, const QString& bg, const QString& fg) {
    return QStringLiteral(
        "<span style=\"background-color:%1; color:%2; padding:2px 8px; "
        "border-radius:4px; font-size:12px; font-weight:600;\">&nbsp;%3&nbsp;</span> ")
        .arg(bg, fg, text.toHtmlEscaped());
}

} // namespace

// ---------------- AlternativeCard ----------------

AlternativeCard::AlternativeCard(const Alternative& alt, QWidget* parent)
    : QFrame(parent), m_alt(alt) {
    setObjectName(QStringLiteral("AlternativeCard"));
    setCursor(Qt::PointingHandCursor);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Minimum);

    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(12, 10, 14, 10);
    layout->setSpacing(12);

    m_badgeLabel = new QLabel(alt.label, this);
    m_badgeLabel->setAlignment(Qt::AlignCenter);
    m_badgeLabel->setFixedSize(30, 30);

    m_textLabel = new QLabel(this);
    m_textLabel->setTextFormat(Qt::RichText);
    m_textLabel->setWordWrap(true);
    m_textLabel->setTextInteractionFlags(Qt::NoTextInteraction);
    m_textLabel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Minimum);
    m_textLabel->setText(alt.contentHtml);

    layout->addWidget(m_badgeLabel, 0, Qt::AlignTop);
    layout->addWidget(m_textLabel, 1, Qt::AlignVCenter);

    refreshStyle();
}

void AlternativeCard::setVisualState(VisualState state) {
    m_state = state;
    refreshStyle();
}

void AlternativeCard::setEliminated(bool eliminated) {
    m_eliminated = eliminated;
    refreshStyle();
}

void AlternativeCard::setInteractive(bool interactive) {
    m_interactive = interactive;
    setCursor(interactive ? Qt::PointingHandCursor : Qt::ArrowCursor);
}

void AlternativeCard::mousePressEvent(QMouseEvent* event) {
    if (!m_interactive) {
        QFrame::mousePressEvent(event);
        return;
    }
    if (event->button() == Qt::LeftButton) {
        if (m_eliminated) {
            m_eliminated = false;
            refreshStyle();
        }
        emit clicked(m_alt.id);
        event->accept();
    } else if (event->button() == Qt::RightButton) {
        m_eliminated = !m_eliminated;
        refreshStyle();
        event->accept();
    } else {
        QFrame::mousePressEvent(event);
    }
}

void AlternativeCard::refreshStyle() {
    QString cardBg = QStringLiteral("#ffffff");
    QString cardBorder = QStringLiteral("#d8dee9");
    QString badgeBg = QStringLiteral("#eef2f6");
    QString badgeFg = QStringLiteral("#334155");
    QString textColor = QStringLiteral("#1e293b");

    switch (m_state) {
    case VisualState::Normal:
        break;
    case VisualState::Selected:
        cardBg = QStringLiteral("#eff6ff");
        cardBorder = QStringLiteral("#2563eb");
        badgeBg = QStringLiteral("#2563eb");
        badgeFg = QStringLiteral("#ffffff");
        break;
    case VisualState::Correct:
        cardBg = QStringLiteral("#ecfdf5");
        cardBorder = QStringLiteral("#16a34a");
        badgeBg = QStringLiteral("#16a34a");
        badgeFg = QStringLiteral("#ffffff");
        break;
    case VisualState::Wrong:
        cardBg = QStringLiteral("#fef2f2");
        cardBorder = QStringLiteral("#dc2626");
        badgeBg = QStringLiteral("#dc2626");
        badgeFg = QStringLiteral("#ffffff");
        break;
    case VisualState::CorrectHighlight:
        cardBg = QStringLiteral("#f0fdf4");
        cardBorder = QStringLiteral("#22c55e");
        badgeBg = QStringLiteral("#16a34a");
        badgeFg = QStringLiteral("#ffffff");
        break;
    }

    if (m_eliminated && m_state == VisualState::Normal) {
        cardBg = QStringLiteral("#f8fafc");
        textColor = QStringLiteral("#94a3b8");
        badgeFg = QStringLiteral("#94a3b8");
    }

    setStyleSheet(QStringLiteral(
        "QFrame#AlternativeCard {"
        "  background-color: %1;"
        "  border: 2px solid %2;"
        "  border-radius: 8px;"
        "}")
                      .arg(cardBg, cardBorder));

    m_badgeLabel->setStyleSheet(QStringLiteral(
        "QLabel {"
        "  background-color: %1;"
        "  color: %2;"
        "  border-radius: 15px;"
        "  font-weight: 700;"
        "  font-size: 13px;"
        "}")
                                    .arg(badgeBg, badgeFg));

    const QString strikeCss = (m_eliminated && m_state == VisualState::Normal)
        ? QStringLiteral("text-decoration: line-through;")
        : QString();

    m_textLabel->setStyleSheet(QStringLiteral(
        "QLabel { color: %1; font-size: 14px; line-height: 1.4; %2 background: transparent; }")
                                   .arg(textColor, strikeCss));
}

// ---------------- QuestionView ----------------

QuestionView::QuestionView(QWidget* parent)
    : QWidget(parent) {
    auto* outerLayout = new QVBoxLayout(this);
    outerLayout->setContentsMargins(0, 0, 0, 0);

    m_scrollArea = new QScrollArea(this);
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setFrameShape(QFrame::NoFrame);
    outerLayout->addWidget(m_scrollArea);

    auto* content = new QWidget(m_scrollArea);
    content->setObjectName(QStringLiteral("QuestionContent"));
    m_scrollArea->setWidget(content);

    auto* root = new QVBoxLayout(content);
    root->setContentsMargins(20, 16, 20, 24);
    root->setSpacing(14);

    // Header row: Position + Source + Status badge
    auto* headerRow = new QHBoxLayout();
    headerRow->setSpacing(10);

    m_positionLabel = new QLabel(QStringLiteral("Questão"), content);
    m_positionLabel->setObjectName(QStringLiteral("QuestionPositionLabel"));

    m_sourceLabel = new QLabel(content);
    m_sourceLabel->setObjectName(QStringLiteral("SourceReferenceLabel"));
    m_sourceLabel->setWordWrap(true);

    m_statusBadge = new QLabel(QStringLiteral("Não respondida"), content);
    m_statusBadge->setObjectName(QStringLiteral("StatusBadge"));

    headerRow->addWidget(m_positionLabel);
    headerRow->addWidget(m_sourceLabel, 1);
    headerRow->addWidget(m_statusBadge);
    root->addLayout(headerRow);

    // Taxonomy chips
    m_tagsLabel = new QLabel(content);
    m_tagsLabel->setTextFormat(Qt::RichText);
    m_tagsLabel->setWordWrap(true);
    m_tagsLabel->setStyleSheet(QStringLiteral("QLabel { line-height: 1.8; }"));
    root->addWidget(m_tagsLabel);

    // Support text / table card
    m_supportCard = new QFrame(content);
    m_supportCard->setObjectName(QStringLiteral("SupportCard"));
    auto* supportLayout = new QVBoxLayout(m_supportCard);
    supportLayout->setContentsMargins(14, 10, 14, 12);
    supportLayout->setSpacing(8);

    auto* supportHeader = new QHBoxLayout();
    auto* supportTitle = new QLabel(QStringLiteral("Texto / Tabela de Apoio"), m_supportCard);
    supportTitle->setObjectName(QStringLiteral("SectionSubTitle"));
    m_supportToggleBtn = new QPushButton(QStringLiteral("Ocultar"), m_supportCard);
    m_supportToggleBtn->setFlat(true);
    supportHeader->addWidget(supportTitle);
    supportHeader->addStretch();
    supportHeader->addWidget(m_supportToggleBtn);
    supportLayout->addLayout(supportHeader);

    m_supportContentLabel = new QLabel(m_supportCard);
    m_supportContentLabel->setTextFormat(Qt::RichText);
    m_supportContentLabel->setWordWrap(true);
    m_supportContentLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_supportContentLabel->setStyleSheet(QStringLiteral("QLabel { font-size: 13.5px; color: #334155; }"));
    supportLayout->addWidget(m_supportContentLabel);
    m_supportCard->setVisible(false);
    root->addWidget(m_supportCard);

    connect(m_supportToggleBtn, &QPushButton::clicked, this, [this]() {
        const bool nextVisible = !m_supportContentLabel->isVisible();
        m_supportContentLabel->setVisible(nextVisible);
        m_supportToggleBtn->setText(nextVisible ? QStringLiteral("Ocultar") : QStringLiteral("Mostrar"));
    });

    // Statement
    auto* statementFrame = new QFrame(content);
    statementFrame->setObjectName(QStringLiteral("StatementCard"));
    auto* stmtLayout = new QVBoxLayout(statementFrame);
    stmtLayout->setContentsMargins(16, 14, 16, 14);
    stmtLayout->setSpacing(10);

    m_statementLabel = new QLabel(statementFrame);
    m_statementLabel->setTextFormat(Qt::RichText);
    m_statementLabel->setWordWrap(true);
    m_statementLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_statementLabel->setStyleSheet(QStringLiteral("QLabel { font-size: 15px; color: #0f172a; line-height: 1.5; }"));
    stmtLayout->addWidget(m_statementLabel);

    m_mediaLabel = new QLabel(statementFrame);
    m_mediaLabel->setAlignment(Qt::AlignCenter);
    m_mediaLabel->setVisible(false);
    stmtLayout->addWidget(m_mediaLabel);

    root->addWidget(statementFrame);

    // Alternatives list
    m_alternativesContainer = new QWidget(content);
    m_alternativesLayout = new QVBoxLayout(m_alternativesContainer);
    m_alternativesLayout->setContentsMargins(0, 0, 0, 0);
    m_alternativesLayout->setSpacing(8);
    root->addWidget(m_alternativesContainer);

    // Action bar
    auto* actionRow = new QHBoxLayout();
    actionRow->setSpacing(10);

    m_submitBtn = new QPushButton(QStringLiteral("Responder (Modo Estudo)"), content);
    m_submitBtn->setObjectName(QStringLiteral("PrimaryButton"));
    m_submitBtn->setEnabled(false);

    m_retryBtn = new QPushButton(QStringLiteral("Responder novamente"), content);
    m_retryBtn->setVisible(false);

    auto* hintLabel = new QLabel(
        QStringLiteral("Dica: teclas A–E selecionam · Enter confirma · botão direito risca alternativa"),
        content);
    hintLabel->setObjectName(QStringLiteral("MutedLabel"));
    hintLabel->setWordWrap(true);

    actionRow->addWidget(m_submitBtn);
    actionRow->addWidget(m_retryBtn);
    actionRow->addWidget(hintLabel, 1);
    root->addLayout(actionRow);

    connect(m_submitBtn, &QPushButton::clicked, this, &QuestionView::triggerSubmit);
    connect(m_retryBtn, &QPushButton::clicked, this, &QuestionView::resetForRetry);

    // Diagnosis Panel (Study mode immediate per-alternative feedback)
    m_diagnosisCard = new QFrame(content);
    m_diagnosisCard->setObjectName(QStringLiteral("DiagnosisCard"));
    m_diagnosisCard->setVisible(false);

    auto* diagLayout = new QVBoxLayout(m_diagnosisCard);
    diagLayout->setContentsMargins(16, 14, 16, 16);
    diagLayout->setSpacing(10);

    m_verdictLabel = new QLabel(m_diagnosisCard);
    m_verdictLabel->setWordWrap(true);
    diagLayout->addWidget(m_verdictLabel);

    // Block 1: Why you got it wrong
    m_errorReasonBox = new QFrame(m_diagnosisCard);
    m_errorReasonBox->setObjectName(QStringLiteral("ErrorReasonBox"));
    auto* errLayout = new QVBoxLayout(m_errorReasonBox);
    errLayout->setContentsMargins(12, 10, 12, 10);
    errLayout->setSpacing(4);
    auto* errTitle = new QLabel(QStringLiteral("Por que você errou"), m_errorReasonBox);
    errTitle->setStyleSheet(QStringLiteral("font-weight: 700; color: #991b1b; font-size: 13px;"));
    m_errorReasonText = new QLabel(m_errorReasonBox);
    m_errorReasonText->setWordWrap(true);
    m_errorReasonText->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_errorReasonText->setStyleSheet(QStringLiteral("color: #7f1d1d; font-size: 13.5px;"));
    errLayout->addWidget(errTitle);
    errLayout->addWidget(m_errorReasonText);
    diagLayout->addWidget(m_errorReasonBox);

    // Block 2: Correct alternative & why it's right
    m_correctBox = new QFrame(m_diagnosisCard);
    m_correctBox->setObjectName(QStringLiteral("CorrectBox"));
    auto* corrLayout = new QVBoxLayout(m_correctBox);
    corrLayout->setContentsMargins(12, 10, 12, 10);
    corrLayout->setSpacing(4);
    auto* corrTitle = new QLabel(QStringLiteral("Alternativa correta e justificativa"), m_correctBox);
    corrTitle->setStyleSheet(QStringLiteral("font-weight: 700; color: #166534; font-size: 13px;"));
    m_correctText = new QLabel(m_correctBox);
    m_correctText->setTextFormat(Qt::RichText);
    m_correctText->setWordWrap(true);
    m_correctText->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_correctText->setStyleSheet(QStringLiteral("color: #14532d; font-size: 13.5px;"));
    corrLayout->addWidget(corrTitle);
    corrLayout->addWidget(m_correctText);
    diagLayout->addWidget(m_correctBox);

    // Block 3: What to study to improve
    m_reviewBox = new QFrame(m_diagnosisCard);
    m_reviewBox->setObjectName(QStringLiteral("ReviewBox"));
    auto* revLayout = new QVBoxLayout(m_reviewBox);
    revLayout->setContentsMargins(12, 10, 12, 10);
    revLayout->setSpacing(4);
    auto* revTitle = new QLabel(QStringLiteral("O que estudar para melhorar"), m_reviewBox);
    revTitle->setStyleSheet(QStringLiteral("font-weight: 700; color: #1e40af; font-size: 13px;"));
    m_reviewText = new QLabel(m_reviewBox);
    m_reviewText->setWordWrap(true);
    m_reviewText->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_reviewText->setStyleSheet(QStringLiteral("color: #1e3a8a; font-size: 13.5px;"));
    revLayout->addWidget(revTitle);
    revLayout->addWidget(m_reviewText);
    diagLayout->addWidget(m_reviewBox);

    // Optional general comment
    m_generalCommentBox = new QFrame(m_diagnosisCard);
    m_generalCommentBox->setObjectName(QStringLiteral("GeneralCommentBox"));
    auto* genLayout = new QVBoxLayout(m_generalCommentBox);
    genLayout->setContentsMargins(12, 10, 12, 10);
    genLayout->setSpacing(4);
    auto* genTitle = new QLabel(QStringLiteral("Resumo teórico / Base normativa"), m_generalCommentBox);
    genTitle->setStyleSheet(QStringLiteral("font-weight: 700; color: #334155; font-size: 13px;"));
    m_generalCommentText = new QLabel(m_generalCommentBox);
    m_generalCommentText->setTextFormat(Qt::RichText);
    m_generalCommentText->setWordWrap(true);
    m_generalCommentText->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_generalCommentText->setStyleSheet(QStringLiteral("color: #334155; font-size: 13.5px;"));
    genLayout->addWidget(genTitle);
    genLayout->addWidget(m_generalCommentText);
    diagLayout->addWidget(m_generalCommentBox);

    // Expandable full diagnosis of all alternatives
    m_allAltsToggleBtn = new QPushButton(QStringLiteral("Ver diagnóstico de todas as alternativas ▾"), m_diagnosisCard);
    m_allAltsToggleBtn->setFlat(true);
    m_allAltsToggleBtn->setStyleSheet(QStringLiteral("QPushButton { text-align: left; color: #2563eb; font-weight: 600; padding: 4px 0; }"));
    diagLayout->addWidget(m_allAltsToggleBtn);

    m_allAltsLabel = new QLabel(m_diagnosisCard);
    m_allAltsLabel->setTextFormat(Qt::RichText);
    m_allAltsLabel->setWordWrap(true);
    m_allAltsLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_allAltsLabel->setVisible(false);
    m_allAltsLabel->setStyleSheet(QStringLiteral("QLabel { font-size: 13px; color: #334155; background: #f8fafc; padding: 10px; border-radius: 6px; border: 1px solid #e2e8f0; }"));
    diagLayout->addWidget(m_allAltsLabel);

    connect(m_allAltsToggleBtn, &QPushButton::clicked, this, [this]() {
        const bool next = !m_allAltsLabel->isVisible();
        m_allAltsLabel->setVisible(next);
        m_allAltsToggleBtn->setText(next
            ? QStringLiteral("Ocultar diagnóstico de todas as alternativas ▴")
            : QStringLiteral("Ver diagnóstico de todas as alternativas ▾"));
    });

    root->addWidget(m_diagnosisCard);
    root->addStretch();
}

void QuestionView::setQuestion(
    const Question& question,
    int indexOneBased,
    int totalCount,
    const std::optional<AttemptRecord>& latestAttempt,
    int totalAttemptCount,
    Mode mode,
    int64_t examSelectedAltId) {
    m_question = question;
    m_mode = mode;
    m_selectedAltId = 0;
    m_answered = false;
    m_attemptCount = totalAttemptCount;

    m_positionLabel->setText(QStringLiteral("Questão %1 de %2").arg(indexOneBased).arg(totalCount));
    m_sourceLabel->setText(question.sourceReference.isEmpty() ? question.externalKey : question.sourceReference);

    // Build taxonomy chips
    QString chips;
    for (const QString& d : question.tagsByKind(QStringLiteral("disciplina"))) {
        chips += chipHtml(d, QStringLiteral("#dbeafe"), QStringLiteral("#1d4ed8"));
    }
    for (const QString& a : question.tagsByKind(QStringLiteral("assunto"))) {
        chips += chipHtml(a, QStringLiteral("#ede9fe"), QStringLiteral("#5b21b6"));
    }
    for (const QString& b : question.tagsByKind(QStringLiteral("banca"))) {
        chips += chipHtml(QStringLiteral("Banca: %1").arg(b), QStringLiteral("#e2e8f0"), QStringLiteral("#334155"));
    }
    for (const QString& o : question.tagsByKind(QStringLiteral("orgao"))) {
        chips += chipHtml(o, QStringLiteral("#f1f5f9"), QStringLiteral("#475569"));
    }
    chips += chipHtml(formatDisplay(question.format), QStringLiteral("#fef3c7"), QStringLiteral("#92400e"));
    chips += chipHtml(QStringLiteral("Dificuldade: %1").arg(difficultyDisplay(question.difficulty)),
                      QStringLiteral("#f1f5f9"), QStringLiteral("#334155"));
    m_tagsLabel->setText(chips);

    // Support text
    const bool hasSupport = !question.supportTextHtml.trimmed().isEmpty();
    m_supportCard->setVisible(hasSupport);
    if (hasSupport) {
        m_supportContentLabel->setText(question.supportTextHtml);
        m_supportContentLabel->setVisible(true);
        m_supportToggleBtn->setText(QStringLiteral("Ocultar"));
    }

    // Statement & optional media
    m_statementLabel->setText(question.statementHtml);
    if (!question.mediaPath.trimmed().isEmpty() && QFileInfo::exists(question.mediaPath)) {
        QPixmap pix(question.mediaPath);
        if (!pix.isNull()) {
            m_mediaLabel->setPixmap(pix.scaledToWidth(std::min(640, pix.width()), Qt::SmoothTransformation));
            m_mediaLabel->setVisible(true);
        } else {
            m_mediaLabel->setVisible(false);
        }
    } else {
        m_mediaLabel->setVisible(false);
    }

    rebuildAlternatives();

    if (m_mode == Mode::Exam) {
        m_diagnosisCard->setVisible(false);
        if (examSelectedAltId > 0) {
            m_selectedAltId = examSelectedAltId;
            QString chosenLbl;
            for (auto* card : m_altCards) {
                const bool isSel = (card->alternativeId() == examSelectedAltId);
                card->setVisualState(isSel ? AlternativeCard::VisualState::Selected : AlternativeCard::VisualState::Normal);
                if (isSel) {
                    chosenLbl = card->label();
                }
            }
            m_statusBadge->setText(QStringLiteral("Marcada: %1").arg(chosenLbl));
            m_statusBadge->setStyleSheet(QStringLiteral(
                "background-color: #dbeafe; color: #1d4ed8; padding: 4px 10px; border-radius: 12px; font-weight: 700;"));
        } else {
            m_statusBadge->setText(QStringLiteral("Em aberto (Prova)"));
            m_statusBadge->setStyleSheet(QStringLiteral(
                "background-color: #fef3c7; color: #92400e; padding: 4px 10px; border-radius: 12px; font-weight: 600;"));
        }
    } else if (latestAttempt.has_value()) {
        const Alternative* alt = question.findAlternativeById(latestAttempt->selectedAlternativeId);
        if (!alt) {
            alt = question.findAlternativeByLabel(latestAttempt->selectedLabel);
        }
        if (alt) {
            m_selectedAltId = alt->id;
            m_answered = true;
            showDiagnosisForSelection(*alt, latestAttempt->answeredAt);
        } else {
            m_diagnosisCard->setVisible(false);
        }
    } else {
        m_diagnosisCard->setVisible(false);
        m_statusBadge->setText(QStringLiteral("Não respondida"));
        m_statusBadge->setStyleSheet(QStringLiteral(
            "background-color: #f1f5f9; color: #475569; padding: 4px 10px; border-radius: 12px; font-weight: 600;"));
    }

    updateActionButtons();
    m_scrollArea->verticalScrollBar()->setValue(0);
}

void QuestionView::rebuildAlternatives() {
    for (auto* card : m_altCards) {
        m_alternativesLayout->removeWidget(card);
        card->deleteLater();
    }
    m_altCards.clear();

    for (const Alternative& alt : m_question.alternatives) {
        auto* card = new AlternativeCard(alt, m_alternativesContainer);
        connect(card, &AlternativeCard::clicked, this, &QuestionView::selectAlternative);
        m_alternativesLayout->addWidget(card);
        m_altCards.append(card);
    }
}

void QuestionView::selectAlternative(int64_t alternativeId) {
    if (m_mode == Mode::Study && m_answered) {
        return;
    }
    m_selectedAltId = alternativeId;
    QString selectedLbl;
    for (auto* card : m_altCards) {
        const bool isSel = (card->alternativeId() == alternativeId);
        card->setVisualState(isSel
            ? AlternativeCard::VisualState::Selected
            : AlternativeCard::VisualState::Normal);
        if (isSel) {
            selectedLbl = card->label();
        }
    }
    if (m_mode == Mode::Exam && !selectedLbl.isEmpty()) {
        m_statusBadge->setText(QStringLiteral("Marcada: %1").arg(selectedLbl));
        m_statusBadge->setStyleSheet(QStringLiteral(
            "background-color: #dbeafe; color: #1d4ed8; padding: 4px 10px; border-radius: 12px; font-weight: 700;"));
        emit examSelectionChanged(m_question.id, alternativeId, selectedLbl);
    }
    updateActionButtons();
}

void QuestionView::selectAlternativeByShortcut(const QString& labelOrDigit) {
    if (m_answered || m_altCards.isEmpty()) {
        return;
    }
    bool isInt = false;
    const int num = labelOrDigit.toInt(&isInt);
    if (isInt && num >= 1 && num <= m_altCards.size()) {
        selectAlternative(m_altCards.at(num - 1)->alternativeId());
        return;
    }
    for (auto* card : m_altCards) {
        if (card->label().compare(labelOrDigit, Qt::CaseInsensitive) == 0) {
            selectAlternative(card->alternativeId());
            return;
        }
    }
}

void QuestionView::triggerSubmit() {
    if (m_mode == Mode::Exam || m_answered || m_selectedAltId <= 0) {
        return;
    }
    const Alternative* selected = m_question.findAlternativeById(m_selectedAltId);
    if (!selected) {
        return;
    }

    m_answered = true;
    m_attemptCount++;
    showDiagnosisForSelection(*selected);
    updateActionButtons();

    emit answerSubmitted(m_question.id, selected->id, selected->label, selected->isCorrect);
}

void QuestionView::showDiagnosisForSelection(const Alternative& selectedAlt, const QString& answeredAt) {
    const Alternative* correctAlt = m_question.correctAlternative();

    for (auto* card : m_altCards) {
        card->setInteractive(false);
        if (card->alternativeId() == selectedAlt.id) {
            card->setVisualState(selectedAlt.isCorrect
                ? AlternativeCard::VisualState::Correct
                : AlternativeCard::VisualState::Wrong);
        } else if (card->alternative().isCorrect) {
            card->setVisualState(AlternativeCard::VisualState::CorrectHighlight);
        } else {
            card->setVisualState(AlternativeCard::VisualState::Normal);
        }
    }

    if (selectedAlt.isCorrect) {
        m_statusBadge->setText(QStringLiteral("✓ Acertou (%1x)").arg(std::max(1, m_attemptCount)));
        m_statusBadge->setStyleSheet(QStringLiteral(
            "background-color: #dcfce7; color: #166534; padding: 4px 10px; border-radius: 12px; font-weight: 700;"));
        m_verdictLabel->setText(QStringLiteral("✓ Você acertou! Alternativa %1").arg(selectedAlt.label));
        m_verdictLabel->setStyleSheet(QStringLiteral(
            "background-color: #dcfce7; color: #166534; padding: 10px 12px; border-radius: 6px; "
            "font-size: 15px; font-weight: 700;"));
    } else {
        const QString correctLabel = correctAlt ? correctAlt->label : QStringLiteral("?");
        m_statusBadge->setText(QStringLiteral("✗ Errou (%1x)").arg(std::max(1, m_attemptCount)));
        m_statusBadge->setStyleSheet(QStringLiteral(
            "background-color: #fee2e2; color: #991b1b; padding: 4px 10px; border-radius: 12px; font-weight: 700;"));
        m_verdictLabel->setText(
            QStringLiteral("✗ Você errou! Você marcou %1 · Alternativa correta: %2")
                .arg(selectedAlt.label, correctLabel));
        m_verdictLabel->setStyleSheet(QStringLiteral(
            "background-color: #fee2e2; color: #991b1b; padding: 10px 12px; border-radius: 6px; "
            "font-size: 15px; font-weight: 700;"));
    }

    if (!answeredAt.isEmpty()) {
        m_verdictLabel->setText(m_verdictLabel->text() + QStringLiteral("  (última tentativa: %1)").arg(answeredAt));
    }

    // 1. Por que você errou
    const bool showErrorBox = !selectedAlt.isCorrect && !selectedAlt.errorReason.trimmed().isEmpty();
    m_errorReasonBox->setVisible(showErrorBox);
    if (showErrorBox) {
        m_errorReasonText->setText(selectedAlt.errorReason);
    }

    // 2. Alternativa correta e por que está certa
    QString correctBlock;
    if (correctAlt) {
        correctBlock += QStringLiteral("<p style=\"margin:0 0 6px 0;\"><strong>Gabarito (%1):</strong> %2</p>")
                            .arg(correctAlt->label.toHtmlEscaped(), correctAlt->contentHtml);
    }
    const QString justification = !selectedAlt.correctJustification.trimmed().isEmpty()
        ? selectedAlt.correctJustification
        : (correctAlt ? correctAlt->correctJustification : QString());
    if (!justification.isEmpty()) {
        correctBlock += QStringLiteral("<p style=\"margin:0;\">%1</p>").arg(justification.toHtmlEscaped());
    }
    m_correctText->setText(correctBlock);
    m_correctBox->setVisible(!correctBlock.isEmpty());

    // 3. O que estudar para melhorar
    const QString topic = !selectedAlt.reviewTopic.trimmed().isEmpty()
        ? selectedAlt.reviewTopic
        : (correctAlt ? correctAlt->reviewTopic : QString());
    m_reviewBox->setVisible(!topic.isEmpty());
    if (!topic.isEmpty()) {
        m_reviewText->setText(topic);
    }

    // Optional general comment
    const bool hasGeneral = !m_question.generalCommentHtml.trimmed().isEmpty();
    m_generalCommentBox->setVisible(hasGeneral);
    if (hasGeneral) {
        m_generalCommentText->setText(m_question.generalCommentHtml);
    }

    // All alternatives breakdown
    QString allHtml;
    for (const Alternative& alt : m_question.alternatives) {
        const QString badge = alt.isCorrect
            ? QStringLiteral("<span style=\"color:#15803d;font-weight:700;\">[%1 — CORRETA]</span>").arg(alt.label.toHtmlEscaped())
            : QStringLiteral("<span style=\"color:#b91c1c;font-weight:700;\">[%1 — Incorreta]</span>").arg(alt.label.toHtmlEscaped());
        const QString detail = alt.isCorrect
            ? alt.correctJustification.toHtmlEscaped()
            : alt.errorReason.toHtmlEscaped();
        allHtml += QStringLiteral("<p style=\"margin:0 0 8px 0;\">%1 %2<br/><span style=\"color:#1e40af;\"><em>Revisar:</em> %3</span></p>")
                       .arg(badge, detail, alt.reviewTopic.toHtmlEscaped());
    }
    m_allAltsLabel->setText(allHtml);
    m_allAltsLabel->setVisible(false);
    m_allAltsToggleBtn->setText(QStringLiteral("Ver diagnóstico de todas as alternativas ▾"));

    m_diagnosisCard->setVisible(true);
}

void QuestionView::resetForRetry() {
    m_answered = false;
    m_selectedAltId = 0;
    m_diagnosisCard->setVisible(false);
    for (auto* card : m_altCards) {
        card->setInteractive(true);
        card->setEliminated(false);
        card->setVisualState(AlternativeCard::VisualState::Normal);
    }
    updateActionButtons();
}

void QuestionView::updateActionButtons() {
    if (m_mode == Mode::Exam) {
        m_submitBtn->setVisible(false);
        m_retryBtn->setVisible(false);
        return;
    }
    m_submitBtn->setVisible(!m_answered);
    m_submitBtn->setEnabled(!m_answered && m_selectedAltId > 0);
    m_retryBtn->setVisible(m_answered);
}

} // namespace concuser
