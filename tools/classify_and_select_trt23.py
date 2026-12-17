#!/usr/bin/env python3
"""
Classificador preciso (com word-boundaries regex e pontuacao por dominio) das questoes reais
extraidas dos 43 cadernos oficiais nos 14 temas do Edital TRT-23 (Cargo 09 - Tecnico TI).
"""

import collections
import json
import pathlib
import re

BASE = pathlib.Path(
    "/home/zucchi/.gemini/antigravity-cli/brain/42fd0ed5-1137-47fd-aef0-cc76c6363ad4/scratch/real_exams"
)
RAW_PATH = BASE / "extracted_raw.json"
OUT_DIR = BASE / "selected_by_disc"
OUT_DIR.mkdir(parents=True, exist_ok=True)

DISCIPLINE_SPECS = [
    ("01_lingua_portuguesa", "Língua Portuguesa", "trt23-real-lp", "Conhecimentos Básicos"),
    ("02_matematica_rlm", "Matemática e Raciocínio Lógico", "trt23-real-rlm", "Conhecimentos Básicos"),
    ("03_nocoes_legislacao", "Noções de Legislação", "trt23-real-leg", "Conhecimentos Básicos"),
    ("04_direitos_humanos", "Noções de Direitos Humanos", "trt23-real-dh", "Conhecimentos Básicos"),
    ("05_direitos_pcd", "Noções dos Direitos das Pessoas com Deficiência", "trt23-real-pcd", "Conhecimentos Básicos"),
    ("06_gestao_pessoas", "Noções de Gestão de Pessoas", "trt23-real-gp", "Conhecimentos Básicos"),
    ("07_devops_devsecops", "DevOps e DevSecOps", "trt23-real-devops", "Conhecimentos Específicos"),
    ("08_pdpj_desenvolvimento", "Arquitetura PDPJ-Br e Desenvolvimento", "trt23-real-pdpj", "Conhecimentos Específicos"),
    ("09_infraestrutura_redes", "Infraestrutura de TI e Redes", "trt23-real-redes", "Conhecimentos Específicos"),
    ("10_nuvem_computacional", "Nuvem Computacional", "trt23-real-nuvem", "Conhecimentos Específicos"),
    ("11_backup_continuidade", "Backup, Recuperação e Continuidade", "trt23-real-bkp", "Conhecimentos Específicos"),
    ("12_seguranca_informacao", "Segurança da Informação", "trt23-real-sec", "Conhecimentos Específicos"),
    ("13_normativos_pdpj", "Normativos da PDPJ-Br", "trt23-real-norm", "Conhecimentos Específicos"),
    ("14_ingles_tecnico", "Inglês Técnico", "trt23-real-ing", "Conhecimentos Específicos"),
]

BAD_PATTERNS = [
    r"\b(figura|imagem|charge|tirinha|cartum|ilustra[çc][ãa]o|gr[áa]fico|diagrama|organograma|fluxograma|mapa)\s+(abaixo|a seguir|acima|ao lado|apresentad[ao])",
    r"\bobserve\s+(a figura|o gr[áa]fico|a imagem|o diagrama|a tabela|o quadro)",
    r"\bconforme\s+(a figura|o gr[áa]fico|a imagem|o diagrama)",
    r"\bna figura\b",
    r"\bno gr[áa]fico\b",
    r"\bna imagem\b",
]

