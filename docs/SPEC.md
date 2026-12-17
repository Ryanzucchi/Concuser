# Concuser — Especificação Consolidada

## 1. Visão Geral e Propósito

- **O que é**: Uma aplicação desktop nativa em C++ (desenvolvida inicialmente no Linux, com expansão posterior para Windows), focada em resolução de questões de concursos, diagnóstico por alternativa e espaço de rascunho/anotação.
- **Não é**: Uma plataforma de ensino tradicional nem um sistema dependente de assinatura, nuvem ou IA rodando em tempo real durante o estudo.
- **Público e propósito**: Uso próprio em primeiro lugar, com código aberto sob licença MIT, gratuito e sem foco financeiro.

## 2. Decisões Consolidadas

### Concepção e Produto
- **Foco em diagnóstico por alternativa**: Cada alternativa possui feedback próprio:
  - Por que você errou (quando incorreta).
  - Qual é a alternativa correta e por que ela está certa.
  - Qual conteúdo/assunto estudar para melhorar.
- **Experiência de resolução**:
  - Uma questão por tela com navegação entre questões.
  - Quadro de rascunho integrado por questão (desenho livre com mouse/touchpad/mesa digitalizadora, caneta/borracha, cores/espessuras, limpar/desfazer, campo para cálculos digitados e persistência local).
- **Modos de resolução**:
  - **Modo estudo**: correção imediata ao responder, exibindo explicações por alternativa e recomendação de estudo.
  - **Modo prova**: correção apenas ao finalizar o simulado, simulando condições reais de prova.
  - O rascunho funciona em ambos os modos.
- **Simulados personalizados e automáticos**:
  - Personalizado: banca, concurso, disciplina, assunto, dificuldade e quantidade.
  - Automático orientado por editais: importação local de PDF de edital e/ou catálogo de editais apontando lacunas de cobertura sem inventar questões.
- **Painel de desempenho**: aproveitamento, acertos/erros, tempo, desempenho por disciplina/assunto, histórico de erros por alternativa, evolução entre simulados, recomendações de revisão e erros recorrentes.
- **Classificação e tipos**:
  - Questão única com múltiplas associações (bancas, órgãos, cargos, disciplinas, assuntos) sem duplicação.
  - Formatos: múltipla escolha, certo/errado, questões com imagens/tabelas/gráficos/textos de apoio; base preparada para discursivas.

### Dados, Pipeline e Tecnologia
- **Banco local + seed inicial + pacotes sob demanda**: SQLite local, seed inicial leve e pacotes importados sob demanda preservando o histórico do usuário.
- **Pipeline de preparação offline**: gabaritos comentados + IA na montagem dos pacotes; uso diário 100% local e rápido.
- **Stack**: C++20, CMake, Qt 6 Widgets e SQLite3.
- **Licença e organização**: MIT, com dados (`data/`) separados do código (`src/`).

## 3. Roadmap Incremental

1. **Passo 1 — Ciclo mínimo de uso real (MVP Linux)**: CMake + SQLite + schema + seed inicial + tela de resolução com Modo Estudo, diagnóstico por alternativa e rascunho persistente.
2. **Passo 2 — Pipeline de preparação de pacotes**: ferramenta auxiliar offline para gerar pacotes JSON/SQLite validados.
3. **Passo 3 — Evolução incremental**: filtros personalizados avançados, Modo Prova, pacotes sob demanda, importação de PDF de edital, painel de erros recorrentes e empacotamento Windows.
