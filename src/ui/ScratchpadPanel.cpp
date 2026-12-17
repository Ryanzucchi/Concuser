#include "ui/ScratchpadPanel.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QShortcut>
#include <QSplitter>
#include <QVBoxLayout>

namespace concuser {

ScratchpadPanel::ScratchpadPanel(QWidget* parent)
    : QWidget(parent) {
    setObjectName(QStringLiteral("ScratchpadPanel"));

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(12, 12, 12, 12);
    root->setSpacing(8);

    // Header
    auto* headerRow = new QHBoxLayout();
    auto* title = new QLabel(QStringLiteral("Quadro de Rascunho"), this);
    title->setObjectName(QStringLiteral("PanelTitle"));
    m_statusLabel = new QLabel(QStringLiteral("Salvo localmente"), this);
    m_statusLabel->setObjectName(QStringLiteral("MutedLabel"));
    headerRow->addWidget(title);
    headerRow->addStretch();
    headerRow->addWidget(m_statusLabel);
    root->addLayout(headerRow);

    // Toolbar row 1: Pen / Eraser / Undo / Redo / Clear / Grid
    auto* toolRow1 = new QHBoxLayout();
    toolRow1->setSpacing(6);

    m_penBtn = new QPushButton(QStringLiteral("Caneta"), this);
    m_penBtn->setCheckable(true);
    m_penBtn->setChecked(true);

    m_eraserBtn = new QPushButton(QStringLiteral("Borracha"), this);
    m_eraserBtn->setCheckable(true);

    m_gridBtn = new QPushButton(QStringLiteral("Grade"), this);
    m_gridBtn->setCheckable(true);
    m_gridBtn->setChecked(true);

    m_undoBtn = new QPushButton(QStringLiteral("Desfazer"), this);
    m_redoBtn = new QPushButton(QStringLiteral("Refazer"), this);
    m_clearBtn = new QPushButton(QStringLiteral("Limpar"), this);

    toolRow1->addWidget(m_penBtn);
    toolRow1->addWidget(m_eraserBtn);
    toolRow1->addWidget(m_gridBtn);
    toolRow1->addStretch();
    toolRow1->addWidget(m_undoBtn);
    toolRow1->addWidget(m_redoBtn);
    toolRow1->addWidget(m_clearBtn);
    root->addLayout(toolRow1);

    // Toolbar row 2: Colors & Stroke Widths
    auto* toolRow2 = new QHBoxLayout();
    toolRow2->setSpacing(6);

    auto* colorLabel = new QLabel(QStringLiteral("Cor:"), this);
    colorLabel->setObjectName(QStringLiteral("MutedLabel"));
    toolRow2->addWidget(colorLabel);

    const QVector<QPair<QString, QString>> colors = {
        {QStringLiteral("Preto"), QStringLiteral("#1e293b")},
        {QStringLiteral("Azul"), QStringLiteral("#2563eb")},
        {QStringLiteral("Vermelho"), QStringLiteral("#dc2626")},
        {QStringLiteral("Verde"), QStringLiteral("#16a34a")},
        {QStringLiteral("Laranja"), QStringLiteral("#d97706")}
    };

    for (int i = 0; i < colors.size(); ++i) {
        const auto& [name, hex] = colors.at(i);
        auto* btn = new QPushButton(this);
        btn->setFixedSize(24, 24);
        btn->setCheckable(true);
        btn->setChecked(i == 0);
        btn->setToolTip(name);
        btn->setProperty("swatchHex", hex);
        btn->setStyleSheet(QStringLiteral(
            "QPushButton { background-color: %1; border-radius: 12px; border: 2px solid #cbd5e1; }"
            "QPushButton:checked { border: 3px solid #0f172a; }")
                               .arg(hex));
        connect(btn, &QPushButton::clicked, this, [this, btn, hex]() {
            for (auto* other : m_colorButtons) {
                other->setChecked(other == btn);
            }
            m_canvas->setPenColor(QColor(hex));
            m_canvas->setEraserMode(false);
            updateToolButtons();
        });
        m_colorButtons.append(btn);
        toolRow2->addWidget(btn);
    }

    toolRow2->addSpacing(10);
    auto* widthLabel = new QLabel(QStringLiteral("Traço:"), this);
    widthLabel->setObjectName(QStringLiteral("MutedLabel"));
    toolRow2->addWidget(widthLabel);

    const QVector<QPair<QString, qreal>> widths = {
        {QStringLiteral("Fino"), 2.0},
        {QStringLiteral("Médio"), 3.5},
        {QStringLiteral("Grosso"), 6.5}
    };

    for (int i = 0; i < widths.size(); ++i) {
        const auto& [label, w] = widths.at(i);
        auto* btn = new QPushButton(label, this);
        btn->setCheckable(true);
        btn->setChecked(i == 1);
        connect(btn, &QPushButton::clicked, this, [this, btn, w]() {
            for (auto* other : m_widthButtons) {
                other->setChecked(other == btn);
            }
            m_canvas->setPenWidth(w);
        });
        m_widthButtons.append(btn);
        toolRow2->addWidget(btn);
    }

    toolRow2->addStretch();
    root->addLayout(toolRow2);

    // Splitter between drawing canvas and typed calculation notes
    auto* splitter = new QSplitter(Qt::Vertical, this);
    splitter->setChildrenCollapsible(false);

    auto* canvasFrame = new QFrame(splitter);
    canvasFrame->setObjectName(QStringLiteral("CanvasFrame"));
    auto* canvasLayout = new QVBoxLayout(canvasFrame);
    canvasLayout->setContentsMargins(1, 1, 1, 1);

    m_canvas = new ScratchpadCanvas(canvasFrame);
    m_canvas->setPenWidth(3.5);
    canvasLayout->addWidget(m_canvas);

    auto* notesContainer = new QWidget(splitter);
    auto* notesLayout = new QVBoxLayout(notesContainer);
    notesLayout->setContentsMargins(0, 6, 0, 0);
    notesLayout->setSpacing(4);

    auto* notesHeader = new QLabel(QStringLiteral("Cálculos e Anotações Digitadas"), notesContainer);
    notesHeader->setObjectName(QStringLiteral("SectionSubTitle"));
    notesLayout->addWidget(notesHeader);

    m_notesEdit = new QPlainTextEdit(notesContainer);
    m_notesEdit->setObjectName(QStringLiteral("NotesEdit"));
    m_notesEdit->setPlaceholderText(QStringLiteral(
        "Use este espaço para cálculos, eliminações, fórmulas ou palavras-chave da questão...\n"
        "Tudo é salvo automaticamente por questão."));
    notesLayout->addWidget(m_notesEdit);

    splitter->addWidget(canvasFrame);
    splitter->addWidget(notesContainer);
    splitter->setStretchFactor(0, 7);
    splitter->setStretchFactor(1, 3);
    root->addWidget(splitter, 1);

    // Auto-save debounce timer
    m_saveTimer = new QTimer(this);
    m_saveTimer->setSingleShot(true);
    m_saveTimer->setInterval(450);
    connect(m_saveTimer, &QTimer::timeout, this, &ScratchpadPanel::flushSave);

    // Signals
    connect(m_penBtn, &QPushButton::clicked, this, [this]() {
        m_canvas->setEraserMode(false);
        updateToolButtons();
    });
    connect(m_eraserBtn, &QPushButton::clicked, this, [this]() {
        m_canvas->setEraserMode(true);
        updateToolButtons();
    });
    connect(m_gridBtn, &QPushButton::toggled, m_canvas, &ScratchpadCanvas::setShowGrid);
    connect(m_undoBtn, &QPushButton::clicked, m_canvas, &ScratchpadCanvas::undo);
    connect(m_redoBtn, &QPushButton::clicked, m_canvas, &ScratchpadCanvas::redo);
    connect(m_clearBtn, &QPushButton::clicked, m_canvas, &ScratchpadCanvas::clearAll);

    connect(m_canvas, &ScratchpadCanvas::modified, this, &ScratchpadPanel::scheduleSave);
    connect(m_canvas, &ScratchpadCanvas::historyChanged, this, &ScratchpadPanel::updateHistoryButtons);
    connect(m_notesEdit, &QPlainTextEdit::textChanged, this, &ScratchpadPanel::scheduleSave);

    auto* undoShortcut = new QShortcut(QKeySequence::Undo, m_canvas);
    undoShortcut->setContext(Qt::WidgetWithChildrenShortcut);
    connect(undoShortcut, &QShortcut::activated, m_canvas, &ScratchpadCanvas::undo);

    auto* redoShortcut = new QShortcut(QKeySequence::Redo, m_canvas);
    redoShortcut->setContext(Qt::WidgetWithChildrenShortcut);
    connect(redoShortcut, &QShortcut::activated, m_canvas, &ScratchpadCanvas::redo);

    updateToolButtons();
    updateHistoryButtons();
}

void ScratchpadPanel::loadScratchpad(const ScratchpadData& data) {
    flushSave();

    m_loading = true;
    m_dirty = false;
    m_questionId = data.questionId;
    m_canvas->fromJson(data.strokesJson);
    m_notesEdit->setPlainText(data.typedNotes);
    m_statusLabel->setText(QStringLiteral("Salvo localmente"));
    m_loading = false;
    updateHistoryButtons();
}

void ScratchpadPanel::scheduleSave() {
    if (m_loading || m_questionId <= 0) {
        return;
    }
    m_dirty = true;
    m_statusLabel->setText(QStringLiteral("Salvando..."));
    m_saveTimer->start();
}

void ScratchpadPanel::flushSave() {
    if (m_saveTimer->isActive()) {
        m_saveTimer->stop();
    }
    if (!m_dirty || m_questionId <= 0) {
        return;
    }
    m_dirty = false;
    emit saveRequested(currentData());
    m_statusLabel->setText(QStringLiteral("Salvo localmente"));
}

ScratchpadData ScratchpadPanel::currentData() const {
    ScratchpadData data;
    data.questionId = m_questionId;
    data.strokesJson = m_canvas->toJson();
    data.typedNotes = m_notesEdit->toPlainText();
    return data;
}

void ScratchpadPanel::updateToolButtons() {
    const bool eraser = m_canvas->isEraserMode();
    m_penBtn->setChecked(!eraser);
    m_eraserBtn->setChecked(eraser);
}

void ScratchpadPanel::updateHistoryButtons() {
    m_undoBtn->setEnabled(m_canvas->canUndo());
    m_redoBtn->setEnabled(m_canvas->canRedo());
}

} // namespace concuser