# Weighted word-boundary regexes per discipline (strict!)
DOMAIN_RULES = {
    "Noções dos Direitos das Pessoas com Deficiência": [
        (4, r"\b13\.?146\b"),
        (4, r"\bpessoas?\s+com\s+defici[êe]ncia\b"),
        (4, r"\bestatuto\s+da\s+pessoa\s+com\s+defici[êe]ncia\b"),
        (3, r"\bavalia[çc][ãa]o\s+biopsicossocial\b"),
        (3, r"\bdesenho\s+universal\b"),
        (3, r"\badapta[çc][ãa]o\s+razo[áa]vel\b"),
        (3, r"\btecnologia\s+assistiva\b"),
        (3, r"\b(10\.?098|10\.?048|6\.?949|5\.?296)\b"),
        (3, r"\bcnj\s*n[º°]?\s*401\b"),
        (3, r"\bbarreiras?\s+(arquitet[ôo]nicas?|atitudinais?|urban[íi]sticas?|tecnol[óo]gicas?)\b"),
        (2, r"\b(libras|braille|capacitismo|atendimento\s+priorit[áa]rio)\b"),
    ],
    "Noções de Direitos Humanos": [
        (4, r"\bdireitos\s+humanos\b"),
        (4, r"\bdeclara[çc][ãa]o\s+universal\s+dos\s+direitos\s+humanos\b"),
        (4, r"\bcontrole\s+de\s+convencionalidade\b"),
        (4, r"\bpacto\s+internacional\s+dos\s+direitos\b"),
        (4, r"\bpacto\s+de\s+san\s+jos[ée]\b"),
        (4, r"\bconven[çc][ãa]o\s+americana\s+sobre\s+direitos\s+humanos\b"),
        (3, r"\b(cedaw|pidcp|pidesc|dudh)\b"),
        (3, r"\bconven[çc][ãa]o\s+(internacional\s+)?sobre\s+a\s+elimina[çc][ãa]o\b"),
        (3, r"\b(corte|comiss[ãa]o)\s+interamericana\s+de\s+direitos\s+humanos\b"),
        (3, r"\bstatus\s+supralegal\b"),
        (3, r"\btratados?\s+internacionais?\s+de\s+direitos\s+humanos\b"),
    ],
    "Normativos da PDPJ-Br": [
        (5, r"\bpdpj(-?br)?\b"),
        (5, r"\bplataforma\s+digital\s+do\s+poder\s+judici[áa]rio\b"),
        (5, r"\bmoreq-?jus\b"),
        (5, r"\bensec-?pj\b"),
        (5, r"\b(resolu[çc][ãa]o|portaria)\s+(do\s+)?cnj\s*(n[º°]?)?\s*(396|522|443|574|252|253|284|162|131|335|370|332|185|211)\b"),
        (5, r"\b(portaria|resolu[çc][ãa]o)\s+(n[º°]?\s*)?(252|253|396|522|443|574|335|370)/(202[0-5]|201\d)\b"),
        (4, r"\bprocesso\s+judicial\s+eletr[ôo]nico\b"),
        (4, r"\bpje\b"),
        (3, r"\blei\s+(n[º°]?\s*)?11\.?419\b"),
        (3, r"\bentic-?jud\b"),
    ],
    "Noções de Legislação": [
        (5, r"\b(resolu[çc][ãa]o\s+(do\s+)?cnj\s*(n[º°]?)?\s*(400|351|492))\b"),
        (5, r"\bplano\s+de\s+log[íi]stica\s+sustent[áa]vel\b"),
        (4, r"\bpol[íi]tica\s+de\s+sustentabilidade\b"),
        (4, r"\b(ass[ée]dio\s+moral|ass[ée]dio\s+sexual)\b"),
        (4, r"\b(c[óo]digo\s+de\s+[ée]tica|estatuto\s+de\s+conduta\s+[ée]tica|comiss[ãa]o\s+de\s+[ée]tica)\b"),
        (4, r"\bdecreto\s+(n[º°]?\s*)?1\.?171\b"),
        (3, r"\bregimento\s+interno\s+do\s+tribunal\b"),
        (3, r"\b(equidade\s+de\s+g[êe]nero|perspectiva\s+de\s+g[êe]nero|sustentabilidade\s+no\s+poder\s+judici[áa]rio)\b"),
        (3, r"\b[ée]tica\s+no\s+servi[çc]o\s+p[úu]blico\b"),
    ],
    "Noções de Gestão de Pessoas": [
        (4, r"\bgest[ãa]o\s+de\s+pessoas\b"),
        (4, r"\bgest[ãa]o\s+por\s+compet[êe]ncias?\b"),
        (4, r"\b(clima\s+organizacional|cultura\s+organizacional|comportamento\s+organizacional)\b"),
        (4, r"\b(avalia[çc][ãa]o\s+de\s+desempenho|gest[ãa]o\s+de\s+desempenho|feedback\s+360)\b"),
        (3, r"\b(gest[ãa]o\s+de\s+conflitos|qualidade\s+de\s+vida\s+no\s+trabalho)\b"),
        (3, r"\b(maslow|herzberg|mcgregor|likert|lideran[çc]a\s+(situacional|transformacional|autocr[áa]tica|democr[áa]tica))\b"),
        (3, r"\b(recrutamento\s+e\s+sele[çc][ãa]o|treinamento\s+e\s+desenvolvimento|capacita[çc][ãa]o\s+e\s+desenvolvimento)\b"),
        (2, r"\b(motiva[çc][ãa]o|lideran[çc]a|trabalho\s+em\s+equipe|rela[çc][õo]es\s+interpessoais)\b"),
    ],
    "DevOps e DevSecOps": [
        (5, r"\b(devops|devsecops|gitflow|gitlab|github|jenkins|gitlab-ci|ci/cd)\b"),
        (4, r"\b(git|branch|merge|pull\s+request|commit|rebase|cherry-pick)\b"),
        (4, r"\b(integra[çc][ãa]o\s+cont[íi]nua|entrega\s+cont[íi]nua|implanta[çc][ãa]o\s+cont[íi]nua|pipeline\s+de\s+deploy)\b"),
        (4, r"\b(proxy\s+reverso|ssl\s+offloading|tls\s+offloading|balanceamento\s+de\s+carga|load\s+balanc\w*)\b"),
        (4, r"\b(ansible|terraform|sonarqube|infraestrutura\s+como\s+c[óo]digo|gest[ãa]o\s+de\s+configura[çc][ãa]o)\b"),
        (3, r"\b(controle\s+de\s+vers[ãa]o|versionamento\s+de\s+c[óo]digo|reposit[óo]rio\s+git|nginx|haproxy)\b"),
    ],
    "Nuvem Computacional": [
        (5, r"\b(computa[çc][ãa]o\s+em\s+nuvem|computa[çc][ãa]o\s+na\s+nuvem|cloud\s+computing)\b"),
        (5, r"\b(iaas|paas|saas|faas|serverless)\b"),
        (4, r"\b(nuvem\s+p[úu]blica|nuvem\s+privada|nuvem\s+h[íi]brida|nuvem\s+comunit[áa]ria|multi-?cloud|multi-?tenant)\b"),
        (4, r"\b(aws|amazon\s+web\s+services|microsoft\s+azure|google\s+cloud|ec2|s3|lambda)\b"),
        (3, r"\b(elasticidade\s+r[áa]pida|provedor\s+de\s+nuvem|servi[çc]os\s+em\s+nuvem|ambiente\s+em\s+nuvem)\b"),
    ],
    "Backup, Recuperação e Continuidade": [
        (5, r"\b(backup|backups|c[óo]pia\s+de\s+seguran[çc]a|c[óo]pias\s+de\s+seguran[çc]a)\b"),
        (5, r"\b(rto|rpo)\b"),
        (5, r"\b(recupera[çc][ãa]o\s+de\s+desastres?|disaster\s+recovery|continuidade\s+de\s+neg[óo]cios?|continuidade\s+de\s+servi[çc]os?|plano\s+de\s+continuidade)\b"),
        (4, r"\b(backup\s+incremental|backup\s+diferencial|backup\s+completo|backup\s+imut[áa]vel|3-2-1|deduplica[çc][ãa]o)\b"),
        (4, r"\b(raid\s*[0156]|raid\s*10|toler[âa]ncia\s+a\s+falhas|alta\s+disponibilidade|failover|hot\s+site|cold\s+site|warm\s+site)\b"),
        (3, r"\b(replica[çc][ãa]o\s+de\s+dados|snapshot|pol[íi]tica\s+de\s+reten[çc][ãa]o)\b"),
    ],
    "Segurança da Informação": [
        (5, r"\b(iso/?iec\s*2700[125]|27001|27002|27005|cis\s+controls)\b"),
        (5, r"\b(lgpd|13\.?709/2018|lei\s+geral\s+de\s+prote[çc][ãa]o\s+de\s+dados)\b"),
        (4, r"\b(firewall|ids|ips|waf|siem|utm|dmz|nac|antiv[íi]rus|antispam|sniffer|honeypot)\b"),
        (4, r"\b(criptografia|assinatura\s+digital|certificado\s+digital|icp-?brasil|pki|hash|sha-?256|aes|rsa|hmac)\b"),
        (4, r"\b(phishing|ransomware|malware|trojan|rootkit|spyware|keylogger|worm|botnet|ddos|spoofing|backdoor)\b"),
        (4, r"\b(owasp|sql\s+injection|xss|cross-site|csrf|tls\s*1\.[23]|ssl|vpn-?ssl|zero\s+trust)\b"),
        (4, r"\b(rbac|mfa|autentica[çc][ãa]o\s+de\s+dois\s+fatores|irretratabilidade|n[ãa]o-?rep[úu]dio)\b"),
        (3, r"\b(seguran[çc]a\s+da\s+informa[çc][ãa]o|seguran[çc]a\s+cibern[ée]tica|confidencialidade|integridade|vulnerabilidades?)\b"),
    ],
    "Infraestrutura de TI e Redes": [
        (5, r"\b(modelo\s+osi|tcp/ip|ipv4|ipv6|cidr|sub-?rede|m[áa]scara\s+de\s+(sub-?)?rede)\b"),
        (5, r"\b(vlan|802\.1q|802\.11\w*|wi-?fi\s*6\w*|wpa2|wpa3|eap|ipsec|nat)\b"),
        (4, r"\b(switch|switches|roteador|roteadores|gateway|bridge|hub|repetidor)\b"),
        (4, r"\b(fibra\s+[óo]ptica|monomodo|multimodo|cabeamento\s+estruturado|par\s+tran[çc]ado|cat\s*[56])\b"),
        (4, r"\b(dns|dhcp|bgp|ospf|rip|arp|icmp|snmp|radius|aaa|stp|spanning\s+tree|ethernet)\b"),
        (4, r"\b(camada\s+de\s+(rede|transporte|enlace|aplica[çc][ãa]o|f[íi]sica|sess[ãa]o))\b"),
        (3, r"\b(tcp|udp|pacote\s+ip|roteamento|endere[çc]amento\s+ip|topologia\s+de\s+rede)\b"),
    ],
    "Arquitetura PDPJ-Br e Desenvolvimento": [
        (5, r"\b(spring\s+boot|spring\s+cloud|spring\s+framework|jakarta\s+ee|eureka|zuul|mapstruct|hibernate|envers|flyway)\b"),
        (5, r"\b(oauth\s*2\.?0|keycloak|single\s+sign-?on|sso|jwt|json\s+web\s+token|openapi|swagger)\b"),
        (5, r"\b(rabbitmq|webhook|webhooks|message\s+broker|mensageria|kafka|microsservi[çc]os?|service\s+discovery|api\s+gateway)\b"),
        (5, r"\b(docker|kubernetes|k8s|rancher|cont[êe]iner|containers?|wildfly|jboss|elasticsearch|logstash|kibana)\b"),
        (4, r"\b(java|jvm|jpa|postgresql|h2\s+database|rest|restful|json|api\s+rest|http\s+(get|post|put|delete|patch))\b"),
        (3, r"\b(sql|select\s+|create\s+table|chave\s+prim[áa]ria|chave\s+estrangeira|normaliza[çc][ãa]o|sgbd|transa[çc][ãa]o\s+acid)\b"),
        (3, r"\b(orienta[çc][ãa]o\s+a\s+objetos|polimorfismo|heran[çc]a|encapsulamento|padr[õo]es\s+de\s+projeto|design\s+patterns)\b"),
    ],
}

