#include "ui/ActiveRecallView.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QRegularExpression>
#include <QScrollArea>
#include <QSet>
#include <QTextDocumentFragment>
#include <QVBoxLayout>
#include <algorithm>

namespace concuser {

ActiveRecallView::ActiveRecallView(QWidget* parent)
    : QWidget(parent) {
    setupUi();
}

void ActiveRecallView::setupUi() {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // Top bar
    auto* topBar = new QFrame(this);
    topBar->setObjectName(QStringLiteral("TopBar"));
    auto* topLay = new QHBoxLayout(topBar);
    topLay->setContentsMargins(14, 10, 14, 10);
    topLay->setSpacing(10);

    m_backBtn = new QPushButton(QStringLiteral("← Voltar"), topBar);
    m_headerTitle = new QLabel(QStringLiteral("🧠 Recordação Ativa (Digitação Progressiva)"), topBar);
    m_headerTitle->setObjectName(QStringLiteral("BrandLabel"));

    m_sourceCombo = new QComboBox(topBar);
    m_sourceCombo->addItem(QStringLiteral("Texto: Pergunta + Resposta Correta"), static_cast<int>(SourceKind::QuestionAndCorrectAnswer));
    m_sourceCombo->addItem(QStringLiteral("Texto: Explicação Detalhada"), static_cast<int>(SourceKind::DetailedExplanation));
    m_sourceCombo->addItem(QStringLiteral("Texto: Questão + Explicação Detalhada"), static_cast<int>(SourceKind::QuestionAndDetailedExplanation));
    m_sourceCombo->setCurrentIndex(1);

    m_prevQBtn = new QPushButton(QStringLiteral("← Questão"), topBar);
    m_nextQBtn = new QPushButton(QStringLiteral("Próxima →"), topBar);

    m_levelBadge = new QLabel(QStringLiteral("Nível 1/5 · Texto Completo"), topBar);
    m_levelBadge->setObjectName(QStringLiteral("ModePill"));

    topLay->addWidget(m_backBtn);
    topLay->addWidget(m_headerTitle);
    topLay->addSpacing(8);
    topLay->addWidget(m_sourceCombo);
    topLay->addStretch();
    topLay->addWidget(m_levelBadge);
    topLay->addWidget(m_prevQBtn);
    topLay->addWidget(m_nextQBtn);
    root->addWidget(topBar);

    m_levelBar = new QProgressBar(this);
    m_levelBar->setFixedHeight(6);
    m_levelBar->setTextVisible(false);
    m_levelBar->setRange(1, 5);
    m_levelBar->setValue(1);
    root->addWidget(m_levelBar);

    // Scrollable Body
    auto* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    root->addWidget(scroll, 1);

    auto* content = new QWidget(scroll);
    content->setObjectName(QStringLiteral("QuestionContent"));
    scroll->setWidget(content);

    auto* lay = new QVBoxLayout(content);
    lay->setContentsMargins(24, 18, 24, 24);
    lay->setSpacing(14);

    // Question context anchor (always visible so you know what question you're explaining)
    auto* qCard = new QFrame(content);
    qCard->setObjectName(QStringLiteral("SupportCard"));
    auto* qLay = new QVBoxLayout(qCard);
    qLay->setContentsMargins(16, 12, 16, 12);
    qLay->setSpacing(6);
    auto* qTitle = new QLabel(QStringLiteral("Questão de Referência"), qCard);
    qTitle->setObjectName(QStringLiteral("SectionSubTitle"));
    m_questionAnchorLabel = new QLabel(qCard);
    m_questionAnchorLabel->setTextFormat(Qt::RichText);
    m_questionAnchorLabel->setWordWrap(true);
    m_questionAnchorLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_questionAnchorLabel->setStyleSheet(QStringLiteral("font-size: 13.5px; line-height: 1.45;"));
    qLay->addWidget(qTitle);
    qLay->addWidget(m_questionAnchorLabel);
    lay->addWidget(qCard);

    // Model text card (fades progressively from Level 1 to Level 5)
    auto* modelCard = new QFrame(content);
    modelCard->setObjectName(QStringLiteral("StatementCard"));
    auto* modelLay = new QVBoxLayout(modelCard);
    modelLay->setContentsMargins(16, 14, 16, 14);
    modelLay->setSpacing(8);

    auto* modelHeader = new QHBoxLayout();
    auto* modelTitle = new QLabel(QStringLiteral("Texto-Guia (vai simplificando a cada nível)"), modelCard);
    modelTitle->setObjectName(QStringLiteral("SectionSubTitle"));
    m_peekBtn = new QPushButton(QStringLiteral("👁 Espiar Completo"), modelCard);
    m_peekBtn->setCheckable(true);
    modelHeader->addWidget(modelTitle);
    modelHeader->addStretch();
    modelHeader->addWidget(m_peekBtn);
    modelLay->addLayout(modelHeader);

    m_modelDisplayLabel = new QLabel(modelCard);
    m_modelDisplayLabel->setWordWrap(true);
    m_modelDisplayLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_modelDisplayLabel->setStyleSheet(QStringLiteral(
        "font-size: 14.5px; line-height: 1.6; padding: 10px; background: #f8fafc; "
        "border-radius: 6px; border: 1px solid #e2e8f0; color: #0f172a;"));
    modelLay->addWidget(m_modelDisplayLabel);
    lay->addWidget(modelCard);

    // User typing area
    auto* typeCard = new QFrame(content);
    typeCard->setObjectName(QStringLiteral("StatementCard"));
    auto* typeLay = new QVBoxLayout(typeCard);
    typeLay->setContentsMargins(16, 14, 16, 14);
    typeLay->setSpacing(8);

    auto* typeHeader = new QHBoxLayout();
    auto* typeTitle = new QLabel(QStringLiteral("Digite sua explicação / resposta abaixo:"), typeCard);
    typeTitle->setObjectName(QStringLiteral("SectionSubTitle"));
    m_liveCounterLabel = new QLabel(QStringLiteral("0 palavras"), typeCard);
    m_liveCounterLabel->setObjectName(QStringLiteral("MutedLabel"));
    typeHeader->addWidget(typeTitle);
    typeHeader->addStretch();
    typeHeader->addWidget(m_liveCounterLabel);
    typeLay->addLayout(typeHeader);

    m_typingEdit = new QPlainTextEdit(typeCard);
    m_typingEdit->setMinimumHeight(140);
    m_typingEdit->setPlaceholderText(QStringLiteral(
        "Digite o texto com suas palavras ou reproduzindo os termos-chave do modelo acima.\n"
        "Depois clique em 'Conferir' e avance para o próximo nível com menos dicas!"));
    m_typingEdit->setStyleSheet(QStringLiteral(
        "QPlainTextEdit { font-size: 14px; line-height: 1.5; padding: 10px; border: 2px solid #cbd5e1; border-radius: 8px; }"));
    typeLay->addWidget(m_typingEdit);

    auto* btnRow = new QHBoxLayout();
    btnRow->setSpacing(10);
    m_checkBtn = new QPushButton(QStringLiteral("✓ Conferir Digitação"), typeCard);
    m_checkBtn->setObjectName(QStringLiteral("PrimaryButton"));
    m_repeatBtn = new QPushButton(QStringLiteral("↺ Repetir Nível"), typeCard);
    m_nextLevelBtn = new QPushButton(QStringLiteral("Avançar Nível (Menos Dicas) →"), typeCard);
    m_nextLevelBtn->setStyleSheet(QStringLiteral(
        "QPushButton { background-color: #16a34a; color: #ffffff; border: 1px solid #15803d; padding: 7px 14px; font-weight: 700; }"
        "QPushButton:hover { background-color: #15803d; }"));
    btnRow->addWidget(m_checkBtn);
    btnRow->addWidget(m_repeatBtn);
    btnRow->addWidget(m_nextLevelBtn);
    btnRow->addStretch();
    typeLay->addLayout(btnRow);

    m_feedbackLabel = new QLabel(typeCard);
    m_feedbackLabel->setTextFormat(Qt::RichText);
    m_feedbackLabel->setWordWrap(true);
    m_feedbackLabel->setVisible(false);
    typeLay->addWidget(m_feedbackLabel);

    lay->addWidget(typeCard);
    lay->addStretch();

    // Connections
    connect(m_backBtn, &QPushButton::clicked, this, &ActiveRecallView::backRequested);
    connect(m_sourceCombo, &QComboBox::currentIndexChanged, this, [this]() {
        m_level = 1;
        m_typingEdit->clear();
        m_feedbackLabel->setVisible(false);
        rebuildPromptDisplay();
    });
    connect(m_peekBtn, &QPushButton::toggled, this, [this](bool checked) {
        m_peekMode = checked;
        rebuildPromptDisplay();
    });
    connect(m_typingEdit, &QPlainTextEdit::textChanged, this, [this]() {
        const int typedWords = m_typingEdit->toPlainText().split(QRegularExpression(QStringLiteral("\\s+")), Qt::SkipEmptyParts).size();
        const int targetWords = currentTargetPlainText().split(QRegularExpression(QStringLiteral("\\s+")), Qt::SkipEmptyParts).size();
        m_liveCounterLabel->setText(QStringLiteral("%1 / %2 palavras").arg(typedWords).arg(targetWords));
    });
    connect(m_checkBtn, &QPushButton::clicked, this, &ActiveRecallView::checkTypedText);
    connect(m_repeatBtn, &QPushButton::clicked, this, &ActiveRecallView::repeatLevel);
    connect(m_nextLevelBtn, &QPushButton::clicked, this, &ActiveRecallView::advanceLevel);

    connect(m_prevQBtn, &QPushButton::clicked, this, [this]() {
        if (m_index > 0) {
            m_index--;
            loadCurrentQuestion();
        }
    });
    connect(m_nextQBtn, &QPushButton::clicked, this, [this]() {
        if (m_index + 1 < m_questions.size()) {
            m_index++;
            loadCurrentQuestion();
        }
    });
}

void ActiveRecallView::setQuestionList(const QVector<Question>& questions, int startIndex) {
    m_questions = questions;
    m_index = std::clamp(startIndex, 0, std::max(0, static_cast<int>(questions.size()) - 1));
    loadCurrentQuestion();
}

void ActiveRecallView::setSingleQuestion(const Question& question) {
    m_questions = {question};
    m_index = 0;
    loadCurrentQuestion();
}

void ActiveRecallView::loadCurrentQuestion() {
    if (m_questions.isEmpty() || m_index < 0 || m_index >= m_questions.size()) {
        return;
    }

    const Question& q = m_questions.at(m_index);
    m_level = 1;
    m_peekMode = false;
    m_peekBtn->setChecked(false);
    m_typingEdit->clear();
    m_feedbackLabel->setVisible(false);

    const QString ref = q.sourceReference.isEmpty() ? q.externalKey : q.sourceReference;
    m_questionAnchorLabel->setText(
        QStringLiteral("<p style=\"margin:0 0 4px 0; color:#64748b; font-size:12px;\"><strong>%1</strong> (Questão %2/%3)</p>%4")
            .arg(ref.toHtmlEscaped())
            .arg(m_index + 1)
            .arg(m_questions.size())
            .arg(q.statementHtml));

    m_prevQBtn->setEnabled(m_index > 0);
    m_nextQBtn->setEnabled(m_index + 1 < m_questions.size());
    rebuildPromptDisplay();
}

QString ActiveRecallView::htmlToPlain(const QString& html) {
    QString text = QTextDocumentFragment::fromHtml(html).toPlainText();
    text.replace(QRegularExpression(QStringLiteral("\\s+")), QStringLiteral(" "));
    return text.trimmed();
}

QString ActiveRecallView::currentTargetPlainText() const {
    if (m_questions.isEmpty() || m_index < 0 || m_index >= m_questions.size()) {
        return {};
    }
    const Question& q = m_questions.at(m_index);
    const Alternative* corr = q.correctAlternative();
    const auto kind = static_cast<SourceKind>(m_sourceCombo->currentData().toInt());

    const QString stmt = htmlToPlain(q.statementHtml);
    const QString ansText = corr ? QStringLiteral("Resposta correta (%1): %2").arg(corr->label, htmlToPlain(corr->contentHtml)) : QString();
    QString expText;
    if (corr && !corr->correctJustification.trimmed().isEmpty()) {
        expText += corr->correctJustification.trimmed();
    }
    const QString gen = htmlToPlain(q.generalCommentHtml);
    if (!gen.isEmpty()) {
        if (!expText.isEmpty()) {
            expText += QStringLiteral(" ");
        }
        expText += gen;
    }

    switch (kind) {
    case SourceKind::QuestionAndCorrectAnswer:
        return QStringLiteral("%1 %2").arg(stmt, ansText).trimmed();
    case SourceKind::DetailedExplanation:
        return !expText.isEmpty() ? expText : ansText;
    case SourceKind::QuestionAndDetailedExplanation:
        return QStringLiteral("%1 %2 %3").arg(stmt, ansText, expText).trimmed();
    }
    return expText;
}

QString ActiveRecallView::buildFadedText(const QString& text, int level) const {
    if (level <= 1 || m_peekMode) {
        return text;
    }
    if (level >= 5) {
        return QStringLiteral("[Modo Memória Pura — 0% visível! Tente digitar toda a explicação/resposta de cabeça.]");
    }

    const QStringList words = text.split(QRegularExpression(QStringLiteral("\\s+")), Qt::SkipEmptyParts);
    QStringList out;
    out.reserve(words.size());

    for (int i = 0; i < words.size(); ++i) {
        const QString& w = words.at(i);
        // Keep very short articles/prepositions visible in levels 2-3 as grammatical anchors
        if (w.size() <= 2 && level <= 3) {
            out.append(w);
            continue;
        }

        // Deterministic pseudo-random mask per word position so text stays stable while typing
        const uint h = static_cast<uint>((i * 2654435761u) ^ (w.size() * 31u)) % 100u;

        if (level == 2) {
            // ~35% hidden
            out.append(h < 35 ? QString(std::clamp(static_cast<int>(w.size()), 3, 8), QLatin1Char('_')) : w);
        } else if (level == 3) {
            // ~65% hidden
            out.append(h < 65 ? QString(std::clamp(static_cast<int>(w.size()), 3, 8), QLatin1Char('_')) : w);
        } else {
            // Level 4: first letter + underscores (~85% hidden)
            if (w.size() <= 2) {
                out.append(QStringLiteral("__"));
            } else {
                out.append(w.left(1) + QString(std::clamp(static_cast<int>(w.size()) - 1, 2, 6), QLatin1Char('_')));
            }
        }
    }
    return out.join(QLatin1Char(' '));
}

void ActiveRecallView::rebuildPromptDisplay() {
    const QStringList levelNames = {
        QStringLiteral("Nível 1/5 · Texto Completo (100%)"),
        QStringLiteral("Nível 2/5 · Lacunas Leves (70%)"),
        QStringLiteral("Nível 3/5 · Lacunas Médias (40%)"),
        QStringLiteral("Nível 4/5 · Apenas Iniciais (15%)"),
        QStringLiteral("Nível 5/5 · Memória Pura (0%)")
    };

    m_levelBadge->setText(levelNames.at(std::clamp(m_level - 1, 0, 4)));
    m_levelBar->setValue(m_level);
    m_nextLevelBtn->setText(m_level < 5
        ? QStringLiteral("Avançar para Nível %1 (Menos Dicas) →").arg(m_level + 1)
        : QStringLiteral("Concluir Nível 5 & Próxima Questão →"));

    const QString target = currentTargetPlainText();
    m_modelDisplayLabel->setText(buildFadedText(target, m_level));
}

QString ActiveRecallView::normalizeWord(const QString& w) {
    QString folded = w.normalized(QString::NormalizationForm_KD).toLower();
    QString clean;
    clean.reserve(folded.size());
    for (const QChar& ch : folded) {
        if (!ch.isMark() && ch.isLetterOrNumber()) {
            clean.append(ch);
        }
    }
    return clean;
}

void ActiveRecallView::checkTypedText() {
    const QString target = currentTargetPlainText();
    const QString typed = m_typingEdit->toPlainText().trimmed();
    if (typed.isEmpty()) {
        m_feedbackLabel->setText(QStringLiteral("<span style=\"color:#b45309;\">Digite sua resposta/explicação antes de conferir.</span>"));
        m_feedbackLabel->setVisible(true);
        return;
    }

    const QStringList targetRawWords = target.split(QRegularExpression(QStringLiteral("\\s+")), Qt::SkipEmptyParts);
    const QStringList typedRawWords = typed.split(QRegularExpression(QStringLiteral("\\s+")), Qt::SkipEmptyParts);

    QSet<QString> typedSet;
    for (const QString& tw : typedRawWords) {
        const QString nw = normalizeWord(tw);
        if (!nw.isEmpty()) {
            typedSet.insert(nw);
        }
    }

    int matchedSignificant = 0;
    int totalSignificant = 0;
    QString diffHtml;
    for (const QString& w : targetRawWords) {
        const QString nw = normalizeWord(w);
        if (nw.size() <= 2) {
            diffHtml += w.toHtmlEscaped() + QLatin1Char(' ');
            continue;
        }
        totalSignificant++;
        if (typedSet.contains(nw)) {
            matchedSignificant++;
            diffHtml += QStringLiteral("<span style=\"background:#dcfce7; color:#166534; padding:1px 3px; border-radius:3px;\">%1</span> ")
                            .arg(w.toHtmlEscaped());
        } else {
            diffHtml += QStringLiteral("<span style=\"background:#fee2e2; color:#991b1b; padding:1px 3px; border-radius:3px;\">%1</span> ")
                            .arg(w.toHtmlEscaped());
        }
    }

    const double pct = totalSignificant > 0
        ? (static_cast<double>(matchedSignificant) * 100.0) / static_cast<double>(totalSignificant)
        : 100.0;

    const QString color = pct >= 75.0 ? QStringLiteral("#15803d") : (pct >= 45.0 ? QStringLiteral("#b45309") : QStringLiteral("#dc2626"));
    m_feedbackLabel->setText(QStringLiteral(
        "<div style=\"padding:10px 12px; background:#f8fafc; border:1px solid #cbd5e1; border-radius:8px;\">"
        "<p style=\"margin:0 0 8px 0; font-weight:700; color:%1;\">Cobertura de termos-chave no Nível %2/5: %3% (%4 de %5 palavras)</p>"
        "<p style=\"margin:0; font-size:13px; line-height:1.6;\">%6</p>"
        "</div>")
                                 .arg(color)
                                 .arg(m_level)
                                 .arg(QString::number(pct, 'f', 0))
                                 .arg(matchedSignificant)
                                 .arg(totalSignificant)
                                 .arg(diffHtml));
    m_feedbackLabel->setVisible(true);
    emit levelCompleted(m_level, pct);
}

void ActiveRecallView::advanceLevel() {
    if (m_level < 5) {
        m_level++;
        m_peekMode = false;
        m_peekBtn->setChecked(false);
        m_typingEdit->clear();
        m_feedbackLabel->setVisible(false);
        rebuildPromptDisplay();
        m_typingEdit->setFocus();
    } else if (m_index + 1 < m_questions.size()) {
        m_index++;
        loadCurrentQuestion();
    } else {
        emit backRequested();
    }
}

void ActiveRecallView::repeatLevel() {
    m_typingEdit->clear();
    m_feedbackLabel->setVisible(false);
    m_typingEdit->setFocus();
}

} // namespace concuser
