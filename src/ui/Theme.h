#pragma once

#include <QString>

namespace concuser {

inline QString appStylesheet(bool darkMode) {
    if (!darkMode) {
        return QStringLiteral(R"CSS(
            QMainWindow, QDialog, QWidget#QuestionContent {
                background-color: #f1f5f9;
                color: #0f172a;
                font-family: "Inter", "Noto Sans", "Segoe UI", sans-serif;
            }
            QFrame#TopBar {
                background-color: #ffffff;
                border-bottom: 1px solid #e2e8f0;
            }
            QLabel#BrandLabel {
                font-size: 18px;
                font-weight: 800;
                color: #4f46e5;
            }
            QLabel#ModePill {
                background-color: #e0e7ff;
                color: #3730a3;
                padding: 4px 10px;
                border-radius: 11px;
                font-size: 12px;
                font-weight: 700;
            }
            QLabel#StatsLabel {
                background-color: #f1f5f9;
                color: #334155;
                padding: 5px 10px;
                border-radius: 8px;
                font-size: 12.5px;
                font-weight: 700;
                border: 1px solid #e2e8f0;
            }
            QLabel#QuestionPositionLabel {
                font-size: 16px;
                font-weight: 700;
                color: #0f172a;
            }
            QLabel#SourceReferenceLabel {
                font-size: 13px;
                color: #64748b;
            }
            QLabel#PanelTitle {
                font-size: 15px;
                font-weight: 700;
                color: #0f172a;
            }
            QLabel#SectionSubTitle {
                font-size: 12.5px;
                font-weight: 700;
                color: #475569;
            }
            QLabel#MutedLabel {
                font-size: 12px;
                color: #64748b;
            }
            QFrame#HeroCard {
                background-color: #ffffff;
                border: 1px solid #c7d2fe;
                border-left: 5px solid #4f46e5;
                border-radius: 10px;
            }
            QFrame#SupportCard {
                background-color: #f8fafc;
                border: 1px solid #cbd5e1;
                border-left: 4px solid #3b82f6;
                border-radius: 8px;
            }
            QFrame#StatementCard, QFrame#DiagnosisCard {
                background-color: #ffffff;
                border: 1px solid #e2e8f0;
                border-radius: 10px;
            }
            QFrame#ErrorReasonBox {
                background-color: #fef2f2;
                border: 1px solid #fecaca;
                border-radius: 8px;
            }
            QFrame#CorrectBox {
                background-color: #f0fdf4;
                border: 1px solid #bbf7d0;
                border-radius: 8px;
            }
            QFrame#ReviewBox {
                background-color: #eff6ff;
                border: 1px solid #bfdbfe;
                border-radius: 8px;
            }
            QFrame#GeneralCommentBox {
                background-color: #f8fafc;
                border: 1px solid #e2e8f0;
                border-radius: 8px;
            }
            QWidget#ScratchpadPanel {
                background-color: #f8fafc;
                border-left: 1px solid #e2e8f0;
            }
            QFrame#CanvasFrame {
                background-color: #ffffff;
                border: 1px solid #cbd5e1;
                border-radius: 8px;
            }
            QPlainTextEdit#NotesEdit {
                background-color: #ffffff;
                border: 1px solid #cbd5e1;
                border-radius: 8px;
                padding: 8px;
                font-family: monospace;
                font-size: 13px;
                color: #0f172a;
            }
            QLineEdit {
                background-color: #f8fafc;
                border: 1px solid #cbd5e1;
                border-radius: 7px;
                padding: 6px 10px;
                color: #0f172a;
                font-size: 13px;
            }
            QLineEdit:focus {
                border-color: #4f46e5;
                background-color: #ffffff;
            }
            QProgressBar {
                background-color: #e2e8f0;
                border: none;
                border-radius: 5px;
                text-align: center;
                font-size: 11px;
                font-weight: 700;
                color: #0f172a;
            }
            QProgressBar::chunk {
                background-color: #4f46e5;
                border-radius: 5px;
            }
            QPushButton {
                background-color: #ffffff;
                border: 1px solid #cbd5e1;
                border-radius: 7px;
                padding: 6px 12px;
                color: #1e293b;
                font-weight: 600;
            }
            QPushButton:hover {
                background-color: #f1f5f9;
                border-color: #94a3b8;
            }
            QPushButton:checked {
                background-color: #e0e7ff;
                border-color: #4f46e5;
                color: #3730a3;
            }
            QPushButton:disabled {
                background-color: #f1f5f9;
                color: #94a3b8;
                border-color: #e2e8f0;
            }
            QPushButton#PrimaryButton {
                background-color: #4f46e5;
                border-color: #4338ca;
                color: #ffffff;
                padding: 7px 15px;
                font-size: 13.5px;
            }
            QPushButton#PrimaryButton:hover {
                background-color: #4338ca;
            }
            QPushButton#PrimaryButton:disabled {
                background-color: #a5b4fc;
                border-color: #a5b4fc;
                color: #eef2ff;
            }
            QComboBox {
                background-color: #ffffff;
                border: 1px solid #cbd5e1;
                border-radius: 7px;
                padding: 5px 10px;
                color: #0f172a;
            }
            QTableWidget {
                background-color: #ffffff;
                alternate-background-color: #f8fafc;
                border: 1px solid #e2e8f0;
                border-radius: 8px;
                gridline-color: #f1f5f9;
            }
            QTableWidget::item:selected {
                background-color: #e0e7ff;
                color: #1e1b4b;
            }
            QHeaderView::section {
                background-color: #f8fafc;
                color: #334155;
                padding: 7px;
                border: none;
                border-bottom: 1px solid #e2e8f0;
                font-weight: 700;
            }
        )CSS");
    }

    return QStringLiteral(R"CSS(
        QMainWindow, QDialog, QWidget#QuestionContent {
            background-color: #0b1120;
            color: #e2e8f0;
            font-family: "Inter", "Noto Sans", "Segoe UI", sans-serif;
        }
        QFrame#TopBar {
            background-color: #111827;
            border-bottom: 1px solid #1f2937;
        }
        QLabel#BrandLabel {
            font-size: 18px;
            font-weight: 800;
            color: #818cf8;
        }
        QLabel#ModePill {
            background-color: #312e81;
            color: #c7d2fe;
            padding: 4px 10px;
            border-radius: 11px;
            font-size: 12px;
            font-weight: 700;
        }
        QLabel#StatsLabel {
            background-color: #1e293b;
            color: #e2e8f0;
            padding: 5px 10px;
            border-radius: 8px;
            font-size: 12.5px;
            font-weight: 700;
            border: 1px solid #334155;
        }
        QLabel#QuestionPositionLabel {
            font-size: 16px;
            font-weight: 700;
            color: #f8fafc;
        }
        QLabel#SourceReferenceLabel {
            font-size: 13px;
            color: #94a3b8;
        }
        QLabel#PanelTitle {
            font-size: 15px;
            font-weight: 700;
            color: #f8fafc;
        }
        QLabel#SectionSubTitle {
            font-size: 12.5px;
            font-weight: 700;
            color: #cbd5e1;
        }
        QLabel#MutedLabel {
            font-size: 12px;
            color: #94a3b8;
        }
        QFrame#HeroCard {
            background-color: #111827;
            border: 1px solid #3730a3;
            border-left: 5px solid #6366f1;
            border-radius: 10px;
        }
        QFrame#SupportCard {
            background-color: #1e293b;
            border: 1px solid #334155;
            border-left: 4px solid #60a5fa;
            border-radius: 8px;
        }
        QFrame#StatementCard, QFrame#DiagnosisCard {
            background-color: #111827;
            border: 1px solid #1f2937;
            border-radius: 10px;
            color: #f1f5f9;
        }
        QFrame#StatementCard QLabel {
            color: #f1f5f9;
        }
        QFrame#ErrorReasonBox {
            background-color: #fef2f2;
            border: 1px solid #fecaca;
            border-radius: 8px;
        }
        QFrame#CorrectBox {
            background-color: #f0fdf4;
            border: 1px solid #bbf7d0;
            border-radius: 8px;
        }
        QFrame#ReviewBox {
            background-color: #eff6ff;
            border: 1px solid #bfdbfe;
            border-radius: 8px;
        }
        QFrame#GeneralCommentBox {
            background-color: #f1f5f9;
            border: 1px solid #cbd5e1;
            border-radius: 8px;
        }
        QWidget#ScratchpadPanel {
            background-color: #111827;
            border-left: 1px solid #1f2937;
        }
        QFrame#CanvasFrame {
            background-color: #ffffff;
            border: 1px solid #475569;
            border-radius: 8px;
        }
        QPlainTextEdit#NotesEdit {
            background-color: #0b1120;
            border: 1px solid #334155;
            border-radius: 8px;
            padding: 8px;
            font-family: monospace;
            font-size: 13px;
            color: #f8fafc;
        }
        QLineEdit {
            background-color: #0b1120;
            border: 1px solid #334155;
            border-radius: 7px;
            padding: 6px 10px;
            color: #f8fafc;
            font-size: 13px;
        }
        QLineEdit:focus {
            border-color: #818cf8;
        }
        QProgressBar {
            background-color: #1e293b;
            border: none;
            border-radius: 5px;
            text-align: center;
            font-size: 11px;
            font-weight: 700;
            color: #f8fafc;
        }
        QProgressBar::chunk {
            background-color: #6366f1;
            border-radius: 5px;
        }
        QPushButton {
            background-color: #1e293b;
            border: 1px solid #334155;
            border-radius: 7px;
            padding: 6px 12px;
            color: #f1f5f9;
            font-weight: 600;
        }
        QPushButton:hover {
            background-color: #334155;
        }
        QPushButton:checked {
            background-color: #4f46e5;
            border-color: #818cf8;
            color: #ffffff;
        }
        QPushButton:disabled {
            background-color: #111827;
            color: #475569;
            border-color: #1f2937;
        }
        QPushButton#PrimaryButton {
            background-color: #4f46e5;
            border-color: #6366f1;
            color: #ffffff;
            padding: 7px 15px;
            font-size: 13.5px;
        }
        QPushButton#PrimaryButton:hover {
            background-color: #4338ca;
        }
        QComboBox, QTableWidget, QListWidget, QSpinBox {
            background-color: #1e293b;
            border: 1px solid #334155;
            border-radius: 7px;
            padding: 5px 8px;
            color: #f1f5f9;
        }
        QHeaderView::section {
            background-color: #111827;
            color: #f1f5f9;
            padding: 7px;
            border: none;
            border-bottom: 1px solid #334155;
            font-weight: 700;
        }
        QStatusBar {
            background-color: #111827;
            color: #cbd5e1;
        }
    )CSS");
}

} // namespace concuser