COMPILED_RULES = {
    disc: [(w, re.compile(pat, re.I)) for w, pat in rules]
    for disc, rules in DOMAIN_RULES.items()
}

# Explicit non-syllabus law subjects (so Direito Penal / Civil / 8.112 / CLT / Tributario never leak into TI)
OFF_SYLLABUS_LAW_RX = re.compile(
    r"\b(lei\s+n[º°]?\s*8\.?112|processo\s+administrativo\s+disciplinar|aposentadoria\s+por\s+invalidez|"
    r"recurso\s+ordin[áa]rio|reclama[çc][ãa]o\s+trabalhista|clt|c[óo]digo\s+penal|c[óo]digo\s+civil|"
    r"c[óo]digo\s+de\s+processo\s+civil|c[óo]digo\s+tribut[áa]rio|licita[çc][ãa]o|14\.?133|improbidade\s+administrativa|"
    r"aux[íi]lio-?moradia|est[áa]gio\s+probat[óo]rio|vac[âa]ncia|recondu[çc][ãa]o|reintegra[çc][ãa]o|"
    r"mandado\s+de\s+seguran[çc]a|habeas\s+corpus|a[çc][ãa]o\s+direta\s+de\s+inconstitucionalidade|inquerito\s+policial|"
    r"pris[ãa]o\s+preventiva|crime\s+de\s+peculato|contrato\s+de\s+trabalho|aviso\s+pr[ée]vio|fgts|f[ée]rias\s+do\s+empregado)\b",
    re.I,
)


