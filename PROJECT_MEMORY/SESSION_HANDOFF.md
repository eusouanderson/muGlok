# Handoff de Sessão — MuGlok

- **Data:** `2026-12-28`
- **Estado geral:** **Pacote `v0.1.0-alpha.41` — MU Season 6 Enhanced v1 (`ENH-002`–`ENH-020`)** compilado, assinado e pronto para validação ao vivo (PC + Android).
  - **PC (`Main.exe`):** `I:\MuGlok-Dev\run-pc-test\Main.exe` e `I:\MuGlok-Dev\releases\MuGlok-pc-Main.exe` (`7.609.344` B, `+26.6 KB`, SHA-256 `97a0641a6ffc01ce82debebc5ea94cad1dcbfd383dc4a695dcd5fb8b0169eb6c`).
  - **Android Full APK (`arm64-v8a`):** `I:\MuGlok-Dev\releases\MuGlok-android-full-arm64-v8a-debug.apk` (`1.335.389.276` B, `+39.584` B / `+38.6 KB` vs `alpha.40`, SHA-256 `c0923c31a539a4ffc81c591b59be2afb28ebf7c324202d3794b3fe2c5fef2000`, `apksigner` v2 OK).
  - **Testes offline C++17:** `6/6` suítes (`162/162 PASS, 0 failures`, `-Wall -Wextra -Werror`).
- **Pendente validação ao vivo (não `DONE`):**
  - `ENH-001` (baseline M0: `Remaster=OFF` + `FPS Debug=ON` em Lorencia) e `ENH-002`–`ENH-022` (A/B `Remaster=ON`, HUD *Obsidian & Antique Gold*, neblina/fumaça/poeira e brilho de armas/armaduras/asas).
  - Em paralelo: subagente `Legacy Tree Architect` (`d8a974d7-9fa9-4cb8-a78c-d4a952c2d87b`) conduzindo auditoria e planejamento read-only da **Árvore do Legado (Legacy of Power)**.
- **Próximo passo:** Usuário testar `I:\MuGlok-Dev\run-pc-test\Main.exe` (ESC → Opções → aba `Visual`) e o APK `v0.1.0-alpha.41`, reportando FPS/p95 e feedback visual em Lorencia; revisar planejamento da **Árvore do Legado** após retorno do subagente.
