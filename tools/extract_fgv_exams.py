#!/usr/bin/env python3
"""
Extrator de questoes reais de cadernos PDF + gabaritos definitivos (padrao FGV 2 colunas)
usando pdftotext -bbox para preservar 100% da ordem de leitura das colunas.
"""

import html
import json
import pathlib
import re
import subprocess
import sys
import xml.etree.ElementTree as ET
from typing import Dict, List, Optional, Tuple


def extract_columns_text(pdf_path: pathlib.Path, skip_first_page: bool = True) -> List[str]:
    """Extrai linhas em ordem exata de leitura (coluna esquerda -> coluna direita por pagina)."""
    proc = subprocess.run(
        ["pdftotext", "-bbox", str(pdf_path), "-"],
        capture_output=True,
        text=True,
        check=True,
    )
    xml_text = proc.stdout
    m_doc = re.search(r"<doc>.*</doc>", xml_text, re.S)
    if not m_doc:
        raise ValueError(f"Sem bloco <doc> em {pdf_path.name}")
    doc_xml = re.sub(r"[\x00-\x08\x0b\x0c\x0e-\x1f]", "", m_doc.group(0))
    root = ET.fromstring(doc_xml)

    all_lines: List[str] = []
    pages = root.findall(".//page")
    for p_idx, page in enumerate(pages, start=1):
        if skip_first_page and p_idx == 1:
            continue
        width = float(page.attrib.get("width", "595.32"))
        height = float(page.attrib.get("height", "841.92"))
        mid_x = width * 0.495

        left_words = []
        right_words = []
        for w in page.findall("word"):
            text = (w.text or "").strip()
            if not text:
                continue
            xmin = float(w.attrib["xMin"])
            ymin = float(w.attrib["yMin"])
            xmax = float(w.attrib["xMax"])
            # Ignore running header & footer
            if ymin < 48.0 or ymin > (height - 46.0):
                continue
            if xmin < mid_x:
                left_words.append((ymin, xmin, xmax, text))
            else:
                right_words.append((ymin, xmin, xmax, text))

        for col_words in (left_words, right_words):
            if not col_words:
                continue
            col_words.sort(key=lambda t: (round(t[0] / 3.0), t[1]))
            lines_grouped: List[List[Tuple[float, float, float, str]]] = []
            for word in col_words:
                if not lines_grouped or abs(word[0] - lines_grouped[-1][0][0]) > 3.8:
                    lines_grouped.append([word])
                else:
                    lines_grouped[-1].append(word)
            for grp in lines_grouped:
                grp.sort(key=lambda t: t[1])
                line = " ".join(w[3] for w in grp).strip()
                if line:
                    all_lines.append(line)

    return all_lines


def parse_gabarito(gab_txt_path: pathlib.Path, header_pattern: str, occurrence: int = 1) -> Dict[int, str]:
    """Extrai mapa {num_questao: 'A'..'E' ou '*'} a partir da secao correspondente do gabarito definitivo."""
    lines = gab_txt_path.read_text(encoding="utf-8", errors="ignore").splitlines()
    rx = re.compile(header_pattern, re.I)

    start_idx = -1
    seen_hits = 0
    for i, line in enumerate(lines):
        if rx.search(line):
            seen_hits += 1
            if seen_hits == occurrence:
                start_idx = i + 1
                break
    if start_idx < 0:
        raise ValueError(f"Secao '{header_pattern}' (occ={occurrence}) nao encontrada em {gab_txt_path.name}")

    answers: Dict[int, str] = {}
    pending_nums: List[int] = []
    for line in lines[start_idx:]:
        s = line.strip()
        if not s:
            continue
        if re.search(r"quest[aã]o\s+anulada", s, re.I) or re.search(r"TIPO\s*[234]|-\s*[234](\s+-\s+Turno|\s*$)", s, re.I):
            if answers:
                break
            continue
        if re.search(r"P[áa]gina\s+\d+|TRIBUNAL|CONCURSO|GABARITO|DATAPREV|EMPRESA", s, re.I):
            if answers and len(answers) >= 50:
                break
            continue

        tokens = s.split()
        if all(t.isdigit() for t in tokens) and len(tokens) >= 5:
            pending_nums = [int(t) for t in tokens]
        elif pending_nums and all(re.fullmatch(r"[A-E\*]|ANULADA|X", t, re.I) for t in tokens):
            if len(tokens) == len(pending_nums):
                for n, ans in zip(pending_nums, tokens):
                    ans_u = ans.upper()
                    answers[n] = "*" if ans_u in ("*", "ANULADA", "X") else ans_u
                pending_nums = []
        elif answers and len(s) > 20 and not any(c.isdigit() for c in tokens[:2]):
            # Hit next cargo section header
            break

    return answers


