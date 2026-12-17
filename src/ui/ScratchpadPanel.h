#pragma once

#include "core/Models.h"
#include "ui/ScratchpadCanvas.h"

#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTimer>
#include <QWidget>

namespace concuser {

class ScratchpadPanel : public QWidget {
    Q_OBJECT

public:
    explicit ScratchpadPanel(QWidget* parent = nullptr);

    void loadScratchpad(const ScratchpadData& data);
    void flushSave();

    ScratchpadData currentData() const;

signals:
    void saveRequested(const ScratchpadData& data);

private:
    void scheduleSave();
    void updateToolButtons();
    void updateHistoryButtons();

    int64_t m_questionId = 0;
    bool m_loading = false;
    bool m_dirty = false;

    QLabel* m_statusLabel = nullptr;
    QPushButton* m_penBtn = nullptr;
    QPushButton* m_eraserBtn = nullptr;
    QPushButton* m_gridBtn = nullptr;
    QPushButton* m_undoBtn = nullptr;
    QPushButton* m_redoBtn = nullptr;
    QPushButton* m_clearBtn = nullptr;
    QVector<QPushButton*> m_colorButtons;
    QVector<QPushButton*> m_widthButtons;

    ScratchpadCanvas* m_canvas = nullptr;
    QPlainTextEdit* m_notesEdit = nullptr;
    QTimer* m_saveTimer = nullptr;
};

} // namespace concuser
