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
        "<span style=\"background-color:%1; color:%2; padding:3px 9px; "
        "border-radius:6px; font-size:11.5px; font-weight:700;\">&nbsp;%3&nbsp;</span> ")
        .arg(bg, fg, text.toHtmlEscaped());
}

} // namespace

// ---------------- AlternativeCard ----------------

AlternativeCard::AlternativeCard(const Alternative& alt, QWidget* parent)
    : QFrame(parent), m_alt(alt) {
    setObjectName(QStringLiteral("AlternativeCard"));
    setCursor(Qt::PointingHandCursor);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Minimum);

    auto* cardLayout = new QVBoxLayout(this);
    cardLayout->setContentsMargins(14, 12, 14, 12);
    cardLayout->setSpacing(10);

    auto* topRow = new QHBoxLayout();
    topRow->setSpacing(12);

    m_badgeLabel = new QLabel(alt.label, this);
    m_badgeLabel->setAlignment(Qt::AlignCenter);
    m_badgeLabel->setFixedSize(32, 32);

    m_textLabel = new QLabel(this);
    m_textLabel->setTextFormat(Qt::RichText);
    m_textLabel->setWordWrap(true);
    m_textLabel->setTextInteractionFlags(Qt::NoTextInteraction);
    m_textLabel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Minimum);
    m_textLabel->setText(alt.contentHtml);

    m_rolePill = new QLabel(this);
    m_rolePill->setVisible(false);

    topRow->addWidget(m_badgeLabel, 0, Qt::AlignTop);
    topRow->addWidget(m_textLabel, 1, Qt::AlignVCenter);
    topRow->addWidget(m_rolePill, 0, Qt::AlignTop);
    cardLayout->addLayout(topRow);

    // Inline diagnosis drawer inside the card (shown right below the alternative after answering)
    m_diagDrawer = new QFrame(this);
    m_diagDrawer->setObjectName(QStringLiteral("AltDiagDrawer"));
    m_diagDrawer->setVisible(false);
    auto* diagLay = new QVBoxLayout(m_diagDrawer);
    diagLay->setContentsMargins(12, 10, 12, 10);
    diagLay->setSpacing(4);

    m_diagBodyLabel = new QLabel(m_diagDrawer);
    m_diagBodyLabel->setTextFormat(Qt::RichText);
    m_diagBodyLabel->setWordWrap(true);
    m_diagBodyLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    diagLay->addWidget(m_diagBodyLabel);

    cardLayout->addWidget(m_diagDrawer);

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
    m_textLabel->setTextInteractionFlags(interactive ? Qt::NoTextInteraction : Qt::TextSelectableByMouse);
}

void AlternativeCard::showInlineDiagnosis(bool wasSelected, const QString& generalCommentHtml) {
    QString html;

    if (m_alt.isCorrect) {
        m_rolePill->setText(wasSelected ? QStringLiteral("✓ Sua escolha · Gabarito") : QStringLiteral("✓ Gabarito Oficial"));
        m_rolePill->setStyleSheet(QStringLiteral(
            "background-color: #16a34a; color: #ffffff; padding: 3px 10px; border-radius: 10px; font-size: 11.5px; font-weight: 700;"));
        m_rolePill->setVisible(true);

        html += QStringLiteral(
            "<p style=\"margin:0 0 6px 0; color:#14532d; font-size:13.5px;\">"
            "<strong>Por que esta alternativa está correta:</strong> %1</p>")
                    .arg(m_alt.correctJustification.toHtmlEscaped());

        if (!generalCommentHtml.trimmed().isEmpty()) {
            html += QStringLiteral(
                "<div style=\"margin:6px 0; padding:8px 10px; background:#ffffff; border-left:3px solid #16a34a; "
                "border-radius:4px; color:#1e293b; font-size:13px;\">"
                "<strong>Explicação detalhada / Base teórica:</strong>%1</div>")
                        .arg(generalCommentHtml);
        }

        if (!m_alt.reviewTopic.trimmed().isEmpty()) {
            html += QStringLiteral(
                "<p style=\"margin:6px 0 0 0; color:#1e40af; font-size:12.5px;\">"
                "<strong>Conteúdo para consolidar:</strong> %1</p>")
                        .arg(m_alt.reviewTopic.toHtmlEscaped());
        }

        m_diagDrawer->setStyleSheet(QStringLiteral(
            "QFrame#AltDiagDrawer { background-color: #dcfce7; border: 1px solid #86efac; border-radius: 8px; }"));
    } else {
        if (wasSelected) {
            m_rolePill->setText(QStringLiteral("✗ Sua escolha"));
            m_rolePill->setStyleSheet(QStringLiteral(
                "background-color: #dc2626; color: #ffffff; padding: 3px 10px; border-radius: 10px; font-size: 11.5px; font-weight: 700;"));
            m_rolePill->setVisible(true);
        } else {
            m_rolePill->setVisible(false);
        }

        const QString title = wasSelected
            ? QStringLiteral("Por que você errou ao marcar %1:").arg(m_alt.label.toHtmlEscaped())
            : QStringLiteral("Por que %1 está incorreta:").arg(m_alt.label.toHtmlEscaped());

        html += QStringLiteral(
            "<p style=\"margin:0 0 5px 0; color:%1; font-size:13px;\">"
            "<strong>%2</strong> %3</p>")
                    .arg(wasSelected ? QStringLiteral("#7f1d1d") : QStringLiteral("#334155"),
                         title,
                         m_alt.errorReason.toHtmlEscaped());

        if (!m_alt.reviewTopic.trimmed().isEmpty()) {
            html += QStringLiteral(
                "<p style=\"margin:0; color:#1e40af; font-size:12.5px;\">"
                "<strong>O que estudar para não errar:</strong> %1</p>")
                        .arg(m_alt.reviewTopic.toHtmlEscaped());
        }

        m_diagDrawer->setStyleSheet(wasSelected
            ? QStringLiteral("QFrame#AltDiagDrawer { background-color: #fee2e2; border: 1px solid #fca5a5; border-radius: 8px; }")
            : QStringLiteral("QFrame#AltDiagDrawer { background-color: #f8fafc; border: 1px solid #e2e8f0; border-radius: 8px; }"));
    }

    m_diagBodyLabel->setText(html);
    m_diagDrawer->setVisible(true);
}

