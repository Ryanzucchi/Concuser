#include "core/EditalLoader.h"

#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <algorithm>
#include <cmath>
#include <random>

namespace concuser {

namespace {

QString normalizeFold(const QString& s) {
    QString out = s.normalized(QString::NormalizationForm_KD).toLower();
    QString stripped;
    stripped.reserve(out.size());
    for (const QChar& ch : out) {
        if (!ch.isMark()) {
            stripped.append(ch);
        }
    }
    return stripped;
}

} // namespace

std::optional<EditalBlueprint> EditalLoader::loadFromJson(const QString& jsonPath, QString* errorOut) {
    QFile file(jsonPath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        if (errorOut) {
            *errorOut = QStringLiteral("Não foi possível abrir o arquivo de edital: %1").arg(jsonPath);
        }
        return std::nullopt;
    }

    QJsonParseError parseErr;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseErr);
    if (parseErr.error != QJsonParseError::NoError || !doc.isObject()) {
        if (errorOut) {
            *errorOut = QStringLiteral("Erro ao interpretar JSON do edital: %1").arg(parseErr.errorString());
        }
        return std::nullopt;
    }

    const QJsonObject root = doc.object();
    const QJsonObject edObj = root.value(QStringLiteral("edital")).toObject();

    EditalBlueprint bp;
    bp.code = edObj.value(QStringLiteral("code")).toString(QFileInfo(jsonPath).baseName());
    bp.orgao = edObj.value(QStringLiteral("orgao")).toString();
    bp.banca = edObj.value(QStringLiteral("banca")).toString();
    bp.cargo = edObj.value(QStringLiteral("cargo")).toString();
    bp.sourcePath = jsonPath;
    bp.totalExamQuestions = 0;

    const QJsonArray blocks = root.value(QStringLiteral("estrutura_provas")).toArray();
    for (const QJsonValue& bVal : blocks) {
        const QJsonObject bObj = bVal.toObject();
        const QString blockName = bObj.value(QStringLiteral("bloco")).toString();
        const int blockQuestions = bObj.value(QStringLiteral("questoes")).toInt(0);
        const int blockWeight = std::max(1, bObj.value(QStringLiteral("peso")).toInt(1));
        bp.totalExamQuestions += blockQuestions;

        const QJsonArray discs = bObj.value(QStringLiteral("disciplinas")).toArray();
        for (const QJsonValue& dVal : discs) {
            const QJsonObject dObj = dVal.toObject();
            EditalDisciplineSpec spec;
            spec.blockName = blockName;
            spec.name = dObj.value(QStringLiteral("nome")).toString().trimmed();
            spec.weight = blockWeight;
            const QJsonArray topicsArr = dObj.value(QStringLiteral("topicos")).toArray();
            for (const QJsonValue& tVal : topicsArr) {
                const QString t = tVal.toString().trimmed();
                if (!t.isEmpty()) {
                    spec.topics.append(t);
                }
            }
            if (!spec.name.isEmpty()) {
                bp.disciplines.append(std::move(spec));
            }
        }
    }

    if (bp.totalExamQuestions <= 0) {
        bp.totalExamQuestions = 60;
    }
    return bp;
}