def is_clean_text_question(q: dict) -> bool:
    stmt = q["statement"].strip()
    if len(stmt) < 35 or len(stmt) > 2600:
        return False
    low = stmt.lower()
    for pat in BAD_PATTERNS:
        if re.search(pat, low):
            return False
    if (
        not q.get("support_text")
        and re.search(
            r"\b(no texto acima|do texto acima|texto i\b|texto ii\b|texto 1\b|texto 2\b|referente ao texto|com base no texto)\b",
            low,
        )
        and len(stmt) < 420
    ):
        return False
    alts = q.get("alternatives", {})
    if len(alts) != 5:
        return False
    for k in "ABCDE":
        v = alts.get(k, "").strip()
        if not v or len(v) > 900:
            return False
    return True


def classify(q: dict) -> str:
    sec = q.get("section", "").strip()
    sec_low = sec.lower()
    stmt = q["statement"]
    alts_txt = " ".join(q["alternatives"].values())
    full_txt = f"{stmt}\n{alts_txt}"

    # 1. Explicit section headers for Basic subjects
    if sec_low in ("língua inglesa", "inglês", "inglês técnico"):
        return "Inglês Técnico"
    if re.search(r"\b(according to the text|in the text|the word|the sentence|the author|in paragraph|the passage|choose the option)\b", full_txt, re.I):
        return "Inglês Técnico"

    if sec_low in ("língua portuguesa", "português"):
        return "Língua Portuguesa"

    if any(k in sec_low for k in ("raciocínio lógico", "matemática", "estatística")):
        return "Matemática e Raciocínio Lógico"

    # 2. Score against all 11 remaining domain rule sets (statement weighted 2x over alternatives!)
    scores = {}
    for disc, rules in COMPILED_RULES.items():
        score = 0
        for weight, rx in rules:
            in_stmt = bool(rx.search(stmt))
            in_alts = bool(rx.search(alts_txt))
            if in_stmt:
                score += weight * 2
            elif in_alts:
                score += max(1, weight - 2)
        if score > 0:
            scores[disc] = score

    # Boost if section explicitly names Direitos Humanos or Gestão de Pessoas
    if "direitos humanos" in sec_low:
        scores["Noções de Direitos Humanos"] = scores.get("Noções de Direitos Humanos", 0) + 8
    if "gestão de pessoas" in sec_low:
        scores["Noções de Gestão de Pessoas"] = scores.get("Noções de Gestão de Pessoas", 0) + 8
    if "ética" in sec_low or "sustentabilidade" in sec_low or "legislação" in sec_low:
        if scores.get("Noções de Legislação", 0) > 0:
            scores["Noções de Legislação"] += 4

    if not scores:
        return "OUTROS"

    best_disc, best_score = max(scores.items(), key=lambda kv: kv[1])

    # Require strong match (>= 6) so stray single alternative mentions never misclassify
    if best_score < 6:
        return "OUTROS"

    # Filter out off-syllabus general law questions that accidentally matched a minor word in a TI/Leg domain
    if best_disc not in ("Noções de Direitos Humanos", "Noções dos Direitos das Pessoas com Deficiência", "Noções de Legislação", "Normativos da PDPJ-Br"):
        if OFF_SYLLABUS_LAW_RX.search(full_txt) and best_score < 8:
            return "OUTROS"
    elif best_disc == "Noções de Legislação":
        if OFF_SYLLABUS_LAW_RX.search(full_txt) and best_score < 5:
            return "OUTROS"

    return best_disc


