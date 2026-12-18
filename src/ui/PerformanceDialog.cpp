#include "ui/PerformanceDialog.h"

#include "core/EditalLoader.h"

#include <QColor>
#include <QDir>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QTabWidget>
#include <QTableWidget>
#include <QVBoxLayout>

namespace concuser {

namespace {

QFrame* makeKpiCard(const QString& title, const QString& value, const QString& accentHex, QWidget* parent) {
    auto* card = new QFrame(parent);
    card->setStyleSheet(QStringLiteral(
        "QFrame { background: #ffffff; border: 1px solid #e2e8f0; border-top: 3px solid %1; border-radius: 6px; }")
                            .arg(accentHex));
    auto* lay = new QVBoxLayout(card);
    lay->setContentsMargins(12, 10, 12, 10);
    lay->setSpacing(4);
    auto* t = new QLabel(title, card);
    t->setStyleSheet(QStringLiteral("color: #64748b; font-size: 12px; font-weight: 600; border: none;"));
    auto* v = new QLabel(value, card);
    v->setStyleSheet(QStringLiteral("color: #0f172a; font-size: 20px; font-weight: 800; border: none;"));
    lay->addWidget(t);
    lay->addWidget(v);
    return card;
}

QString formatDuration(int totalSeconds) {
    const int mins = totalSeconds / 60;
    const int secs = totalSeconds % 60;
    if (mins > 0) {
        return QStringLiteral("%1m %2s").arg(mins).arg(secs, 2, 10, QLatin1Char('0'));
    }
    return QStringLiteral("%1s").arg(secs);
}

} // namespace

PerformanceDialog::PerformanceDialog(
    const Database& db,
    const QString& editaisDir,
    QWidget* parent)
    : QDialog(parent) {
    setWindowTitle(QStringLiteral("Painel de Desempenho e Erros Recorrentes — Concuser"));
    resize(920, 620);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(16, 14, 16, 14);
    root->setSpacing(12);

    // Top KPI cards
    const StudyStats stats = db.getStudyStats();
    auto* kpiRow = new QHBoxLayout();
    kpiRow->setSpacing(10);
    kpiRow->addWidget(makeKpiCard(
        QStringLiteral("Questões Resolvidas"),
        QStringLiteral("%1 / %2").arg(stats.answeredDistinctQuestions).arg(stats.totalQuestions),
        QStringLiteral("#2563eb"),
        this));
    kpiRow->addWidget(makeKpiCard(
        QStringLiteral("Aproveitamento Geral"),
        stats.totalAttempts > 0 ? QStringLiteral("%1%").arg(QString::number(stats.accuracyPercent(), 'f', 1)) : QStringLiteral("—"),
        QStringLiteral("#16a34a"),
        this));
    kpiRow->addWidget(makeKpiCard(
        QStringLiteral("Acertos / Erros"),
        QStringLiteral("%1 ✓  ·  %2 ✗").arg(stats.correctAttempts).arg(stats.wrongAttempts),
        QStringLiteral("#7c3aed"),
        this));
    kpiRow->addWidget(makeKpiCard(
        QStringLiteral("Tempo Médio / Questão"),
        stats.avgElapsedSeconds > 0.5 ? formatDuration(static_cast<int>(stats.avgElapsedSeconds)) : QStringLiteral("—"),
        QStringLiteral("#d97706"),
        this));
    root->addLayout(kpiRow);

    auto* tabs = new QTabWidget(this);

    // Tab 1: Por Disciplina
    {
        auto* tab = new QWidget(tabs);
        auto* lay = new QVBoxLayout(tab);
        auto* table = new QTableWidget(tab);
        table->setColumnCount(6);
        table->setHorizontalHeaderLabels({
            QStringLiteral("Disciplina"),
            QStringLiteral("Tentativas"),
            QStringLiteral("Acertos"),
            QStringLiteral("Erros"),
            QStringLiteral("Aproveitamento"),
            QStringLiteral("Tempo Médio")
        });
        table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
        for (int c = 1; c < 6; ++c) {
            table->horizontalHeader()->setSectionResizeMode(c, QHeaderView::ResizeToContents);
        }
        table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        table->verticalHeader()->setVisible(false);

        const auto rows = db.getDisciplinePerformance();
        table->setRowCount(rows.size());
        for (int i = 0; i < rows.size(); ++i) {
            const auto& r = rows.at(i);
            table->setItem(i, 0, new QTableWidgetItem(r.name));
            table->setItem(i, 1, new QTableWidgetItem(QString::number(r.totalAttempts)));
            table->setItem(i, 2, new QTableWidgetItem(QString::number(r.correctAttempts)));
            table->setItem(i, 3, new QTableWidgetItem(QString::number(r.wrongAttempts)));
            auto* pctItem = new QTableWidgetItem(QStringLiteral("%1%").arg(QString::number(r.accuracyPercent(), 'f', 1)));
            pctItem->setForeground(r.accuracyPercent() < 60.0 ? QColor(QStringLiteral("#dc2626"))
                : (r.accuracyPercent() < 80.0 ? QColor(QStringLiteral("#b45309")) : QColor(QStringLiteral("#15803d"))));
            table->setItem(i, 4, pctItem);
            table->setItem(i, 5, new QTableWidgetItem(
                r.avgElapsedSeconds > 0.5 ? formatDuration(static_cast<int>(r.avgElapsedSeconds)) : QStringLiteral("—")));
        }

        if (rows.isEmpty()) {
            auto* empty = new QLabel(QStringLiteral("Responda questões no Modo Estudo ou Modo Prova para ver seu desempenho por disciplina."), tab);
            empty->setObjectName(QStringLiteral("MutedLabel"));
            lay->addWidget(empty);
        }
        lay->addWidget(table);
        tabs->addTab(tab, QStringLiteral("Por Disciplina"));
    }

    // Tab 2: Erros Recorrentes (>= 2 erros) & Recomendações de Revisão
    {
        auto* tab = new QWidget(tabs);
        auto* lay = new QVBoxLayout(tab);
        auto* info = new QLabel(
            QStringLiteral("Identifica apenas assuntos com 2 ou mais erros registrados, evitando rotular um erro isolado como lacuna crônica."),
            tab);
        info->setWordWrap(true);
        info->setStyleSheet(QStringLiteral(
            "background: #eff6ff; color: #1e40af; padding: 8px 10px; border-radius: 6px; font-size: 12.5px;"));
        lay->addWidget(info);

        auto* table = new QTableWidget(tab);
        table->setColumnCount(5);
        table->setHorizontalHeaderLabels({
            QStringLiteral("Assunto para Revisar"),
            QStringLiteral("Disciplina"),
            QStringLiteral("Erros / Tentativas"),
            QStringLiteral("Último Erro"),
            QStringLiteral("Diagnóstico Recente")
        });
        table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
        table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
        table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
        table->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
        table->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Stretch);
        table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        table->setWordWrap(true);
        table->verticalHeader()->setVisible(false);

        const auto weak = db.getRecurringWeaknesses(2, 30);
        table->setRowCount(weak.size());
        for (int i = 0; i < weak.size(); ++i) {
            const auto& w = weak.at(i);
            table->setItem(i, 0, new QTableWidgetItem(w.topic));
            table->setItem(i, 1, new QTableWidgetItem(w.discipline));
            auto* errItem = new QTableWidgetItem(QStringLiteral("%1 / %2").arg(w.wrongCount).arg(w.totalAttempts));
            errItem->setForeground(QColor(QStringLiteral("#dc2626")));
            table->setItem(i, 2, errItem);
            table->setItem(i, 3, new QTableWidgetItem(w.lastWrongAt));
            table->setItem(i, 4, new QTableWidgetItem(w.sampleErrorReason));
        }
        table->resizeRowsToContents();

        if (weak.isEmpty()) {
            auto* empty = new QLabel(QStringLiteral("Nenhum erro recorrente (≥ 2 erros no mesmo assunto) detectado até o momento."), tab);
            empty->setObjectName(QStringLiteral("MutedLabel"));
            lay->addWidget(empty);
        }
        lay->addWidget(table);
        tabs->addTab(tab, QStringLiteral("Erros Recorrentes e Revisão"));
    }