def is_noise_line(line: str) -> bool:
    low = line.lower()
    noise_patterns = [
        r"^tipo\s+(branca|verde|amarela|azul|\d)",
        r"^fgv\s+conhecimento$",
        r"^tribunal regional do trabalho",
        r"^tribunal de justi[cç]a",
        r"^dataprev\s*$",
        r"^prova objetiva",
        r"^folha de rascunho",
        r"^realiza[cç][aã]o$",
    ]
    return any(re.search(p, low) for p in noise_patterns)


def is_section_heading(line: str) -> bool:
    s = line.strip()
    if len(s) > 75 or len(s) < 4:
        return False
    headings = [
        "Língua Portuguesa",
        "Raciocínio Lógico",
        "Matemática",
        "Conhecimentos Básicos",
        "Conhecimentos Gerais",
        "Conhecimentos Específicos",
        "Legislação",
        "Noções de Direito",
        "Direitos Humanos",
        "Direito Constitucional",
        "Direito Administrativo",
        "Direito do Trabalho",
        "Língua Inglesa",
        "Inglês",
        "Gestão",
        "Tecnologia da Informação",
        "Segurança da Informação",
        "Segurança Cibernética",
        "Infraestrutura",
        "Banco de Dados",
        "Engenharia de Software",
        "Arquitetura",
        "Ética",
        "Sustentabilidade",
        "Acessibilidade",
    ]
    return any(s.lower().startswith(h.lower()) for h in headings)


def parse_exam_questions(lines: List[str], max_q: int) -> List[dict]:
    """Segmenta as questoes numeradas 1..max_q e suas 5 alternativas (A)..(E)."""
    cleaned: List[str] = [l for l in lines if not is_noise_line(l)]

    # Locate sequential question start markers: standalone integer line matching expected next qnum
    q_starts: List[Tuple[int, int, str]] = []  # (line_idx, qnum, current_section)
    current_section = ""
    expected = 1

    # Also track any shared text block appearing right before a question
    for idx, line in enumerate(cleaned):
        if is_section_heading(line):
            current_section = line.strip()
            continue

        m_exact = re.fullmatch(r"(\d{1,2})", line.strip())
        if m_exact:
            num = int(m_exact.group(1))
            if expected <= num <= min(max_q, expected + 3):
                # Look ahead within next 45 lines for "(A)" to confirm this is really a question number
                window = "\n".join(cleaned[idx + 1 : min(len(cleaned), idx + 55)])
                if "(A)" in window and "(B)" in window:
                    q_starts.append((idx, num, current_section))
                    expected = num + 1

    questions: List[dict] = []
    last_shared_text = ""

    for i, (start_idx, qnum, section) in enumerate(q_starts):
        end_idx = q_starts[i + 1][0] if i + 1 < len(q_starts) else len(cleaned)
        block_lines = cleaned[start_idx + 1 : end_idx]

        # Check if block ends with a new section heading or shared "Texto..." for the NEXT question
        trimmed_block = list(block_lines)
        next_shared_lines: List[str] = []
        # Find where "(E)" starts and where the last option ends
        e_idx = -1
        for bi, bl in enumerate(trimmed_block):
            if re.match(r"^\(E\)\s*", bl):
                e_idx = bi
        if e_idx >= 0:
            # Look after option E for section headers or "Texto I / Texto II / Leia o texto..."
            for bi in range(e_idx + 1, len(trimmed_block)):
                bl = trimmed_block[bi]
                if is_section_heading(bl) or re.match(r"^(Texto\s+[IVX\d]+|TEXTO\s+[IVX\d]+|Leia o texto|Read the text|TEXT\s+[IVX\d]+)", bl):
                    next_shared_lines = trimmed_block[bi:]
                    trimmed_block = trimmed_block[:bi]
                    break

        # Capture text before Q1 as initial shared text
        if i == 0 and start_idx > 0:
            pre_lines = [l for l in cleaned[:start_idx] if not is_section_heading(l)]
            pre_text = "\n".join(pre_lines).strip()
            if len(pre_text) > 120:
                last_shared_text = pre_text

        # Split statement and options (A)..(E)
        stmt_lines: List[str] = []
        opts: Dict[str, List[str]] = {}
        cur_opt: Optional[str] = None

        for bl in trimmed_block:
            m_opt = re.match(r"^\(([A-E])\)\s*(.*)$", bl)
            if m_opt:
                cur_opt = m_opt.group(1)
                opts[cur_opt] = [m_opt.group(2).strip()] if m_opt.group(2).strip() else []
            elif cur_opt is not None:
                opts[cur_opt].append(bl)
            else:
                stmt_lines.append(bl)

        if len(opts) == 5 and all(k in opts for k in "ABCDE"):
            stmt_text = "\n".join(stmt_lines).strip()
            # Attach shared text if question references "texto" / "text" / "acima" and doesn't already include it
            support_text = ""
            if last_shared_text and re.search(
                r"\b(texto|text|passage|excerpt|acima|fragmento|par[áa]grafo)\b", stmt_text, re.I
            ):
                if len(stmt_text) < 900:
                    support_text = last_shared_text

            questions.append(
                {
                    "number": qnum,
                    "section": section,
                    "support_text": support_text,
                    "statement": stmt_text,
                    "alternatives": {k: " ".join(opts[k]).strip() for k in "ABCDE"},
                }
            )

        if next_shared_lines:
            cand = "\n".join(l for l in next_shared_lines if not is_section_heading(l)).strip()
            if len(cand) > 120:
                last_shared_text = cand
            elif any(is_section_heading(l) for l in next_shared_lines):
                last_shared_text = ""

    return questions