std::optional<EditalBlueprint> EditalLoader::loadFromPdf(
    const QString& pdfPath,
    const Database& db,
    QString* errorOut) {
    if (!QFileInfo::exists(pdfPath)) {
        if (errorOut) {
            *errorOut = QStringLiteral("Arquivo PDF não encontrado: %1").arg(pdfPath);
        }
        return std::nullopt;
    }

    QProcess proc;
    proc.start(QStringLiteral("pdftotext"), {pdfPath, QStringLiteral("-")});
    if (!proc.waitForStarted(3000)) {
        if (errorOut) {
            *errorOut = QStringLiteral("Ferramenta 'pdftotext' (poppler-utils) não encontrada no sistema.");
        }
        return std::nullopt;
    }
    if (!proc.waitForFinished(25000) || proc.exitCode() != 0) {
        if (errorOut) {
            *errorOut = QStringLiteral("Falha ao extrair texto do PDF: %1")
                            .arg(QString::fromUtf8(proc.readAllStandardError()));
        }
        return std::nullopt;
    }

    const QString rawText = QString::fromUtf8(proc.readAllStandardOutput());
    const QString folded = normalizeFold(rawText);
    if (folded.trimmed().isEmpty()) {
        if (errorOut) {
            *errorOut = QStringLiteral("Nenhum texto selecionável foi extraído do PDF (pode ser um PDF escaneado).");
        }
        return std::nullopt;
    }

    EditalBlueprint bp;
    bp.code = QStringLiteral("pdf_") + QFileInfo(pdfPath).baseName();
    bp.orgao = QFileInfo(pdfPath).fileName();
    bp.cargo = QStringLiteral("Detectado automaticamente via PDF local");
    bp.sourcePath = pdfPath;
    bp.totalExamQuestions = 60;

    // Detect known banca
    if (folded.contains(QStringLiteral("fundacao carlos chagas")) || folded.contains(QStringLiteral(" fcc"))) {
        bp.banca = QStringLiteral("FCC");
    } else if (folded.contains(QStringLiteral("getulio vargas")) || folded.contains(QStringLiteral(" fgv"))) {
        bp.banca = QStringLiteral("FGV");
    } else if (folded.contains(QStringLiteral("cebraspe")) || folded.contains(QStringLiteral("cespe"))) {
        bp.banca = QStringLiteral("Cebraspe");
    }

    // Match against disciplines available in local database using normalized keywords
    struct KeywordRule {
        QString disciplineName;
        QString blockName;
        int weight;
        QStringList needles;
    };

    const QVector<KeywordRule> knownRules = {
        {QStringLiteral("Língua Portuguesa"), QStringLiteral("Conhecimentos Básicos"), 1,
         {QStringLiteral("lingua portuguesa"), QStringLiteral("interpretacao de textos"), QStringLiteral("crase")}},
        {QStringLiteral("Matemática e Raciocínio Lógico"), QStringLiteral("Conhecimentos Básicos"), 1,
         {QStringLiteral("raciocinio logico"), QStringLiteral("matematica"), QStringLiteral("estatistica")}},
        {QStringLiteral("Noções de Legislação"), QStringLiteral("Conhecimentos Básicos"), 1,
         {QStringLiteral("resolucao cnj"), QStringLiteral("sustentabilidade"), QStringLiteral("assedio moral")}},
        {QStringLiteral("Noções de Direitos Humanos"), QStringLiteral("Conhecimentos Básicos"), 1,
         {QStringLiteral("direitos humanos"), QStringLiteral("declaracao universal"), QStringLiteral("convencionalidade")}},
        {QStringLiteral("Noções dos Direitos das Pessoas com Deficiência"), QStringLiteral("Conhecimentos Básicos"), 1,
         {QStringLiteral("pessoas com deficiencia"), QStringLiteral("13.146"), QStringLiteral("acessibilidade")}},
        {QStringLiteral("Noções de Gestão de Pessoas"), QStringLiteral("Conhecimentos Básicos"), 1,
         {QStringLiteral("gestao de pessoas"), QStringLiteral("gestao por competencias"), QStringLiteral("clima organizacional")}},
        {QStringLiteral("DevOps e DevSecOps"), QStringLiteral("Conhecimentos Específicos"), 3,
         {QStringLiteral("devops"), QStringLiteral("gitflow"), QStringLiteral("ci/cd"), QStringLiteral("proxy reverso")}},
        {QStringLiteral("Arquitetura PDPJ-Br e Desenvolvimento"), QStringLiteral("Conhecimentos Específicos"), 3,
         {QStringLiteral("pdpj"), QStringLiteral("spring boot"), QStringLiteral("microsservicos"), QStringLiteral("kubernetes"), QStringLiteral("oauth 2.0")}},
        {QStringLiteral("Infraestrutura de TI e Redes"), QStringLiteral("Conhecimentos Específicos"), 3,
         {QStringLiteral("tcp/ip"), QStringLiteral("ipv6"), QStringLiteral("802.1q"), QStringLiteral("cidr"), QStringLiteral("redes de computadores")}},
        {QStringLiteral("Nuvem Computacional"), QStringLiteral("Conhecimentos Específicos"), 3,
         {QStringLiteral("nuvem computacional"), QStringLiteral("computacao na nuvem"), QStringLiteral("iaas"), QStringLiteral("paas")}},
        {QStringLiteral("Backup, Recuperação e Continuidade"), QStringLiteral("Conhecimentos Específicos"), 3,
         {QStringLiteral("backup"), QStringLiteral("rto"), QStringLiteral("rpo"), QStringLiteral("recuperacao de desastres")}},
        {QStringLiteral("Segurança da Informação"), QStringLiteral("Conhecimentos Específicos"), 3,
         {QStringLiteral("seguranca da informacao"), QStringLiteral("27001"), QStringLiteral("27002"), QStringLiteral("13.709")}},
        {QStringLiteral("Normativos da PDPJ-Br"), QStringLiteral("Conhecimentos Específicos"), 3,
         {QStringLiteral("moreq-jus"), QStringLiteral("ensec-pj"), QStringLiteral("522/2023"), QStringLiteral("396/2021")}},
        {QStringLiteral("Inglês Técnico"), QStringLiteral("Conhecimentos Específicos"), 2,
         {QStringLiteral("ingles tecnico"), QStringLiteral("lingua inglesa")}},
        {QStringLiteral("Direito Constitucional"), QStringLiteral("Conhecimentos Específicos"), 2,
         {QStringLiteral("direito constitucional"), QStringLiteral("direitos e garantias fundamentais")}},
        {QStringLiteral("Direito Administrativo"), QStringLiteral("Conhecimentos Específicos"), 2,
         {QStringLiteral("direito administrativo"), QStringLiteral("atos administrativos"), QStringLiteral("14.133")}},
        {QStringLiteral("Informática"), QStringLiteral("Conhecimentos Básicos"), 1,
         {QStringLiteral("nocoes de informatica"), QStringLiteral("redes de computadores")}}
    };

    const QStringList dbDisciplines = db.listDisciplines();
    QStringList matchedNames;

    for (const auto& rule : knownRules) {
        bool found = false;
        for (const QString& needle : rule.needles) {
            if (folded.contains(needle)) {
                found = true;
                break;
            }
        }
        if (found) {
            EditalDisciplineSpec spec;
            spec.blockName = rule.blockName;
            spec.name = rule.disciplineName;
            spec.weight = rule.weight;
            bp.disciplines.append(spec);
            matchedNames.append(rule.disciplineName);
        }
    }

    // Also include any DB discipline whose normalized name appears verbatim in the PDF
    for (const QString& dbDisc : dbDisciplines) {
        if (matchedNames.contains(dbDisc)) {
            continue;
        }
        if (folded.contains(normalizeFold(dbDisc))) {
            EditalDisciplineSpec spec;
            spec.blockName = QStringLiteral("Detectado no Edital");
            spec.name = dbDisc;
            spec.weight = 1;
            bp.disciplines.append(spec);
        }
    }

    if (bp.disciplines.isEmpty()) {
        if (errorOut) {
            *errorOut = QStringLiteral("Nenhuma disciplina conhecida foi identificada no texto do PDF.");
        }
        return std::nullopt;
    }

    return bp;
}