    // Tab 3: Evolução entre Simulados
    {
        auto* tab = new QWidget(tabs);
        auto* lay = new QVBoxLayout(tab);
        auto* table = new QTableWidget(tab);
        table->setColumnCount(6);
        table->setHorizontalHeaderLabels({
            QStringLiteral("Data"),
            QStringLiteral("Simulado"),
            QStringLiteral("Modo"),
            QStringLiteral("Acertos / Respondidas"),
            QStringLiteral("Aproveitamento"),
            QStringLiteral("Tempo Total")
        });
        table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
        for (int c : {0, 2, 3, 4, 5}) {
            table->horizontalHeader()->setSectionResizeMode(c, QHeaderView::ResizeToContents);
        }
        table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        table->verticalHeader()->setVisible(false);

        const auto sessions = db.listExamSessions(30);
        table->setRowCount(sessions.size());
        for (int i = 0; i < sessions.size(); ++i) {
            const auto& s = sessions.at(i);
            table->setItem(i, 0, new QTableWidgetItem(s.startedAt));
            table->setItem(i, 1, new QTableWidgetItem(s.title));
            table->setItem(i, 2, new QTableWidgetItem(s.mode == QStringLiteral("exam") ? QStringLiteral("Prova") : QStringLiteral("Estudo")));
            table->setItem(i, 3, new QTableWidgetItem(QStringLiteral("%1 / %2").arg(s.correctCount).arg(s.totalAnswered)));
            table->setItem(i, 4, new QTableWidgetItem(
                s.totalAnswered > 0 ? QStringLiteral("%1%").arg(QString::number(s.accuracyPercent(), 'f', 1)) : QStringLiteral("—")));
            table->setItem(i, 5, new QTableWidgetItem(formatDuration(s.totalElapsedSeconds)));
        }
        if (sessions.isEmpty()) {
            auto* empty = new QLabel(QStringLiteral("Nenhum simulado finalizado ainda. Use 'Novo Simulado' para iniciar o Modo Prova."), tab);
            empty->setObjectName(QStringLiteral("MutedLabel"));
            lay->addWidget(empty);
        }
        lay->addWidget(table);
        tabs->addTab(tab, QStringLiteral("Evolução de Simulados"));
    }

