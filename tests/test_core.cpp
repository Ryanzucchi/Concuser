#include "core/Database.h"
#include "core/EditalLoader.h"
#include "core/SeedLoader.h"

#include <QDir>
#include <iostream>

namespace {

int g_failures = 0;

void expect(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "[FAIL] " << message << std::endl;
        ++g_failures;
    }
}

} // namespace

int main() {
    using namespace concuser;

    const QDir dataDir(QStringLiteral(CONCUSER_SOURCE_DATA_DIR));
    const QString schemaPath = dataDir.filePath(QStringLiteral("schema.sql"));
    const QString seedPath = dataDir.filePath(QStringLiteral("seeds/seed_inicial.json"));

    Database db;
    QString err;
    expect(db.open(QStringLiteral(":memory:"), &err), "Abrir SQLite em memoria");
    expect(db.initializeSchema(schemaPath, &err), "Inicializar schema.sql");

    // 1. Importar seed inicial
    const PackageImportResult firstImport = SeedLoader::importPackageFile(db, seedPath);
    expect(firstImport.ok, "Importar seed_inicial.json com sucesso");
    expect(firstImport.insertedQuestions == 15, "Seed deve inserir 15 questoes");
    expect(firstImport.updatedQuestions == 0, "Primeira importacao nao deve marcar atualizacoes");

    // 2. Validar integridade pedagogica das 15 questoes
    const auto summaries = db.listQuestionSummaries();
    expect(summaries.size() == 15, "listQuestionSummaries deve retornar 15 questoes");

    for (const auto& s : summaries) {
        const auto qOpt = db.getQuestionById(s.id);
        expect(qOpt.has_value(), "getQuestionById deve encontrar a questao");
        if (!qOpt.has_value()) {
            continue;
        }
        const Question& q = *qOpt;
        expect(q.alternatives.size() >= 2, "Questao deve ter ao menos 2 alternativas");

        int correctCount = 0;
        for (const auto& alt : q.alternatives) {
            if (alt.isCorrect) {
                ++correctCount;
            } else {
                expect(!alt.errorReason.trimmed().isEmpty(), "Alternativa incorreta deve ter motivo_erro");
            }
            expect(!alt.correctJustification.trimmed().isEmpty(), "Alternativa deve ter justificativa_correta");
            expect(!alt.reviewTopic.trimmed().isEmpty(), "Alternativa deve ter assunto_revisao");
        }
        expect(correctCount == 1, "Cada questao deve ter exatamente 1 alternativa correta");
    }

    // 3. Validar associacao multipla de disciplinas sem duplicar questao (concuser-seed-006)
    const auto q6 = db.getQuestionByExternalKey(QStringLiteral("concuser-seed-006"));
    expect(q6.has_value(), "Encontrar concuser-seed-006");
    if (q6.has_value()) {
        const auto discs = q6->tagsByKind(QStringLiteral("disciplina"));
        expect(discs.contains(QStringLiteral("Direito Constitucional")), "Q6 associada a Direito Constitucional");
        expect(discs.contains(QStringLiteral("Direito Administrativo")), "Q6 associada a Direito Administrativo");
    }
    const auto constitucionalList = db.listQuestionSummaries(QStringLiteral("Direito Constitucional"));
    const auto administrativoList = db.listQuestionSummaries(QStringLiteral("Direito Administrativo"));
    expect(constitucionalList.size() == 3, "Filtro Direito Constitucional deve retornar 3 questoes");
    expect(administrativoList.size() == 4, "Filtro Direito Administrativo deve retornar 4 questoes (inclui Q6)");

    // 4. Registrar tentativas e validar estatisticas
    const auto q1 = db.getQuestionByExternalKey(QStringLiteral("concuser-seed-001"));
    expect(q1.has_value(), "Encontrar concuser-seed-001");
    if (q1.has_value()) {
        const Alternative* wrongAlt = q1->findAlternativeByLabel(QStringLiteral("A"));
        const Alternative* rightAlt = q1->findAlternativeByLabel(QStringLiteral("C"));
        expect(wrongAlt != nullptr && !wrongAlt->isCorrect, "Q1 alternativa A deve ser incorreta");
        expect(rightAlt != nullptr && rightAlt->isCorrect, "Q1 alternativa C deve ser correta");

        expect(db.recordAttempt(q1->id, wrongAlt->id, wrongAlt->label, false, QStringLiteral("study"), 25, &err),
               "Registrar tentativa incorreta");
        expect(db.recordAttempt(q1->id, rightAlt->id, rightAlt->label, true, QStringLiteral("study"), 14, &err),
               "Registrar tentativa correta");

        const auto latest = db.getLatestAttempt(q1->id);
        expect(latest.has_value() && latest->isCorrect && latest->selectedLabel == QStringLiteral("C"),
               "Ultima tentativa deve ser C correta");

        const auto history = db.getAttemptHistory(q1->id);
        expect(history.size() == 2, "Historico deve manter ambas as tentativas");

        const StudyStats stats = db.getStudyStats();
        expect(stats.totalQuestions == 15, "Stats totalQuestions == 15");
        expect(stats.answeredDistinctQuestions == 1, "Stats answeredDistinctQuestions == 1");
        expect(stats.totalAttempts == 2, "Stats totalAttempts == 2");
        expect(stats.correctAttempts == 1, "Stats correctAttempts == 1");
        expect(stats.wrongAttempts == 1, "Stats wrongAttempts == 1");

        // 5. Persistir e recarregar rascunho
        ScratchpadData pad;
        pad.questionId = q1->id;
        pad.strokesJson = QStringLiteral("[{\"c\":\"#2563eb\",\"e\":false,\"p\":[[10,12,1],[30,45,0.8]],\"w\":3.5}]");
        pad.typedNotes = QStringLiteral("Crase: referir-se a + as normas = as normas.");
        expect(db.saveScratchpad(pad, &err), "Salvar rascunho da Q1");

        const ScratchpadData loadedPad = db.loadScratchpad(q1->id);
        expect(loadedPad.strokesJson == pad.strokesJson, "Rascunho deve restaurar strokes_json identico");
        expect(loadedPad.typedNotes == pad.typedNotes, "Rascunho deve restaurar typed_notes identico");

        // 6. Reimportar seed e garantir preservacao de historico e rascunho
        const PackageImportResult secondImport = SeedLoader::importPackageFile(db, seedPath);
        expect(secondImport.ok, "Reimportar seed_inicial.json deve funcionar");
        expect(secondImport.insertedQuestions == 0, "Reimportacao nao deve duplicar questoes");
        expect(secondImport.updatedQuestions == 15, "Reimportacao deve atualizar as 15 questoes");

        expect(db.getAttemptHistory(q1->id).size() == 2, "Reimportacao deve preservar historico de tentativas");
        expect(db.loadScratchpad(q1->id).typedNotes == pad.typedNotes, "Reimportacao deve preservar rascunho salvo");
    }

    // 7. Importar e validar pacote TRT-23 2026 (646 Questoes Reais)
    const QString trt23Path = dataDir.filePath(QStringLiteral("packages/trt23_2026_tec_ti.json"));
    const PackageImportResult trt23Import = SeedLoader::importPackageFile(db, trt23Path);
    expect(trt23Import.ok, "Importar pacote trt23_2026_tec_ti.json com sucesso");
    expect(trt23Import.insertedQuestions == 646, "Pacote TRT-23 deve inserir 646 questoes reais");
    expect(db.hasPackage(QStringLiteral("trt23_2026_tec_ti_fcc_v1")), "hasPackage deve reconhecer TRT-23");
    expect(db.hasPackageVersion(QStringLiteral("trt23_2026_tec_ti_fcc_v1"), QStringLiteral("4.0.0")),
           "hasPackageVersion deve reconhecer versao 4.0.0");
    expect(db.listPackages().size() == 2, "Banco deve listar 2 pacotes instalados");

    const auto trt23Summaries = db.listQuestionSummaries(QString(), QStringLiteral("trt23_2026_tec_ti_fcc_v1"));
    expect(trt23Summaries.size() == 646, "Filtro por pacote TRT-23 deve retornar 646 questoes reais");

    for (const auto& s : trt23Summaries) {
        const auto qOpt = db.getQuestionById(s.id);
        expect(qOpt.has_value(), "TRT-23 getQuestionById deve encontrar questao");
        if (!qOpt.has_value()) {
            continue;
        }
        expect(qOpt->alternatives.size() == 5, "Todas as questoes FCC do TRT-23 devem ter 5 alternativas (A-E)");
        int correctCount = 0;
        for (const auto& alt : qOpt->alternatives) {
            if (alt.isCorrect) {
                ++correctCount;
            } else {
                expect(!alt.errorReason.trimmed().isEmpty(), "TRT-23 distrator deve ter motivo_erro");
            }
            expect(!alt.correctJustification.trimmed().isEmpty(), "TRT-23 alternativa deve ter justificativa_correta");
            expect(!alt.reviewTopic.trimmed().isEmpty(), "TRT-23 alternativa deve ter assunto_revisao");
        }
        expect(correctCount == 1, "TRT-23 questao deve ter exatamente 1 alternativa correta");
    }

    const auto trt23Disciplines = db.listDisciplines(QStringLiteral("trt23_2026_tec_ti_fcc_v1"));
    expect(trt23Disciplines.contains(QStringLiteral("Arquitetura PDPJ-Br e Desenvolvimento")),
           "TRT-23 deve conter disciplina Arquitetura PDPJ-Br e Desenvolvimento");
    expect(trt23Disciplines.contains(QStringLiteral("Segurança da Informação")),
           "TRT-23 deve conter disciplina Seguranca da Informacao");

    // 8. Validar Passo 3: Simulados personalizados, sessoes de prova, erros recorrentes e EditalLoader
    ExamFilter ef;
    ef.packageCode = QStringLiteral("trt23_2026_tec_ti_fcc_v1");
    ef.disciplines = {QStringLiteral("Segurança da Informação")};
    ef.limit = 5;
    ef.shuffle = false;
    const auto filtered = db.queryFilteredQuestions(ef);
    expect(!filtered.isEmpty() && filtered.size() <= 5, "queryFilteredQuestions deve filtrar por pacote e disciplina");

    const int64_t sessId = db.createExamSession(QStringLiteral("Simulado Teste"), QStringLiteral("exam"), QStringLiteral("{}"), &err);
    expect(sessId > 0, "createExamSession deve retornar ID valido");
    if (q1.has_value() && sessId > 0) {
        const Alternative* wrongAlt = q1->findAlternativeByLabel(QStringLiteral("A"));
        // Q1 already has 1 wrong attempt above; adding a 2nd wrong attempt should trigger recurring weakness (>= 2)
        expect(db.recordAttempt(q1->id, wrongAlt->id, wrongAlt->label, false, QStringLiteral("exam"), 18, &err, sessId),
               "recordAttempt em modo exam com sessionId");
        expect(db.finishExamSession(sessId, &err), "finishExamSession deve concluir sessao");

        const auto sessions = db.listExamSessions(10);
        expect(sessions.size() == 1 && sessions.first().wrongCount == 1, "listExamSessions deve refletir tentativas da sessao");

        const auto discPerf = db.getDisciplinePerformance();
        expect(!discPerf.isEmpty(), "getDisciplinePerformance deve retornar metricas");

        const auto recurring = db.getRecurringWeaknesses(2, 10);
        expect(!recurring.isEmpty() && recurring.first().wrongCount >= 2,
               "getRecurringWeaknesses(2) deve detectar assunto com >= 2 erros");

        const GamificationStats gs = db.getGamificationStats(20);
        expect(gs.totalXp > 0 && gs.level >= 1 && !gs.badges.isEmpty(),
               "getGamificationStats deve calcular XP, nivel e conquistas");
    }

    const QString editalPath = dataDir.filePath(QStringLiteral("editais/trt23_2026_tec_ti.json"));
    const auto bpOpt = EditalLoader::loadFromJson(editalPath, &err);
    expect(bpOpt.has_value() && bpOpt->disciplines.size() == 14, "EditalLoader deve carregar as 14 disciplinas do TRT-23");
    if (bpOpt.has_value()) {
        const EditalCoverageReport cov = EditalLoader::buildCoverageAndExam(db, *bpOpt, 60, QStringLiteral("trt23_2026_tec_ti_fcc_v1"), false);
        expect(cov.items.size() == 14, "Coverage report deve listar todas as 14 disciplinas");
        expect(cov.totalTarget == 60, "Meta total do simulado de edital == 60");
        expect(cov.totalSelected + cov.totalMissing == cov.totalTarget, "Selecionadas + Lacunas == Meta (sem inventar questoes)");
    }

    // 9. Validar Favoritas, Historico de Erros, Remocao de Pacote preservando historico e Backup
    if (q1.has_value()) {
        expect(db.setBookmarked(q1->id, true, &err), "Marcar questao como favorita");
        expect(db.isBookmarked(q1->id), "isBookmarked deve retornar true");

        ExamFilter bf;
        bf.onlyBookmarked = true;
        bf.shuffle = false;
        const auto bookmarkedList = db.queryFilteredQuestions(bf);
        expect(bookmarkedList.size() == 1 && bookmarkedList.first().id == q1->id,
               "queryFilteredQuestions(onlyBookmarked) deve retornar apenas a favorita");

        const auto wrongHist = db.getWrongAttemptHistory(20);
        expect(wrongHist.size() >= 2, "getWrongAttemptHistory deve listar tentativas incorretas");

        const auto wrongSummaries = db.listWrongQuestionSummaries();
        expect(!wrongSummaries.isEmpty(), "listWrongQuestionSummaries deve listar questoes cujo ultimo erro permanece");

        const QString backupPath = QDir::temp().filePath(QStringLiteral("concuser_test_backup.db"));
        QFile::remove(backupPath);
        expect(db.backupToFile(backupPath, &err), "backupToFile deve criar copia valida do SQLite");
        expect(QFile::exists(backupPath), "Arquivo de backup deve existir");
        QFile::remove(backupPath);

        expect(db.removePackagePreservingHistory(QStringLiteral("seed_inicial_v1"), &err),
               "removePackagePreservingHistory deve remover seed inicial");
        expect(!db.hasPackage(QStringLiteral("seed_inicial_v1")), "Pacote removido nao deve constar em hasPackage");
        expect(db.getAttemptHistory(q1->id).size() == 3, "Historico de tentativas da Q1 deve permanecer intacto");
        expect(!db.loadScratchpad(q1->id).typedNotes.isEmpty(), "Rascunho da Q1 deve permanecer intacto");
    }

    if (g_failures > 0) {
        std::cerr << "Total de falhas: " << g_failures << std::endl;
        return 1;
    }

    std::cout << "Todos os testes do Concuser Core passaram!" << std::endl;
    return 0;
}