void AlternativeCard::hideInlineDiagnosis() {
    m_rolePill->setVisible(false);
    m_diagDrawer->setVisible(false);
    m_diagBodyLabel->clear();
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
    QString cardBorder = QStringLiteral("#e2e8f0");
    QString badgeBg = QStringLiteral("#f1f5f9");
    QString badgeFg = QStringLiteral("#334155");
    QString textColor = QStringLiteral("#0f172a");

    switch (m_state) {
    case VisualState::Normal:
        break;
    case VisualState::Selected:
        cardBg = QStringLiteral("#eef2ff");
        cardBorder = QStringLiteral("#4f46e5");
        badgeBg = QStringLiteral("#4f46e5");
        badgeFg = QStringLiteral("#ffffff");
        break;
    case VisualState::Correct:
        cardBg = QStringLiteral("#f0fdf4");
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

    const QString hoverBorder = (m_interactive && m_state == VisualState::Normal)
        ? QStringLiteral("#6366f1")
        : cardBorder;

    setStyleSheet(QStringLiteral(
        "QFrame#AlternativeCard {"
        "  background-color: %1;"
        "  border: 2px solid %2;"
        "  border-radius: 10px;"
        "}"
        "QFrame#AlternativeCard:hover {"
        "  border-color: %3;"
        "}")
                      .arg(cardBg, cardBorder, hoverBorder));

    m_badgeLabel->setStyleSheet(QStringLiteral(
        "QLabel {"
        "  background-color: %1;"
        "  color: %2;"
        "  border-radius: 16px;"
        "  font-weight: 800;"
        "  font-size: 13px;"
        "}")
                                    .arg(badgeBg, badgeFg));

    const QString strikeCss = (m_eliminated && m_state == VisualState::Normal)
        ? QStringLiteral("text-decoration: line-through;")
        : QString();

    m_textLabel->setStyleSheet(QStringLiteral(
        "QLabel { color: %1; font-size: 14px; line-height: 1.45; %2 background: transparent; }")
                                   .arg(textColor, strikeCss));
}

// ---------------- QuestionView ----------------

QuestionView::QuestionView(QWidget* parent)
    : QWidget(parent) {
    auto* outerLayout = new QVBoxLayout(this);
    outerLayout->setContentsMargins(0, 0, 0, 0);
    outerLayout->setSpacing(0);

    m_progressBar = new QProgressBar(this);
    m_progressBar->setFixedHeight(5);
    m_progressBar->setTextVisible(false);
    m_progressBar->setRange(0, 100);
    m_progressBar->setValue(0);
    outerLayout->addWidget(m_progressBar);

    m_scrollArea = new QScrollArea(this);
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setFrameShape(QFrame::NoFrame);
    outerLayout->addWidget(m_scrollArea);

    auto* content = new QWidget(m_scrollArea);
    content->setObjectName(QStringLiteral("QuestionContent"));
    m_scrollArea->setWidget(content);

    auto* root = new QVBoxLayout(content);
    root->setContentsMargins(22, 16, 22, 24);
    root->setSpacing(14);

    // Header row: Position + Source + Bookmark + Status badge
    auto* headerRow = new QHBoxLayout();
    headerRow->setSpacing(10);

    m_positionLabel = new QLabel(QStringLiteral("Questão"), content);
    m_positionLabel->setObjectName(QStringLiteral("QuestionPositionLabel"));

    m_sourceLabel = new QLabel(content);
    m_sourceLabel->setObjectName(QStringLiteral("SourceReferenceLabel"));
    m_sourceLabel->setWordWrap(true);

    m_bookmarkBtn = new QPushButton(QStringLiteral("☆ Favoritar"), content);
    m_bookmarkBtn->setCheckable(true);
    m_bookmarkBtn->setToolTip(QStringLiteral("Marcar/desmarcar questão para revisão"));
    connect(m_bookmarkBtn, &QPushButton::clicked, this, [this](bool checked) {
        m_bookmarkBtn->setText(checked ? QStringLiteral("★ Favorita") : QStringLiteral("☆ Favoritar"));
        if (m_question.id > 0) {
            emit bookmarkToggled(m_question.id, checked);
        }
    });

    m_statusBadge = new QLabel(QStringLiteral("Não respondida"), content);
    m_statusBadge->setObjectName(QStringLiteral("StatusBadge"));

    headerRow->addWidget(m_positionLabel);
    headerRow->addWidget(m_sourceLabel, 1);
    headerRow->addWidget(m_bookmarkBtn);
    headerRow->addWidget(m_statusBadge);
    root->addLayout(headerRow);

    // Taxonomy chips
    m_tagsLabel = new QLabel(content);
    m_tagsLabel->setTextFormat(Qt::RichText);
    m_tagsLabel->setWordWrap(true);
    m_tagsLabel->setStyleSheet(QStringLiteral("QLabel { line-height: 1.9; }"));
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
    m_supportContentLabel->setStyleSheet(QStringLiteral("QLabel { font-size: 13.5px; line-height: 1.5; }"));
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
    stmtLayout->setContentsMargins(18, 16, 18, 16);
    stmtLayout->setSpacing(10);

    m_statementLabel = new QLabel(statementFrame);
    m_statementLabel->setTextFormat(Qt::RichText);
    m_statementLabel->setWordWrap(true);
    m_statementLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_statementLabel->setStyleSheet(QStringLiteral("QLabel { font-size: 15px; line-height: 1.55; }"));
    stmtLayout->addWidget(m_statementLabel);

    m_mediaLabel = new QLabel(statementFrame);
    m_mediaLabel->setAlignment(Qt::AlignCenter);
    m_mediaLabel->setVisible(false);
    stmtLayout->addWidget(m_mediaLabel);

    root->addWidget(statementFrame);

    // Compact Verdict Banner (shown right above alternatives after answering)
    m_verdictBanner = new QLabel(content);
    m_verdictBanner->setWordWrap(true);
    m_verdictBanner->setVisible(false);
    root->addWidget(m_verdictBanner);

    // Alternatives list (each card now displays its own inline diagnosis below its text!)
    m_alternativesContainer = new QWidget(content);
    m_alternativesLayout = new QVBoxLayout(m_alternativesContainer);
    m_alternativesLayout->setContentsMargins(0, 0, 0, 0);
    m_alternativesLayout->setSpacing(10);
    root->addWidget(m_alternativesContainer);

    // Action bar
    auto* actionRow = new QHBoxLayout();
    actionRow->setSpacing(10);

    m_submitBtn = new QPushButton(QStringLiteral("Responder (Modo Estudo)"), content);
    m_submitBtn->setObjectName(QStringLiteral("PrimaryButton"));
    m_submitBtn->setEnabled(false);

    m_retryBtn = new QPushButton(QStringLiteral("Responder novamente"), content);
    m_retryBtn->setVisible(false);

    m_recallBtn = new QPushButton(QStringLiteral("🧠 Praticar Digitação (Recall)"), content);
    m_recallBtn->setToolTip(QStringLiteral("Treinar fixação digitando a resposta/explicação com simplificação progressiva"));

    auto* hintLabel = new QLabel(
        QStringLiteral("Teclas A–E selecionam · Enter confirma · Botão direito risca"),
        content);
    hintLabel->setObjectName(QStringLiteral("MutedLabel"));
    hintLabel->setWordWrap(true);

    actionRow->addWidget(m_submitBtn);
    actionRow->addWidget(m_retryBtn);
    actionRow->addWidget(m_recallBtn);
    actionRow->addWidget(hintLabel, 1);
    root->addLayout(actionRow);

    connect(m_submitBtn, &QPushButton::clicked, this, &QuestionView::triggerSubmit);
    connect(m_retryBtn, &QPushButton::clicked, this, &QuestionView::resetForRetry);
    connect(m_recallBtn, &QPushButton::clicked, this, [this]() {
        if (m_question.id > 0) {
            emit activeRecallRequested(m_question);
        }
    });

    root->addStretch();
}

void QuestionView::setQuestion(
    const Question& question,
    int indexOneBased,
    int totalCount,
    const std::optional<AttemptRecord>& latestAttempt,
    int totalAttemptCount,
    Mode mode,
    int64_t examSelectedAltId,
    bool isBookmarked) {
    m_question = question;
    m_mode = mode;
    m_selectedAltId = 0;
    m_answered = false;
    m_attemptCount = totalAttemptCount;

    m_bookmarkBtn->blockSignals(true);
    m_bookmarkBtn->setChecked(isBookmarked);
    m_bookmarkBtn->setText(isBookmarked ? QStringLiteral("★ Favorita") : QStringLiteral("☆ Favoritar"));
    m_bookmarkBtn->blockSignals(false);

    m_positionLabel->setText(QStringLiteral("Questão %1 de %2").arg(indexOneBased).arg(totalCount));
    m_progressBar->setValue(totalCount > 0 ? (indexOneBased * 100) / totalCount : 0);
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
    m_verdictBanner->setVisible(false);

    if (m_mode == Mode::Exam) {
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
        }
    } else {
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
    if ((m_mode == Mode::Study && m_answered) || m_altCards.isEmpty()) {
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

    if (selectedAlt.isCorrect) {
        m_statusBadge->setText(QStringLiteral("✓ Acertou (%1x)").arg(std::max(1, m_attemptCount)));
        m_statusBadge->setStyleSheet(QStringLiteral(
            "background-color: #dcfce7; color: #166534; padding: 4px 10px; border-radius: 12px; font-weight: 700;"));
        m_verdictBanner->setText(
            QStringLiteral("✓ Você acertou! Alternativa %1 — veja a explicação detalhada e a análise de cada alternativa abaixo:")
                .arg(selectedAlt.label));
        m_verdictBanner->setStyleSheet(QStringLiteral(
            "background-color: #dcfce7; color: #166534; padding: 10px 14px; border-radius: 8px; "
            "border: 1px solid #86efac; font-size: 13.5px; font-weight: 700;"));
    } else {
        const QString correctLabel = correctAlt ? correctAlt->label : QStringLiteral("?");
        m_statusBadge->setText(QStringLiteral("✗ Errou (%1x)").arg(std::max(1, m_attemptCount)));
        m_statusBadge->setStyleSheet(QStringLiteral(
            "background-color: #fee2e2; color: #991b1b; padding: 4px 10px; border-radius: 12px; font-weight: 700;"));
        m_verdictBanner->setText(
            QStringLiteral("✗ Você marcou %1 · Gabarito oficial: %2 — confira o diagnóstico diretamente em cada alternativa abaixo:")
                .arg(selectedAlt.label, correctLabel));
        m_verdictBanner->setStyleSheet(QStringLiteral(
            "background-color: #fee2e2; color: #991b1b; padding: 10px 14px; border-radius: 8px; "
            "border: 1px solid #fca5a5; font-size: 13.5px; font-weight: 700;"));
    }
    if (!answeredAt.isEmpty()) {
        m_verdictBanner->setText(m_verdictBanner->text() + QStringLiteral(" (última tentativa: %1)").arg(answeredAt));
    }
    m_verdictBanner->setVisible(true);

    // Populate inline diagnosis directly below/inside EVERY AlternativeCard
    for (auto* card : m_altCards) {
        card->setInteractive(false);
        const bool isSelected = (card->alternativeId() == selectedAlt.id);
        if (isSelected) {
            card->setVisualState(selectedAlt.isCorrect
                ? AlternativeCard::VisualState::Correct
                : AlternativeCard::VisualState::Wrong);
        } else if (card->alternative().isCorrect) {
            card->setVisualState(AlternativeCard::VisualState::CorrectHighlight);
        } else {
            card->setVisualState(AlternativeCard::VisualState::Normal);
        }

        card->showInlineDiagnosis(
            isSelected,
            card->alternative().isCorrect ? m_question.generalCommentHtml : QString());
    }
}

void QuestionView::resetForRetry() {
    m_answered = false;
    m_selectedAltId = 0;
    m_verdictBanner->setVisible(false);
    for (auto* card : m_altCards) {
        card->setInteractive(true);
        card->setEliminated(false);
        card->hideInlineDiagnosis();
        card->setVisualState(AlternativeCard::VisualState::Normal);
    }
    updateActionButtons();
}

void QuestionView::updateActionButtons() {
    if (m_mode == Mode::Exam) {
        m_submitBtn->setVisible(false);
        m_retryBtn->setVisible(false);
        m_recallBtn->setVisible(false);
        return;
    }
    m_submitBtn->setVisible(!m_answered);
    m_submitBtn->setEnabled(!m_answered && m_selectedAltId > 0);
    m_retryBtn->setVisible(m_answered);
    m_recallBtn->setVisible(true);
}

} // namespace concuser
