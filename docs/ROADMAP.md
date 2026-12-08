# Roadmap do Projeto MuGlok

Atualizado em `2026-12-07` após instalação do VS 2022 Build Tools em `I:\MuGlok-Dev\`, compilação do cliente PC (`Main.exe`), geração de `Configs.xtm`/`CustomJewel.xtm` e montagem do staging `I:\MuGlok-Dev\run-pc-test\`.

---

## Fases de Ambiente (`mu-wsl-windows-build`)

| Fase | Status | Evidências e pendências |
| :--- | :--- | :--- |
| **Ambiente Fase A — Descoberta** | **Concluída** | Hardware, WSL2, Windows, Node, Git, Android Studio/SDK e ausência de VS/`.NET SDK` documentados em [BUILD_ENVIRONMENT.md](./BUILD_ENVIRONMENT.md). |
| **Ambiente Fase B — Builds de referência** | **Parcial (`launcher-pc`, APK `arm64-v8a` e `Main.exe` compilados em `I:\MuGlok-Dev\`)** | **`launcher-pc`** (`npm test` `19/19`), **APK `arm64-v8a`** e **cliente PC `Main.exe`** (`MSBuild 17.14.60`, `Release\|x86`, `$env:CL="/MP2"`, `/m:1`, `7.252.480` bytes, `exit 0`) validados em `I:\MuGlok-Dev\`. `C:\` mantém `11,64 GB` livres e `I:\` `452,77 GB` livres. Falta apenas validar execução GUI ao vivo (`Main.exe` + `mu-launcher.exe`) e dispositivo Android real. |
| **Ambiente Fase C — Automação** | **Não iniciada** | Criar `tools/build-*.ps1` / wrappers WSL somente após todos os builds manuais da Fase B funcionarem. |

---

## Fases do Produto (`mu-multiplatform-project`)

| Fase | Status | Escopo e critério de aceite |
| :--- | :--- | :--- |
| **Fase 0 — Auditoria e baseline** | **Concluída (todos os 3 builds reproduzidos no Windows: `launcher-pc`, APK `arm64-v8a` e `Main.exe` PC)** | Clones consolidados no monorepo `muGlok.git`; docs e `PROJECT_MEMORY/` atualizados; `launcher-pc` (`19/19` + `package`/`make`), APK `arm64-v8a` (`v0.1.0-alpha.1`) e cliente PC `Main.exe` (`MSBUILD_EXIT=0`, `7.252.480` bytes) compilados com `I:\MuGlok-Dev\` isolado. |
| **Fase 1 — Cliente Android mínimo** | **Em progresso (APK `arm64-v8a` gerado e publicado em `v0.1.0-alpha.1`; falta teste em dispositivo com `Data/`)** | SDK Windows completo (`cmdline-tools/latest`, `cmake/3.22.1`, `ndk/27.0.12077973`, `build-tools/35.0.0`) e APK `MuGlok-android-v0.1.0-alpha.1-arm64-v8a-debug.apk` (`4.605.091` bytes, `apksigner` OK, sem `Data/`) gerado no Windows e publicado na GitHub Release `v0.1.0-alpha.1`. **Falta para concluir a Fase 1:** validar em dispositivo/emulador real com `Data/` licenciado (logs, UI inicial, IME) e gerar build com `armeabi-v7a` se necessário. |
| **Fase 2 — Gameplay Android e controle touch** | **Não iniciada** | Validar modelos 3D, animações, fontes, multi-touch, IME/teclado virtual, FPS/memória e fluxo mínimo de gameplay em aparelho real. |
| **Fase 3 — Decisão e integração do servidor** | **Em progresso (`ProtocolProfile` PC/Android + E2E TCP até `EnterGame` + build PC `Main.exe` + staging `run-pc-test`; falta teste GUI ao vivo)** | OpenMU (`MUnique/OpenMU`, `.NET 10`) compilado no WSL (`tools/run-openmu.sh`); `SimpleModulusPortable.cpp` + `ProtocolProfile` integrados em PC (`Main.exe` compilado `7.252.480` bytes) e Android; `10/10` testes C++; E2E TCP até `CharacterInformation` (`0xC3 0xF3 0x03`, `MapId=0 X=140 Y=118`); staging `I:\MuGlok-Dev\run-pc-test\` montado com `I:\MuExemploComData\Data` (`Enc1.dat`/`Dec2.dat` idênticos ao perfil `openmu_s6`) + `Configs.xtm`/`CustomJewel.xtm`. **Falta para fechar Fase 3:** teste GUI ao vivo `Main.exe` ↔ OpenMU (`test0`/`test0`), criação de char + movimentação + persistência e validação Android equivalente. |
| **Fase 4 — Launcher PC** | **Em progresso (`patcher/`, `server-directory/`, `preload` e UI entregues)** | Domínios `patcher/` (`13/13` testes, SHA-256, `forceRepair`, rollback) e `server-directory/` (`6/6` testes, seleção, probe TCP online/offline, notícias e fallback), Electron endurecido (`preload.ts` + `contextIsolation: true` + `nodeIntegration: false`), `ServerNewsPanel`, `RepairButton` e `package`/`make` validados (`exit 0`). **Pendente para fechar Fase 4:** teste visual/manual em GUI Windows abrindo o `.exe` e validação com manifest/catálogo HTTP reais. |
| **Fase 5 — Launcher/app Android** | **Não iniciada** | Criar app/fluxo mobile reutilizando o contrato HTTPS de patch/news/status (sem APIs Electron) para atualizar recursos e abrir o cliente Android. |
| **Fase 6 — Serviço comum de configuração e patch** | **Não iniciada** | API HTTPS / manifestos versionados com SHA-256 compartilhados entre PC e Android, sem expor segredos. |
| **Fase 7 — Site e comunidade** | **Não iniciada** | Portal com cadastro/login seguro, download, notícias, status e ranking integrado ao backend compartilhado. |
| **Fase 8 — QA, beta e lançamento** | **Não iniciada** | Testes de rede/latência, aparelhos variados, falhas de atualização, backup/restore, observabilidade, plano de rollback e beta fechado. |

---

## Próximos Passos Imediatos Recomendados

1. **Testar Cliente PC (`Main.exe`) ao vivo contra OpenMU (fechar Fase 3 PC):**
   - Subir o servidor OpenMU local via `./tools/run-openmu.sh` e abrir `I:\MuGlok-Dev\run-pc-test\Main.exe` no Windows para validar renderização com `Data/`, login (`test0` / `test0`), seleção de personagem e entrada em Lorencia, além de criação de personagem e movimentação (`Walk`).
2. **Fechar Fase 1 (Android) quando houver dispositivo + `Data/`:**
   - Reaproveitar `I:\MuExemploComData\Data` no build Android (ou teste em emulador/aparelho real via `adb`) e validar APK com `Data/`.
3. **Opcional em paralelo (Fase 4 / Fase 6):**
   - Testar visualmente `I:\MuGlok-Dev\mu-launcher\out\mu-launcher-win32-x64\mu-launcher.exe` na GUI Windows e iniciar a **Fase 6** (serviço comum HTTPS de configuração/patch/notícias).
