# Handoff de Sessão — MuGlok

- **Data:** `2026-12-28`
- **Estado geral:** **Pacote `v0.1.0-alpha.43`** (`TASK-240` Níveis Acumulativos/Infinitos + `TASK-241` Fix Clone/Inventário na Árvore do Legado) compilado, assinado e pronto para validação ao vivo!
  - **PC (`Main.exe`):** `I:\MuGlok-Dev\run-pc-test\Main.exe` e `I:\MuGlok-Dev\releases\MuGlok-pc-Main.exe` (`7.833.088` B, SHA-256 `89bdaff2f627317a2aa6bc9c704b41f8cadf1aecb784a0295986077133beecea`).
  - **Android Full APK (`arm64-v8a`):** `I:\MuGlok-Dev\releases\MuGlok-android-full-arm64-v8a-debug.apk` (`1.335.413.099` B, SHA-256 `97b49afa970eaebadce46916c93c90a686d201f2c6a747a13a478b930abdf5f9`, `apksigner` v2 OK).
  - **Testes:** OpenMU NUnit `56/56 PASS` + C++17 offline `9/9` suítes PASS.
- **Pendente validação ao vivo (não `DONE`):**
  - `TASK-241`: distribuir/resetar pontos na janela `T` sem clonar o herói e sem sumir itens equipados.
  - `TASK-240`: subir `400 → 401 → 402+` acumulando pontos/atributos, Master Level paralelo e exibição real de nível/XP no HUD e janela `C` (PC e Android).
  - Decisão do usuário sobre **Duelo contra o Próprio Clone (*Shadow Clone Trial*)** — viabilidade técnica confirmada (análise entregue, nada implementado ainda).
- **Próximo passo:** Usuário validar `v0.1.0-alpha.43` e definir se avançamos para o *Shadow Clone Trial* (gatilho, balanceamento e recompensa).
