# Concuser

Plataforma desktop local em **C++20 + Qt 6 Widgets + SQLite3** para resolução de questões de concursos públicos, com foco em **diagnóstico detalhado por alternativa** e **quadro de rascunho/anotação integrado por questão**.

> **100% local e offline no estudo diário** · Sem assinatura, sem nuvem obrigatória, sem IA rodando em tempo real durante a resolução · Código aberto sob licença MIT.

---

## O que já funciona (Passos 1, 2 e 3)

- **Banco local SQLite** (`data/schema.sql`) preparado para:
  - Questões de múltipla escolha, certo/errado (e estrutura pronta para discursivas), texto de apoio, tabelas HTML e imagens.
  - **Diagnóstico por alternativa** (`motivo_erro`, `justificativa_correta`, `assunto_revisao`).
  - **Associações múltiplas sem duplicação** (`banca`, `orgao`, `cargo`, `disciplina`, `assunto`).
  - **Pacotes/seeds idempotentes com atualização por versão**, preservando o histórico de tentativas e os rascunhos ao atualizar pacotes.
- **Modo Estudo & Modo Prova**:
  - **Modo Estudo**: uma questão por tela, navegação (`←`/`→`, salto direto, filtros por pacote e disciplina), riscar alternativas com botão direito, atalhos (`A`–`E`/`1`–`5`, `Enter`, `Alt+←`/`Alt+→`) e feedback imediato por alternativa.
  - **Modo Prova (`Novo Simulado`)**: cronômetro, marcação de respostas sem spoiler, revisão livre entre questões, gravação em `exam_sessions` ao finalizar e **Revisão Pós-Prova** com o diagnóstico completo por alternativa.
- **Simulados Personalizados & Automáticos por Edital**:
  - **Personalizado**: escolha de pacote, banca, órgão, disciplina(s), dificuldade, quantidade, embaralhamento e prioridade para não respondidas/erradas.
  - **Automático por Edital**: lê editais estruturados (`data/editais/*.json`) ou importa **PDFs de editais locais** via `pdftotext`, monta simulados proporcionais aos pesos e **aponta lacunas de cobertura sem inventar questões**.
- **Painel de Desempenho (`Desempenho`)**:
  - KPIs gerais (resolvidas, aproveitamento, acertos/erros, tempo médio), desempenho por disciplina, **Erros Recorrentes** (somente assuntos com `≥ 2` erros, evitando rotular erro isolado), evolução entre simulados e cobertura do edital.
- **Quadro de rascunho integrado por questão** (funciona tanto no Modo Estudo quanto no Modo Prova):
  - Desenho livre com mouse, touchpad e mesa digitalizadora (`QTabletEvent`), caneta, borracha (sem apagar a grade), 5 cores, 3 espessuras, desfazer/refazer, limpar e anotações/cálculos digitados salvos automaticamente por questão no SQLite.
- **Pipeline offline de provas reais (`tools/`)**:
  - `tools/extract_fgv_exams.py`: extrai questões reais e gabaritos definitivos de PDFs oficiais em 2 colunas via `pdftotext -bbox`.
  - `tools/classify_and_select_trt23.py`: classifica questões reais nos 14 temas do Edital TRT-23 (Cargo 09).
  - `tools/validate_and_merge_trt23.py`: valida integridade pedagógica e consolida o pacote JSON pronto para o Concuser.

---

## Estrutura do Projeto

```text
Concuser/
├── CMakeLists.txt
├── LICENSE
├── docs/
│   └── SPEC.md                  # Especificação consolidada do projeto
├── data/                        # Dados separados do código-fonte
│   ├── schema.sql               # Schema SQLite versionado
│   ├── editais/
│   │   └── trt23_2026_tec_ti.json  # Conteúdo programático estruturado (Edital TRT-23 / FCC)
│   ├── packages/
│   │   └── trt23_2026_tec_ti.json  # Pacote com 30 questões padrão FCC (Cargo 09 — Técnico TI)
│   └── seeds/
│       └── seed_inicial.json    # Seed inicial com 15 questões comentadas
├── src/
│   ├── core/                    # Modelos, banco SQLite e carregador de pacotes
│   ├── ui/                      # Interface Qt 6 e canvas de rascunho
│   └── main.cpp
└── tests/
    └── test_core.cpp            # Testes automatizados de banco, seed e persistência
```

---

## Como Compilar e Rodar (Linux)

### Dependências
- Compilador C++20 (`g++` ou `clang++`)
- `cmake >= 3.21`
- `Qt6` (`Core`, `Gui`, `Widgets`)
- `sqlite3` (headers e biblioteca de desenvolvimento)

### Build e execução

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/concuser
```

### Opções úteis de linha de comando

```bash
# Usar um banco SQLite específico (ex.: banco temporário ou portátil)
./build/concuser --db ./meu_estudo.db

# Importar um pacote JSON adicional na inicialização
./build/concuser --seed ./caminho/para/pacote.json
```

Por padrão, o banco do usuário é salvo em `~/.local/share/Concuser/concuser.db` (Linux).

### Rodar os testes automatizados

```bash
ctest --test-dir build --output-on-failure
```

---

## Próximos Passos do Roadmap

1. **Passo 2 — Pipeline de preparação de pacotes**: script auxiliar offline para montar e validar pacotes JSON/SQLite a partir de gabaritos comentados e IA.
2. **Passo 3 — Evolução incremental**: Modo Prova com simulados personalizados, leitura local de PDF de edital para simulados automáticos, painel de desempenho/erros recorrentes e empacotamento para Windows.

---

## Licença

[MIT](LICENSE)