    // Tab 4: Histórico de Erros por Alternativa
    {
        auto* tab = new QWidget(tabs);
        auto* lay = new QVBoxLayout(tab);
        auto* table = new QTableWidget(tab);
        table->setColumnCount(6);
        table->setHorizontalHeaderLabels({
            QStringLiteral("Data"),
            QStringLiteral("Disciplina"),
            QStringLiteral("Questão"),
            QStringLiteral("Marcada / Gabarito"),
            QStringLiteral("Assunto para Revisão"),
            QStringLiteral("Por que você errou")
        });
        table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
        table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
        table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
        table->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
        table->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
        table->horizontalHeader()->setSectionResizeMode(5, QHeaderView::Stretch);
        table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        table->setWordWrap(true);
        table->verticalHeader()->setVisible(false);

        const auto wrongHistory = db.getWrongAttemptHistory(100);
        table->setRowCount(wrongHistory.size());
        for (int i = 0; i < wrongHistory.size(); ++i) {
            const auto& w = wrongHistory.at(i);
            table->setItem(i, 0, new QTableWidgetItem(w.answeredAt));
            table->setItem(i, 1, new QTableWidgetItem(w.discipline));
            table->setItem(i, 2, new QTableWidgetItem(w.sourceReference));
            auto* ansItem = new QTableWidgetItem(QStringLiteral("%1 → %2").arg(w.selectedLabel, w.correctLabel));
            ansItem->setForeground(QColor(QStringLiteral("#dc2626")));
            table->setItem(i, 3, ansItem);
            table->setItem(i, 4, new QTableWidgetItem(w.reviewTopic));
            table->setItem(i, 5, new QTableWidgetItem(w.errorReason));
        }
        table->resizeRowsToContents();

        if (wrongHistory.isEmpty()) {
            auto* empty = new QLabel(QStringLiteral("Nenhum erro registrado até o momento."), tab);
            empty->setObjectName(QStringLiteral("MutedLabel"));
            lay->addWidget(empty);
        }
        lay->addWidget(table);
        tabs->addTab(tab, QStringLiteral("Histórico de Erros"));
    }