def priority_score(q: dict) -> tuple:
    org = q["orgao"].upper()
    is_trt = 1 if org.startswith("TRT") else 0
    is_jud = 1 if (org.startswith("TRT") or org.startswith("TJ") or org.startswith("TRF")) else 0
    has_no_support_dep = 1 if not q.get("support_text") else 0
    return (is_trt, is_jud, q["year"], has_no_support_dep, -q["number"])


def main() -> int:
    raw = json.loads(RAW_PATH.read_text(encoding="utf-8"))
    by_disc = collections.defaultdict(list)
    skipped_dirty = 0

    for q in raw:
        if not is_clean_text_question(q):
            skipped_dirty += 1
            continue
        disc = classify(q)
        if disc == "OUTROS":
            continue
        by_disc[disc].append(q)

    print(f"Total bruto: {len(raw)} | Filtrados (imagem/texto truncado): {skipped_dirty}\n")
    print(f"{'Disciplina':48s} | {'Disponivel':10s} | {'Selecionado':11s}")
    print("-" * 78)

    total_selected = 0
    for slug, disc_name, key_prefix, bloco in DISCIPLINE_SPECS:
        pool = by_disc.get(disc_name, [])
        pool.sort(key=priority_score, reverse=True)
        selected = pool[:30]
        total_selected += len(selected)

        out_path = OUT_DIR / f"{slug}.json"
        out_path.write_text(
            json.dumps(
                {
                    "slug": slug,
                    "discipline": disc_name,
                    "key_prefix": key_prefix,
                    "bloco": bloco,
                    "available_real_count": len(pool),
                    "questions": selected,
                },
                ensure_ascii=False,
                indent=2,
            ),
            encoding="utf-8",
        )
        status = "OK" if len(selected) >= 30 else f"FALTA {30 - len(selected)}"
        print(f"{disc_name:48s} | {len(pool):10d} | {len(selected):3d} ({status})")

    print("-" * 78)
    print(f"TOTAL SELECIONADO (100% REAL): {total_selected} questoes")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
