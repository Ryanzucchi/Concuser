#!/usr/bin/env python3
"""
Validador e consolidador offline de pacotes de questoes do Concuser (Passo 2).

Uso:
  # Validar um arquivo fonte de disciplina (ex.: 30 questoes)
  python3 tools/validate_and_merge_trt23.py --validate data/packages/trt23_sources/01_lingua_portuguesa.json --min-count 30

  # Validar todos os 14 arquivos de data/packages/trt23_sources/ e gerar data/packages/trt23_2026_tec_ti.json
  python3 tools/validate_and_merge_trt23.py --merge
"""

import argparse
import collections
import json
import pathlib
import sys
from typing import List, Tuple

ROOT = pathlib.Path(__file__).resolve().parent.parent
SOURCES_DIR = ROOT / "data" / "packages" / "trt23_sources"
OUTPUT_FILE = ROOT / "data" / "packages" / "trt23_2026_tec_ti.json"

EXPECTED_LABELS = ["A", "B", "C", "D", "E"]
VALID_DIFFICULTIES = {"facil", "media", "dificil"}
VALID_FORMATS = {"multiple_choice", "true_false", "essay"}


def validate_questions_list(
    questions: list,
    source_name: str,
    expected_discipline: str = "",
    min_count: int = 1,
) -> Tuple[List[str], dict]:
    errors: List[str] = []
    if not isinstance(questions, list):
        return [f"{source_name}: 'questions' deve ser uma lista JSON."], {}

    if len(questions) < min_count:
        errors.append(
            f"{source_name}: esperado pelo menos {min_count} questoes, encontrado {len(questions)}."
        )

    seen_keys = set()
    seen_statements = set()
    answer_dist = collections.Counter()
    disc_counts = collections.Counter()

    for idx, q in enumerate(questions, start=1):
        prefix = f"{source_name}[#{idx}]"
        if not isinstance(q, dict):
            errors.append(f"{prefix}: item nao e objeto JSON.")
            continue

        key = str(q.get("external_key", "")).strip()
        if not key:
            errors.append(f"{prefix}: external_key vazio.")
        elif key in seen_keys:
            errors.append(f"{prefix}: external_key duplicado '{key}'.")
        else:
            seen_keys.add(key)

        fmt = q.get("format", "")
        if fmt != "multiple_choice":
            errors.append(f"{prefix} ({key}): formato deve ser 'multiple_choice' para FCC, encontrado '{fmt}'.")

        diff = q.get("difficulty", "")
        if diff not in VALID_DIFFICULTIES:
            errors.append(f"{prefix} ({key}): difficulty invalida '{diff}'.")

        stmt = str(q.get("statement_html", "")).strip()
        if len(stmt) < 25:
            errors.append(f"{prefix} ({key}): statement_html muito curto ou vazio.")
        stmt_norm = " ".join(stmt.lower().split())
        if stmt_norm in seen_statements:
            errors.append(f"{prefix} ({key}): statement_html duplicado.")
        else:
            seen_statements.add(stmt_norm)

        tax = q.get("taxonomies", {})
        if not isinstance(tax, dict):
            errors.append(f"{prefix} ({key}): taxonomies invalido.")
        else:
            discs = tax.get("disciplina", [])
            if not isinstance(discs, list) or not discs:
                errors.append(f"{prefix} ({key}): taxonomies.disciplina vazio.")
            else:
                if expected_discipline and expected_discipline not in discs:
                    errors.append(
                        f"{prefix} ({key}): disciplina esperada '{expected_discipline}' ausente em {discs}."
                    )
                for d in discs:
                    disc_counts[d] += 1
            if not tax.get("assunto"):
                errors.append(f"{prefix} ({key}): taxonomies.assunto vazio.")

        alts = q.get("alternatives", [])
        if not isinstance(alts, list) or len(alts) != 5:
            errors.append(
                f"{prefix} ({key}): FCC exige exatamente 5 alternativas (A-E), encontrado {len(alts) if isinstance(alts, list) else 'invalido'}."
            )
            continue

        labels = [str(a.get("label", "")).strip().upper() for a in alts]
        if labels != EXPECTED_LABELS:
            errors.append(f"{prefix} ({key}): labels devem ser {EXPECTED_LABELS}, encontrado {labels}.")

        correct_labels = []
        for a in alts:
            lbl = str(a.get("label", "")).strip().upper()
            content = str(a.get("content_html", "")).strip()
            is_corr = bool(a.get("is_correct", False))
            motivo = str(a.get("motivo_erro", "")).strip()
            just = str(a.get("justificativa_correta", "")).strip()
            rev = str(a.get("assunto_revisao", "")).strip()

            if not content:
                errors.append(f"{prefix} ({key}) alt {lbl}: content_html vazio.")
            if is_corr:
                correct_labels.append(lbl)
            else:
                if len(motivo) < 15:
                    errors.append(f"{prefix} ({key}) alt {lbl}: motivo_erro vazio ou muito curto.")
            if len(just) < 15:
                errors.append(f"{prefix} ({key}) alt {lbl}: justificativa_correta vazia ou muito curta.")
            if len(rev) < 4:
                errors.append(f"{prefix} ({key}) alt {lbl}: assunto_revisao vazio.")

        if len(correct_labels) != 1:
            errors.append(
                f"{prefix} ({key}): deve ter exatamente 1 alternativa correta, encontrado {correct_labels}."
            )
        else:
            answer_dist[correct_labels[0]] += 1

    stats = {
        "count": len(questions),
        "answer_dist": dict(sorted(answer_dist.items())),
        "disciplines": dict(sorted(disc_counts.items())),
    }
    return errors, stats


