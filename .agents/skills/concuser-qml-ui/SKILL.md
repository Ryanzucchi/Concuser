---
name: concuser-qml-ui
description: >-
  Design System Glax Light e fluxo obrigatório de inspeção visual por screenshot
  para telas Qt 6 Quick / QML do Concuser (Desktop e Android).
---

# Concuser QML UI Design & Visual Verification Skill

## 1. Direção Estética (Glax Editorial Light)
- **Light-First**: Fundo principal `#F7F9FC` (`Theme.bgPrimary`), superfícies/cards `#FFFFFF` (`Theme.cardBg`), bordas sutis `#E2E8F0` (`Theme.cardBorder`).
- **Tipografia e Tamanhos**: `font.pixelSize` deve ser **sempre inteiro** (nunca `.5`). Usar hierarquia clara: títulos `18–24px` Bold, subtítulos `15–16px` Bold, corpo `13–14px`, metadados `11–12px`.
- **Controles Uniformes**:
  - Botões de barra superior e ações: altura explícita (`36px`, `38px` ou `42px`), `leftPadding`/`rightPadding` explícitos (`12–18px`), alinhamento vertical centralizado.
  - Campos de texto (`TextField`): altura mínima `36px`, `leftPadding: 10`.
  - Alvos de toque Android: mínimo `36–44px` de altura.
- **Proibições**:
  - Não usar imagens raster (`.png`/`.jpg`) decorativas.
  - Não usar emojis Unicode como ícones de botões/títulos (renderizam de forma inconsistente entre Linux e Android).
  - Não usar hexadecimais escuros fixos fora de `Theme.qml`.

## 2. Verificação Visual Obrigatória (Screenshot Review)
Sempre que editar qualquer arquivo `.qml`:
1. Compilar e rodar `ctest --test-dir build --output-on-failure`.
2. Capturar screenshots reais em modo `offscreen`:
   ```bash
   QT_QPA_PLATFORM=offscreen ./build/concuser --smoke-test --db /tmp/concuser_shot.db --screenshot-dir /tmp/concuser_shots
   ```
3. Ler os arquivos PNG gerados em `/tmp/concuser_shots/` com `read_file` (desktop e mobile) e corrigir qualquer texto cortado, botão desalinhado, contraste ruim ou overflow antes de responder ao usuário.