    // Tab 5: Cobertura de Edital (Banco Real)
    {
        auto* tab = new QWidget(tabs);
        auto* lay = new QVBoxLayout(tab);
        QDir dir(editaisDir);
        const QStringList files = dir.exists() ? dir.entryList({QStringLiteral("*.json")}, QDir::Files, QDir::Name) : QStringList{};
        if (!files.isEmpty()) {
            auto bp = EditalLoader::loadFromJson(dir.filePath(files.first()));
            if (bp.has_value()) {
                auto rep = EditalLoader::buildCoverageAndExam(db, *bp, bp->totalExamQuestions, QString(), false);
                auto* hdr = new QLabel(
                    QStringLiteral("Edital: %1 — %2 · Total no banco para o edital: %3/%4 questões por simulado.")
                        .arg(bp->orgao, bp->cargo)
                        .arg(rep.totalSelected)
                        .arg(rep.totalTarget),
                    tab);
                hdr->setWordWrap(true);
                hdr->setStyleSheet(QStringLiteral("font-weight: 600; color: #334155;"));
                lay->addWidget(hdr);

                auto* table = new QTableWidget(tab);
                table->setColumnCount(5);
                table->setHorizontalHeaderLabels({
                    QStringLiteral("Bloco"),
                    QStringLiteral("Disciplina"),
                    QStringLiteral("Peso"),
                    QStringLiteral("Disponíveis no Banco"),
                    QStringLiteral("Status (Meta 30/tema)")
                });
                table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
                for (int c : {0, 2, 3, 4}) {
                    table->horizontalHeader()->setSectionResizeMode(c, QHeaderView::ResizeToContents);
                }
                table->setEditTriggers(QAbstractItemView::NoEditTriggers);
                table->verticalHeader()->setVisible(false);
                table->setRowCount(rep.items.size());

                for (int i = 0; i < rep.items.size(); ++i) {
                    const auto& it = rep.items.at(i);
                    table->setItem(i, 0, new QTableWidgetItem(it.blockName));
                    table->setItem(i, 1, new QTableWidgetItem(it.discipline));
                    table->setItem(i, 2, new QTableWidgetItem(QString::number(it.weight)));
                    table->setItem(i, 3, new QTableWidgetItem(QString::number(it.availableInDb)));
                    const QString status = it.availableInDb >= 30
                        ? QStringLiteral("✓ Coberto (≥ 30)")
                        : QStringLiteral("⚠ Lacuna: faltam %1").arg(30 - it.availableInDb);
                    auto* stItem = new QTableWidgetItem(status);
                    stItem->setForeground(it.availableInDb >= 30 ? QColor(QStringLiteral("#15803d")) : QColor(QStringLiteral("#b45309")));
                    table->setItem(i, 4, stItem);
                }
                lay->addWidget(table);
            }
        }
        tabs->addTab(tab, QStringLiteral("Cobertura do Edital"));
    }

    root->addWidget(tabs, 1);

    m_wrongQuestions = db.listWrongQuestionSummaries();

    auto* closeRow = new QHBoxLayout();
    if (!m_wrongQuestions.isEmpty()) {
        auto* drillBtn = new QPushButton(
            QStringLiteral("Treinar %1 Questão(ões) Errada(s)").arg(m_wrongQuestions.size()),
            this);
        drillBtn->setObjectName(QStringLiteral("PrimaryButton"));
        connect(drillBtn, &QPushButton::clicked, this, [this]() {
            m_drillRequested = true;
            accept();
        });
        closeRow->addWidget(drillBtn);
    }
    closeRow->addStretch();
    auto* closeBtn = new QPushButton(QStringLiteral("Fechar"), this);
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::reject);
    closeRow->addWidget(closeBtn);
    root->addLayout(closeRow);
}

} // namespace concuser
