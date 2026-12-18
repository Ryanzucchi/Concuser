# Concuser — Regras do Projeto

- **Stack**: C++20 + Qt 6 Quick / QML + SQLite3, alvo Desktop (Linux/Windows) e Android (API 35).
- **Tema padrão**: **Glax Editorial Light** (`darkMode = false` por padrão). Nunca usar imagens raster (`.png`/`.jpg`) ou emojis na UI; usar apenas formas vetoriais QML, tipografia limpa e tokens de `Theme.qml`.
- **Verificação obrigatória de UI**: Após qualquer alteração em `src/qml/`, compilar, rodar `ctest --test-dir build --output-on-failure` e capturar screenshots offscreen com `--screenshot-dir /tmp/concuser_shots` para inspecionar visualmente com `read_file` antes de concluir.
- **Integridade dos dados**: Nunca inventar questões sintéticas; preservar 100% do histórico do usuário em atualizações de pacotes.
