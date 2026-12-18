#include "ui/PackageManagerDialog.h"

#include "core/SeedLoader.h"

#include <QDateTime>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QVBoxLayout>

namespace concuser {

PackageManagerDialog::PackageManagerDialog(Database& db, QWidget* parent)
    : QDialog(parent), m_db(db) {
    setWindowTitle(QStringLiteral("Gerenciador de Pacotes e Backup — Concuser"));
    resize(840, 480);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(16, 14, 16, 14);
    root->setSpacing(10);

    auto* info = new QLabel(
        QStringLiteral("Pacotes são carregados sob demanda. Ao atualizar ou remover um pacote, seu histórico de tentativas e rascunhos é preservado."),
        this);
    info->setWordWrap(true);
    info->setObjectName(QStringLiteral("MutedLabel"));
    root->addWidget(info);

    m_table = new QTableWidget(this);
    m_table->setColumnCount(5);
    m_table->setHorizontalHeaderLabels({
        QStringLiteral("Pacote"),
        QStringLiteral("Código"),
        QStringLiteral("Versão"),
        QStringLiteral("Questões"),
        QStringLiteral("Origem")
    });
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->verticalHeader()->setVisible(false);
    root->addWidget(m_table, 1);

    auto* btnRow = new QHBoxLayout();
    auto* importBtn = new QPushButton(QStringLiteral("Importar Pacote JSON..."), this);
    importBtn->setObjectName(QStringLiteral("PrimaryButton"));
    m_removeBtn = new QPushButton(QStringLiteral("Remover Pacote Selecionado"), this);
    m_removeBtn->setEnabled(false);
    auto* backupBtn = new QPushButton(QStringLiteral("Fazer Backup SQLite..."), this);
    auto* closeBtn = new QPushButton(QStringLiteral("Fechar"), this);

    btnRow->addWidget(importBtn);
    btnRow->addWidget(m_removeBtn);
    btnRow->addWidget(backupBtn);
    btnRow->addStretch();
    btnRow->addWidget(closeBtn);
    root->addLayout(btnRow);

    connect(m_table, &QTableWidget::itemSelectionChanged, this, [this]() {
        m_removeBtn->setEnabled(!m_table->selectedItems().isEmpty());
    });
    connect(importBtn, &QPushButton::clicked, this, &PackageManagerDialog::importPackage);
    connect(m_removeBtn, &QPushButton::clicked, this, &PackageManagerDialog::removeSelectedPackage);
    connect(backupBtn, &QPushButton::clicked, this, &PackageManagerDialog::backupDatabase);
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::accept);

    refreshTable();
}

void PackageManagerDialog::refreshTable() {
    const auto pkgs = m_db.listPackages();
    m_table->setRowCount(pkgs.size());
    for (int i = 0; i < pkgs.size(); ++i) {
        const auto& p = pkgs.at(i);
        auto* nameItem = new QTableWidgetItem(p.name);
        nameItem->setData(Qt::UserRole, p.code);
        nameItem->setToolTip(p.description);
        m_table->setItem(i, 0, nameItem);
        m_table->setItem(i, 1, new QTableWidgetItem(p.code));
        m_table->setItem(i, 2, new QTableWidgetItem(p.version));
        m_table->setItem(i, 3, new QTableWidgetItem(QString::number(p.questionCount)));
        m_table->setItem(i, 4, new QTableWidgetItem(p.source));
    }
    m_removeBtn->setEnabled(false);
}

void PackageManagerDialog::importPackage() {
    const QString path = QFileDialog::getOpenFileName(
        this,
        QStringLiteral("Importar pacote de questões (JSON)"),
        QString(),
        QStringLiteral("Pacotes JSON (*.json);;Todos os arquivos (*)"));
    if (path.isEmpty()) {
        return;
    }

    const PackageImportResult res = SeedLoader::importPackageFile(m_db, path);
    if (!res.ok) {
        QMessageBox::critical(this, QStringLiteral("Falha na importação"), res.error);
        return;
    }

    m_changed = true;
    m_lastImportedCode = res.packageCode;
    refreshTable();
    QMessageBox::information(
        this,
        QStringLiteral("Pacote importado"),
        QStringLiteral("Pacote '%1' importado.\nNovas questões: %2\nAtualizadas: %3")
            .arg(res.packageCode)
            .arg(res.insertedQuestions)
            .arg(res.updatedQuestions));
}

void PackageManagerDialog::removeSelectedPackage() {
    const int row = m_table->currentRow();
    if (row < 0) {
        return;
    }
    const QString code = m_table->item(row, 0)->data(Qt::UserRole).toString();
    const QString name = m_table->item(row, 0)->text();

    const auto ans = QMessageBox::question(
        this,
        QStringLiteral("Remover pacote"),
        QStringLiteral("Remover o pacote '%1' (%2)?\n\nAs questões serão desativadas da listagem, mas seu histórico de tentativas e rascunhos continuará salvo no banco.")
            .arg(name, code));
    if (ans != QMessageBox::Yes) {
        return;
    }

    QString err;
    if (!m_db.removePackagePreservingHistory(code, &err)) {
        QMessageBox::critical(this, QStringLiteral("Erro ao remover pacote"), err);
        return;
    }

    m_changed = true;
    refreshTable();
}

void PackageManagerDialog::backupDatabase() {
    const QString defaultName = QStringLiteral("concuser_backup_%1.db")
                                    .arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmmss")));
    const QString dest = QFileDialog::getSaveFileName(
        this,
        QStringLiteral("Salvar backup do banco SQLite"),
        defaultName,
        QStringLiteral("Banco SQLite (*.db);;Todos os arquivos (*)"));
    if (dest.isEmpty()) {
        return;
    }

    QString err;
    if (!m_db.backupToFile(dest, &err)) {
        QMessageBox::critical(this, QStringLiteral("Erro no backup"), err);
        return;
    }

    QMessageBox::information(
        this,
        QStringLiteral("Backup concluído"),
        QStringLiteral("Backup salvo com sucesso em:\n%1").arg(dest));
}

} // namespace concuser