def load_json(path: pathlib.Path) -> dict:
    with path.open("r", encoding="utf-8") as f:
        return json.load(f)


def cmd_validate(path: pathlib.Path, expected_discipline: str, min_count: int) -> int:
    try:
        data = load_json(path)
    except Exception as exc:
        print(f"ERRO ao ler JSON {path}: {exc}", file=sys.stderr)
        return 1

    questions = data.get("questions", data if isinstance(data, list) else None)
    errors, stats = validate_questions_list(
        questions,
        source_name=path.name,
        expected_discipline=expected_discipline,
        min_count=min_count,
    )
    if errors:
        for e in errors[:40]:
            print(f"[ERRO] {e}", file=sys.stderr)
        if len(errors) > 40:
            print(f"... e mais {len(errors) - 40} erro(s).", file=sys.stderr)
        return 1

    print(
        f"[OK] {path.name}: {stats['count']} questoes validas | gabaritos={stats['answer_dist']}"
    )
    return 0


def cmd_merge(min_per_file: int, sources_dir: pathlib.Path = None) -> int:
    global SOURCES_DIR
    if sources_dir is not None:
        SOURCES_DIR = sources_dir
    if not SOURCES_DIR.exists():
        print(f"ERRO: diretorio {SOURCES_DIR} nao existe.", file=sys.stderr)
        return 1

    source_files = sorted(SOURCES_DIR.glob("*.json"))
    if not source_files:
        print(f"ERRO: nenhum arquivo JSON encontrado em {SOURCES_DIR}.", file=sys.stderr)
        return 1

    all_questions = []
    all_errors = []
    per_file_summary = []

    for sf in source_files:
        try:
            data = load_json(sf)
        except Exception as exc:
            all_errors.append(f"{sf.name}: erro de parse JSON: {exc}")
            continue
        expected_disc = str(data.get("discipline", "")).strip()
        qs = data.get("questions", [])
        errs, st = validate_questions_list(
            qs,
            source_name=sf.name,
            expected_discipline=expected_disc,
            min_count=min_per_file,
        )
        all_errors.extend(errs)
        per_file_summary.append((sf.name, expected_disc or "(nao informada)", st.get("count", 0), st.get("answer_dist", {})))
        if isinstance(qs, list):
            all_questions.extend(qs)

    # Cross-file global uniqueness validation
    global_errs, global_stats = validate_questions_list(
        all_questions,
        source_name="CONSOLIDADO",
        min_count=min_per_file * len(source_files),
    )
    all_errors.extend(global_errs)

    if all_errors:
        for e in all_errors[:60]:
            print(f"[ERRO] {e}", file=sys.stderr)
        if len(all_errors) > 60:
            print(f"... e mais {len(all_errors) - 60} erro(s).", file=sys.stderr)
        return 1

    merged = {
        "package": {
            "code": "trt23_2026_tec_ti_fcc_v1",
            "name": "TRT-23 (2026) — Técnico Judiciário TI (Questões Reais)",
            "description": (
                f"{len(all_questions)} questões REAIS de provas oficiais (FGV 2022–2026: TRT-24, TRT-16, TRT-13, "
                "TJDFT, TJ-MT, TJ-SC, TJ-BA, MPU, MP-RJ, TCE-PE, DATAPREV, CGU, DPE-RO, DPE-PE, MRE) com gabarito "
                "definitivo oficial, classificadas nos 14 temas do Edital TRT-23 (Cargo 09) e com diagnóstico por alternativa."
            ),
            "version": "4.0.0",
            "source": "Cadernos e gabaritos definitivos públicos (conhecimento.fgv.br)",
        },
        "questions": all_questions,
    }

    OUTPUT_FILE.parent.mkdir(parents=True, exist_ok=True)
    with OUTPUT_FILE.open("w", encoding="utf-8") as f:
        json.dump(merged, f, ensure_ascii=False, indent=2)
        f.write("\n")

    print(f"Pacote consolidado gravado em: {OUTPUT_FILE}")
    print(f"Total de questoes: {global_stats['count']} | Distribuicao de gabaritos: {global_stats['answer_dist']}")
    for name, disc, cnt, dist in per_file_summary:
        print(f"  - {name}: {disc} -> {cnt} questoes | gabaritos={dist}")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description="Valida e consolida pacotes de questoes TRT-23 do Concuser.")
    parser.add_argument("--validate", type=pathlib.Path, help="Valida um unico arquivo JSON de disciplina.")
    parser.add_argument("--discipline", default="", help="Nome exato da disciplina esperada ao usar --validate.")
    parser.add_argument("--min-count", type=int, default=30, help="Quantidade minima de questoes esperada (padrao: 30).")
    parser.add_argument("--merge", action="store_true", help="Valida todos os arquivos de trt23_sources/ e gera o pacote consolidado.")
    parser.add_argument("--sources", type=pathlib.Path, default=None, help="Diretorio alternativo de fontes (ex.: data/packages/trt23_real_sources).")
    args = parser.parse_args()

    if args.validate:
        return cmd_validate(args.validate, args.discipline, args.min_count)
    if args.merge:
        return cmd_merge(args.min_count, args.sources)

    parser.print_help()
    return 1


if __name__ == "__main__":
    raise SystemExit(main())