def main() -> int:
    base = pathlib.Path(
        "/home/zucchi/.gemini/antigravity-cli/brain/42fd0ed5-1137-47fd-aef0-cc76c6363ad4/scratch/real_exams"
    )
    pdf_dir = base / "pdfs"
    txt_dir = base / "txt"

    exam_specs = [
        {
            "id": "trt24_2025_tec_ti",
            "pdf": "trt24_2025_tec_ti.pdf",
            "gab": "trt24_2025_gab_geral.txt",
            "gab_rx": r"T[ée]cnico Judici[áa]rio\s*-\s*[ÁA]rea Apoio Especializado\s*-\s*Tecnologia da Informa[çc][ãa]o\s*-\s*TIPO 1",
            "banca": "FGV",
            "orgao": "TRT-24",
            "cargo": "Técnico Judiciário – TI",
            "year": 2025,
            "max_q": 60,
        },
        {
            "id": "trt24_2025_ana_ti",
            "pdf": "trt24_2025_ana_ti.pdf",
            "gab": "trt24_2025_gab_ana.txt",
            "gab_rx": r"Analista Judici[áa]rio\s*-\s*[ÁA]rea Apoio Especializado\s*[–-]\s*Tecnologia da Informa[çc][ãa]o\s*-\s*1\b",
            "banca": "FGV",
            "orgao": "TRT-24",
            "cargo": "Analista Judiciário – TI",
            "year": 2025,
            "max_q": 60,
        },
        {
            "id": "trt16_2022_tec_ti",
            "pdf": "trt16_2022_tec_ti.pdf",
            "gab": "trt16_2022_gab.txt",
            "gab_rx": r"T[ée]cnico Judici[áa]rio\s*-\s*Apoio Especializado\s*-\s*Tecnologia da Informa[çc][ãa]o\s*[–-]\s*TIPO 1",
            "banca": "FGV",
            "orgao": "TRT-16",
            "cargo": "Técnico Judiciário – TI",
            "year": 2022,
            "max_q": 70,
        },
        {
            "id": "trt16_2022_ana_ti",
            "pdf": "trt16_2022_ana_ti.pdf",
            "gab": "trt16_2022_gab.txt",
            "gab_rx": r"Analista Judici[áa]rio\s*-\s*Apoio Especializado\s*-\s*Tecnologia da Informa[çc][ãa]o\s*[–-]\s*TIPO 1",
            "banca": "FGV",
            "orgao": "TRT-16",
            "cargo": "Analista Judiciário – TI",
            "year": 2022,
            "max_q": 80,
        },
        {
            "id": "trt13_2022_tec_ti",
            "pdf": "trt13_2022_tec_ti.pdf",
            "gab": "trt13_2022_gab.txt",
            "gab_rx": r"T[ée]cnico Judici[áa]rio\s*-\s*Tecnologia da Informa[çc][ãa]o\s*-\s*TIPO 1",
            "banca": "FGV",
            "orgao": "TRT-13",
            "cargo": "Técnico Judiciário – TI",
            "year": 2022,
            "max_q": 60,
        },
        {
            "id": "trt13_2022_ana_ti",
            "pdf": "trt13_2022_ana_ti.pdf",
            "gab": "trt13_2022_gab.txt",
            "gab_rx": r"Analista Judici[áa]rio\s*-\s*Tecnologia da Informa[çc][ãa]o\s*-\s*TIPO 1",
            "banca": "FGV",
            "orgao": "TRT-13",
            "cargo": "Analista Judiciário – TI",
            "year": 2022,
            "max_q": 70,
        },
        {
            "id": "tjdft_2022_ana_sistemas",
            "pdf": "tjdft_2022_ana_sistemas.pdf",
            "gab": "tjdft_2022_gab.txt",
            "gab_rx": r"Analista Judici[áa]rio\s*-\s*An[áa]lise de Sistemas\s*[–-]\s*Tipo 1",
            "banca": "FGV",
            "orgao": "TJDFT",
            "cargo": "Analista Judiciário – Análise de Sistemas",
            "year": 2022,
            "max_q": 60,
        },
        {
            "id": "tjdft_2022_ana_seguranca",
            "pdf": "tjdft_2022_ana_seguranca.pdf",
            "gab": "tjdft_2022_gab.txt",
            "gab_rx": r"Analista Judici[áa]rio\s*-\s*Seguran[çc]a da Informa[çc][ãa]o\s*[–-]\s*Tipo 1",
            "banca": "FGV",
            "orgao": "TJDFT",
            "cargo": "Analista Judiciário – Segurança da Informação",
            "year": 2022,
            "max_q": 60,
        },
        {
            "id": "tjdft_2022_ana_suporte",
            "pdf": "tjdft_2022_ana_suporte.pdf",
            "gab": "tjdft_2022_gab.txt",
            "gab_rx": r"Analista Judici[áa]rio\s*-\s*Suporte em Tecnologia da Informa[çc][ãa]o\s*[–-]\s*Tipo 1",
            "banca": "FGV",
            "orgao": "TJDFT",
            "cargo": "Analista Judiciário – Suporte em TI",
            "year": 2022,
            "max_q": 60,
        },
        {
            "id": "dataprev_2024_arquitetura",
            "pdf": "dataprev_2024_arquitetura.pdf",
            "gab": "dataprev_2024_gab.txt",
            "gab_rx": r"Arquitetura,\s*Engenharia e Sustenta[çc][ãa]o Tecnol[óo]gica\s*-\s*TIPO 1",
            "banca": "FGV",
            "orgao": "DATAPREV",
            "cargo": "Analista de TI – Arquitetura e Sustentação",
            "year": 2024,
            "max_q": 70,
        },
        {
            "id": "dataprev_2024_dev",
            "pdf": "dataprev_2024_dev.pdf",
            "gab": "dataprev_2024_gab.txt",
            "gab_rx": r"Desenvolvimento de Software\s*-\s*TIPO 1",
            "banca": "FGV",
            "orgao": "DATAPREV",
            "cargo": "Analista de TI – Desenvolvimento de Software",
            "year": 2024,
            "max_q": 70,
        },
        {
            "id": "dataprev_2024_seguranca",
            "pdf": "dataprev_2024_seguranca.pdf",
            "gab": "dataprev_2024_gab.txt",
            "gab_rx": r"Seguran[çc]a Cibern[ée]tica e Prote[çc][ãa]o de Dados\s*-\s*TIPO 1",
            "banca": "FGV",
            "orgao": "DATAPREV",
            "cargo": "Analista de TI – Segurança Cibernética",
            "year": 2024,
            "max_q": 70,
        },
        # --- Batch 2: 2024-2026 exams ---
        {
            "id": "mpu_2025_dev",
            "pdf": "mpu_2025_dev.pdf",
            "gab": "mpu_2025_gab.txt",
            "gab_rx": r"Analista do MPU\s*-\s*Desenvolvimento de Sistemas\s*-\s*1\b",
            "banca": "FGV",
            "orgao": "MPU",
            "cargo": "Analista do MPU – Desenvolvimento de Sistemas",
            "year": 2025,
            "max_q": 80,
        },
        {
            "id": "mpu_2025_perito_tic",
            "pdf": "mpu_2025_perito_tic.pdf",
            "gab": "mpu_2025_gab.txt",
            "gab_rx": r"Analista do MPU\s*-\s*Perito em Tecnologia da Informa[çc][ãa]o e Comunica[çc][ãa]o\s*-\s*1\b",
            "banca": "FGV",
            "orgao": "MPU",
            "cargo": "Analista do MPU – Perito em TIC",
            "year": 2025,
            "max_q": 80,
        },
        {
            "id": "mpu_2025_infra",
            "pdf": "mpu_2025_infra.pdf",
            "gab": "mpu_2025_gab.txt",
            "gab_rx": r"Analista do MPU\s*-\s*Suporte e Infraestrutura\s*-\s*1\b",
            "banca": "FGV",
            "orgao": "MPU",
            "cargo": "Analista do MPU – Suporte e Infraestrutura",
            "year": 2025,
            "max_q": 80,
        },
        {
            "id": "mpu_2025_tec_adm",
            "pdf": "mpu_2025_tec_adm.pdf",
            "gab": "mpu_2025_gab.txt",
            "gab_rx": r"T[ée]cnico do MPU\s*-\s*Administra[çc][ãa]o\s*-\s*1\b",
            "banca": "FGV",
            "orgao": "MPU",
            "cargo": "Técnico do MPU – Administração",
            "year": 2025,
            "max_q": 80,
        },
        {
            "id": "dataprev_2026_arquitetura",
            "pdf": "dataprev_2026_arquitetura.pdf",
            "gab": "dataprev_2026_gab.txt",
            "gab_rx": r"Arquitetura,\s*Engenharia e Sustenta[çc][ãa]o Tecnol[óo]gica\s*-\s*1\b",
            "banca": "FGV",
            "orgao": "DATAPREV",
            "cargo": "Analista de TI – Arquitetura e Sustentação",
            "year": 2026,
            "max_q": 80,
        },
        {
            "id": "dataprev_2026_dev",
            "pdf": "dataprev_2026_dev.pdf",
            "gab": "dataprev_2026_gab.txt",
            "gab_rx": r"Desenvolvimento de Software\s*-\s*1\b",
            "banca": "FGV",
            "orgao": "DATAPREV",
            "cargo": "Analista de TI – Desenvolvimento de Software",
            "year": 2026,
            "max_q": 80,
        },
        {
            "id": "dataprev_2026_seguranca",
            "pdf": "dataprev_2026_seguranca.pdf",
            "gab": "dataprev_2026_gab.txt",
            "gab_rx": r"Seguran[çc]a Cibern[ée]tica e Prote[çc][ãa]o de Dados\s*-\s*1\b",
            "banca": "FGV",
            "orgao": "DATAPREV",
            "cargo": "Analista de TI – Segurança Cibernética",
            "year": 2026,
            "max_q": 80,
        },
        {
            "id": "mprj_2025_ana_ti",
            "pdf": "mprj_2025_ana_ti.pdf",
            "gab": "mprj_2025_gab_ana.txt",
            "gab_rx": r"Analista do Minist[ée]rio P[úu]blico\s*-\s*[ÁA]rea Administrativa\s*-\s*Tecnologia da Informa[çc][ãa]o\s*-\s*1\b",
            "banca": "FGV",
            "orgao": "MP-RJ",
            "cargo": "Analista MP-RJ – TI",
            "year": 2025,
            "max_q": 80,
        },
        {
            "id": "mprj_2025_ana_adm",
            "pdf": "mprj_2025_ana_adm.pdf",
            "gab": "mprj_2025_gab_ana.txt",
            "gab_rx": r"Analista do Minist[ée]rio P[úu]blico\s*-\s*[ÁA]rea Administrativa\s*-\s*1\b",
            "banca": "FGV",
            "orgao": "MP-RJ",
            "cargo": "Analista MP-RJ – Administrativa",
            "year": 2025,
            "max_q": 80,
        },
        {
            "id": "tcepe_2025_ana_ti",
            "pdf": "tcepe_2025_ana_ti.pdf",
            "gab": "tcepe_2025_gab.txt",
            "gab_rx": r"Analista de Controle Externo\s*-\s*Tecnologia da Informa[çc][ãa]o\s*-\s*1\b",
            "banca": "FGV",
            "orgao": "TCE-PE",
            "cargo": "Analista de Controle Externo – TI",
            "year": 2025,
            "max_q": 80,
        },
        {
            "id": "tcepe_2025_aud_ti",
            "pdf": "tcepe_2025_aud_ti.pdf",
            "gab": "tcepe_2025_gab.txt",
            "gab_rx": r"Auditor de Controle Externo\s*-\s*Tecnologia da Informa[çc][ãa]o\s*-\s*1\b",
            "banca": "FGV",
            "orgao": "TCE-PE",
            "cargo": "Auditor de Controle Externo – TI",
            "year": 2025,
            "max_q": 80,
        },
        {
            "id": "tcepe_2025_adm",
            "pdf": "tcepe_2025_adm.pdf",
            "gab": "tcepe_2025_gab.txt",
            "gab_rx": r"Analista de Gest[ãa]o\s*-\s*Administra[çc][ãa]o\s*-\s*1\b",
            "banca": "FGV",
            "orgao": "TCE-PE",
            "cargo": "Analista de Gestão – Administração",
            "year": 2025,
            "max_q": 80,
        },
        {
            "id": "trt24_2025_tec_adm",
            "pdf": "trt24_2025_tec_adm.pdf",
            "gab": "trt24_2025_gab_geral.txt",
            "gab_rx": r"T[ée]cnico Judici[áa]rio\s*-\s*[ÁA]rea Administrativa\s*-\s*TIPO 1",
            "banca": "FGV",
            "orgao": "TRT-24",
            "cargo": "Técnico Judiciário – Administrativa",
            "year": 2025,
            "max_q": 60,
        },
        {
            "id": "trt13_2022_tec_adm",
            "pdf": "trt13_2022_tec_adm.pdf",
            "gab": "trt13_2022_gab.txt",
            "gab_rx": r"T[ée]cnico Judici[áa]rio\s*-\s*Administrativa\s*-\s*TIPO 1",
            "banca": "FGV",
            "orgao": "TRT-13",
            "cargo": "Técnico Judiciário – Administrativa",
            "year": 2022,
            "max_q": 60,
        },
        {
            "id": "trt16_2022_ana_adm",
            "pdf": "trt16_2022_ana_adm.pdf",
            "gab": "trt16_2022_gab.txt",
            "gab_rx": r"Analista Judici[áa]rio\s*-\s*Administrativa\s*[–-]\s*TIPO 1",
            "banca": "FGV",
            "orgao": "TRT-16",
            "cargo": "Analista Judiciário – Administrativa",
            "year": 2022,
            "max_q": 80,
        },
        {
            "id": "tjmt_2024_ana_adm",
            "pdf": "tjmt_2024_ana_adm.pdf",
            "gab": "tjmt_2024_gab.txt",
            "gab_rx": r"Analista Judici[áa]rio\s*-\s*Administra[çc][ãa]o\s*-\s*TIPO 1",
            "banca": "FGV",
            "orgao": "TJ-MT",
            "cargo": "Analista Judiciário – Administração",
            "year": 2024,
            "max_q": 80,
        },
        {
            "id": "tjmt_2024_ana_ti",
            "pdf": "tjmt_2024_ana_ti.pdf",
            "gab": "tjmt_2024_gab.txt",
            "gab_rx": r"Analista Judici[áa]rio\s*-\s*Tecnologia da Informa[çc][ãa]o\s*-\s*TIPO 1",
            "banca": "FGV",
            "orgao": "TJ-MT",
            "cargo": "Analista Judiciário – TI",
            "year": 2024,
            "max_q": 80,
        },
        {
            "id": "cgu_2022_affc_ti",
            "pdf": "cgu_2022_affc_ti.pdf",
            "gab": "cgu_2022_gab.txt",
            "gab_rx": r"Auditor Federal de Finan[çc]as e Controle\s*-\s*Tecnologia da Informa[çc][ãa]o\s*[–-]\s*Tipo 1",
            "gab_occ": 2,
            "banca": "FGV",
            "orgao": "CGU",
            "cargo": "Auditor Federal – Tecnologia da Informação",
            "year": 2022,
            "max_q": 80,
        },
        {
            "id": "dpero_2025_tec_inf",
            "pdf": "dpero_2025_tec_inf.pdf",
            "gab": "dpero_2025_gab.txt",
            "gab_rx": r"T[ée]cnico em Inform[áa]tica\s*-\s*Classe A\s*-\s*Prova Tipo 1",
            "banca": "FGV",
            "orgao": "DPE-RO",
            "cargo": "Técnico em Informática",
            "year": 2025,
            "max_q": 70,
        },
        {
            "id": "dpero_2025_ana_adm",
            "pdf": "dpero_2025_ana_adm.pdf",
            "gab": "dpero_2025_gab.txt",
            "gab_rx": r"Analista em Administra[çc][ãa]o\s*-\s*Classe A\s*-\s*Prova Tipo 1",
            "banca": "FGV",
            "orgao": "DPE-RO",
            "cargo": "Analista em Administração",
            "year": 2025,
            "max_q": 70,
        },
        {
            "id": "dpero_2025_ana_jur",
            "pdf": "dpero_2025_ana_jur.pdf",
            "gab": "dpero_2025_gab.txt",
            "gab_rx": r"Analista Jur[íi]dico\s*-\s*Classe A\s*-\s*Prova Tipo 1",
            "banca": "FGV",
            "orgao": "DPE-RO",
            "cargo": "Analista Jurídico",
            "year": 2025,
            "max_q": 70,
        },
        {
            "id": "dpepe_defensor",
            "pdf": "dpepe_defensor.pdf",
            "gab": "dpepe_gab.txt",
            "gab_rx": r"Defensor P[úu]blico\s*-\s*1\b",
            "banca": "FGV",
            "orgao": "DPE-PE",
            "cargo": "Defensor Público",
            "year": 2024,
            "max_q": 100,
        },
        {
            "id": "dpero_2025_ana_sistemas",
            "pdf": "dpero_2025_ana_sistemas.pdf",
            "gab": "dpero_2025_gab.txt",
            "gab_rx": r"Analista de Sistemas\s*-\s*Classe B\s*-\s*Prova Tipo 1",
            "banca": "FGV",
            "orgao": "DPE-RO",
            "cargo": "Analista de Sistemas",
            "year": 2025,
            "max_q": 70,
        },
        {
            "id": "dpero_2025_ana_prog",
            "pdf": "dpero_2025_ana_prog.pdf",
            "gab": "dpero_2025_gab.txt",
            "gab_rx": r"Analista Programador\s*-\s*Classe B\s*-\s*Prova Tipo 1",
            "banca": "FGV",
            "orgao": "DPE-RO",
            "cargo": "Analista Programador",
            "year": 2025,
            "max_q": 70,
        },
        {
            "id": "dpero_2025_ana_redes",
            "pdf": "dpero_2025_ana_redes.pdf",
            "gab": "dpero_2025_gab.txt",
            "gab_rx": r"Analista de Redes e Comunica[çc][ãa]o de Dados\s*-\s*Classe B\s*-\s*Prova Tipo 1",
            "banca": "FGV",
            "orgao": "DPE-RO",
            "cargo": "Analista de Redes e Comunicação de Dados",
            "year": 2025,
            "max_q": 70,
        },
        {
            "id": "tjdft_2022_tec_adm",
            "pdf": "tjdft_2022_tec_adm.pdf",
            "gab": "tjdft_2022_gab.txt",
            "gab_rx": r"T[ée]cnico Judici[áa]rio\s*-\s*[ÁA]rea Administrativa\s*[–-]\s*Tipo 1",
            "banca": "FGV",
            "orgao": "TJDFT",
            "cargo": "Técnico Judiciário – Administrativa",
            "year": 2022,
            "max_q": 60,
        },
        {
            "id": "trt16_2022_tec_adm",
            "pdf": "trt16_2022_tec_adm.pdf",
            "gab": "trt16_2022_gab.txt",
            "gab_rx": r"T[ée]cnico Judici[áa]rio\s*-\s*Administrativa\s*[–-]\s*TIPO 1",
            "banca": "FGV",
            "orgao": "TRT-16",
            "cargo": "Técnico Judiciário – Administrativa",
            "year": 2022,
            "max_q": 70,
        },
        {
            "id": "dataprev_2026_gestao_tic",
            "pdf": "dataprev_2026_gestao_tic.pdf",
            "gab": "dataprev_2026_gab.txt",
            "gab_rx": r"Gest[ãa]o de Servi[çc]os de TIC\s*-\s*1\b",
            "banca": "FGV",
            "orgao": "DATAPREV",
            "cargo": "Analista de TI – Gestão de Serviços de TIC",
            "year": 2026,
            "max_q": 80,
        },
        {
            "id": "tjsc_2026_tec",
            "pdf": "tjsc_2026_tec.pdf",
            "gab": "tjsc_2026_gab.txt",
            "gab_rx": r"T[ée]cnico Judici[áa]rio Auxiliar\s*-\s*1\b",
            "banca": "FGV",
            "orgao": "TJ-SC",
            "cargo": "Técnico Judiciário Auxiliar",
            "year": 2026,
            "max_q": 80,
        },
        {
            "id": "tjba_reap_ti",
            "pdf": "tjba_reap_ti.pdf",
            "gab": "tjba_reap_gab.txt",
            "gab_rx": r"Analista Judici[áa]rio\s*-\s*Tecnologia da Informa[çc][ãa]o\s*[–-]\s*Tipo 1",
            "banca": "FGV",
            "orgao": "TJ-BA",
            "cargo": "Analista Judiciário – TI",
            "year": 2023,
            "max_q": 70,
        },
        {
            "id": "mre_oficial",
            "pdf": "mre_oficial.pdf",
            "gab": "mre_gab.txt",
            "gab_rx": r"Oficial de Chancelaria\s*[–-]\s*Tipo 1",
            "banca": "FGV",
            "orgao": "MRE",
            "cargo": "Oficial de Chancelaria",
            "year": 2023,
            "max_q": 60,
        },
        {
            "id": "tcesc_2026_ti",
            "pdf": "tcesc_2026_ti_manha.pdf",
            "gab": "tcesc_2026_gab.txt",
            "gab_rx": r"Computa[çc][ãa]o e Engenharia de Software\s*-\s*1\b",
            "banca": "FGV",
            "orgao": "TCE-SC",
            "cargo": "Auditor Fiscal – Ciência da Computação / Eng. de Software",
            "year": 2026,
            "max_q": 60,
        },
        {
            "id": "tcesc_2026_adm",
            "pdf": "tcesc_2026_adm.pdf",
            "gab": "tcesc_2026_gab.txt",
            "gab_rx": r"Auditor Fiscal de Controle Externo\s*-\s*Administra[çc][ãa]o\s*-\s*1\b",
            "banca": "FGV",
            "orgao": "TCE-SC",
            "cargo": "Auditor Fiscal – Administração",
            "year": 2026,
            "max_q": 60,
        },
    ]

    all_extracted = []
    seen_norm = set()

    for spec in exam_specs:
        pdf_path = pdf_dir / spec["pdf"]
        gab_path = txt_dir / spec["gab"]
        answers = parse_gabarito(gab_path, spec["gab_rx"], spec.get("gab_occ", 1))
        lines = extract_columns_text(pdf_path, skip_first_page=True)
        qs = parse_exam_questions(lines, spec["max_q"])

        valid_cnt = 0
        annulled_cnt = 0
        dup_cnt = 0
        for q in qs:
            num = q["number"]
            ans = answers.get(num)
            if not ans or ans == "*":
                annulled_cnt += 1
                continue
            # Filter out questions clearly dependent on missing figures/images
            stmt_low = q["statement"].lower()
            if any(
                frag in stmt_low
                for frag in [
                    "figura abaixo",
                    "figura a seguir",
                    "imagem abaixo",
                    "imagem a seguir",
                    "gráfico abaixo",
                    "gráfico a seguir",
                    "diagrama abaixo",
                    "diagrama a seguir",
                    "charge abaixo",
                    "tirinha abaixo",
                    "observe a figura",
                    "analise a figura",
                    "conforme a figura",
                ]
            ):
                continue

            norm = re.sub(r"\s+", " ", q["statement"].lower()).strip()[:180]
            if norm in seen_norm:
                dup_cnt += 1
                continue
            seen_norm.add(norm)

            q["exam_id"] = spec["id"]
            q["banca"] = spec["banca"]
            q["orgao"] = spec["orgao"]
            q["cargo"] = spec["cargo"]
            q["year"] = spec["year"]
            q["correct_label"] = ans
            all_extracted.append(q)
            valid_cnt += 1

        print(
            f"{spec['id']:28s} | gab={len(answers):2d} | parsed={len(qs):2d} | kept={valid_cnt:2d} | anul={annulled_cnt:2d} | dup={dup_cnt:2d}"
        )

    out_path = base / "extracted_raw.json"
    out_path.write_text(json.dumps(all_extracted, ensure_ascii=False, indent=2), encoding="utf-8")
    print(f"\nTOTAL REAL UNIQUE QUESTIONS EXTRACTED: {len(all_extracted)} -> {out_path}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