EditalCoverageReport EditalLoader::buildCoverageAndExam(
    const Database& db,
    const EditalBlueprint& blueprint,
    int desiredTotalQuestions,
    const QString& packageCodeFilter,
    bool shuffle) {
    EditalCoverageReport report;
    report.blueprint = blueprint;

    if (blueprint.disciplines.isEmpty() || desiredTotalQuestions <= 0) {
        return report;
    }

    int totalWeight = 0;
    for (const auto& d : blueprint.disciplines) {
        totalWeight += std::max(1, d.weight);
    }

    // Proportional quota allocation (at least 1 question per discipline when desiredTotalQuestions >= disciplines.size())
    QVector<int> targets(blueprint.disciplines.size(), 0);
    int assigned = 0;
    for (int i = 0; i < blueprint.disciplines.size(); ++i) {
        const double raw = (static_cast<double>(desiredTotalQuestions) * std::max(1, blueprint.disciplines.at(i).weight))
            / static_cast<double>(totalWeight);
        int q = static_cast<int>(std::floor(raw));
        if (q == 0 && desiredTotalQuestions >= blueprint.disciplines.size()) {
            q = 1;
        }
        targets[i] = q;
        assigned += q;
    }

    // Distribute remaining rounding slots to highest-weight disciplines first
    while (assigned < desiredTotalQuestions) {
        bool progressed = false;
        for (int i = 0; i < blueprint.disciplines.size() && assigned < desiredTotalQuestions; ++i) {
            if (blueprint.disciplines.at(i).weight >= 2 || assigned < desiredTotalQuestions) {
                targets[i]++;
                assigned++;
                progressed = true;
            }
        }
        if (!progressed) {
            break;
        }
    }
    while (assigned > desiredTotalQuestions) {
        for (int i = blueprint.disciplines.size() - 1; i >= 0 && assigned > desiredTotalQuestions; --i) {
            if (targets[i] > 1) {
                targets[i]--;
                assigned--;
            }
        }
    }

    QVector<int64_t> usedIds;
    std::mt19937 rng(std::random_device{}());

    for (int i = 0; i < blueprint.disciplines.size(); ++i) {
        const auto& spec = blueprint.disciplines.at(i);
        const int target = targets.at(i);

        ExamFilter f;
        f.packageCode = packageCodeFilter;
        f.disciplines = {spec.name};
        f.limit = 0; // fetch all matching to compute exact availability
        f.shuffle = shuffle;

        QVector<QuestionSummary> available = db.queryFilteredQuestions(f);

        // Exclude questions already selected under another discipline
        QVector<QuestionSummary> unused;
        for (const auto& q : available) {
            if (!usedIds.contains(q.id)) {
                unused.append(q);
            }
        }

        if (shuffle && unused.size() > 1) {
            std::shuffle(unused.begin(), unused.end(), rng);
        }

        const int picked = std::min(target, static_cast<int>(unused.size()));
        for (int k = 0; k < picked; ++k) {
            report.selectedQuestions.append(unused.at(k));
            usedIds.append(unused.at(k).id);
        }

        EditalCoverageItem item;
        item.blockName = spec.blockName;
        item.discipline = spec.name;
        item.weight = spec.weight;
        item.targetCount = target;
        item.availableInDb = available.size();
        item.selectedCount = picked;
        item.missingCount = std::max(0, target - picked);

        report.totalTarget += target;
        report.totalSelected += picked;
        report.totalMissing += item.missingCount;
        report.items.append(std::move(item));
    }

    if (shuffle && report.selectedQuestions.size() > 1) {
        std::shuffle(report.selectedQuestions.begin(), report.selectedQuestions.end(), rng);
    }

    return report;
}

} // namespace concuser
