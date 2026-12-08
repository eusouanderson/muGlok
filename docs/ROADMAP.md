# Roadmap do Projeto MuGlok

Atualizado em `2026-12-07` após build e validação do APK Android (`arm64-v8a`, sem `Data/`) no Windows e publicação da GitHub Release `v0.1.0-alpha.1`.

---

## Fases de Ambiente (`mu-wsl-windows-build`)

| Fase | Status | Evidências e pendências |
| :--- | :--- | :--- |
| **Ambiente Fase A — Descoberta** | **Concluída** | Hardware, WSL2, Windows, Node, Git, Android Studio/SDK e ausência de VS/`.NET SDK` documentados em [BUILD_ENVIRONMENT.md](./BUILD_ENVIRONMENT.md). |
| **Ambiente Fase B — Builds de referência** | **Parcial (`launcher-pc` + APK `arm64-v8a` validados)** | **`launcher-pc` concluído no Windows** (`C:\dev\mu-launcher`, `lint`/`package`/`make` com exit `0`, gerando `mu-launcher.exe` e `mu-launcher-1.0.0 Setup.exe`). **Android SDK Windows completado** (`cmdline-tools/latest`, `cmake/3.22.1`, `ndk/27.0.12077973`, `build-tools/35.0.0`) e APK `arm64-v8a` gerado com sucesso (`exit 0`, usando `CMAKE_BUILD_PARALLEL_LEVEL=2`, `--max-workers=1`). Cliente Windows PC ainda aguarda Visual Studio 2022 (`v143` x86). |
| **Ambiente Fase C — Automação** | **Não iniciada** | Criar `tools/build-*.ps1` / wrappers WSL somente após todos os builds manuais da Fase B funcionarem. |

---

## Fases do Produto (`mu-multiplatform-project`)

| Fase | Status | Escopo e critério de aceite |
| :--- | :--- | :--- |
| **Fase 0 — Auditoria e baseline** | **Em progresso (`launcher-pc` e APK `arm64-v8a` reproduzidos; `Main.sln` bloqueado)** | Clones consolidados no monorepo `muGlok.git`; docs e `PROJECT_MEMORY/` atualizados; `launcher-pc` e APK `arm64-v8a` compilados no Windows (`exit 0`). **Bloqueios restantes da Fase 0:** ausência de Visual Studio 2022 (`v143`) e pasta `Data/`. |
| **Fase 1 — Cliente Android mínimo** | **Em progresso (APK `arm64-v8a` gerado e publicado em `v0.1.0-alpha.1`; falta teste em dispositivo com `Data/`)** | SDK Windows completo (`cmdline-tools/latest`, `cmake/3.22.1`, `ndk/27.0.12077973`, `build-tools/35.0.0`) e APK `MuGlok-android-v0.1.0-alpha.1-arm64-v8a-debug.apk` (`4.605.091` bytes, `apksigner` OK, sem `Data/`) gerado no Windows e publicado na GitHub Release `v0.1.0-alpha.1`. **Falta para concluir a Fase 1:** validar em dispositivo/emulador real com `Data/` licenciado (logs, UI inicial, IME) e gerar build com `armeabi-v7a` se necessário. |
| **Fase 2 — Gameplay Android e controle touch** | **Não iniciada** | Validar modelos 3D, animações, fontes, multi-touch, IME/teclado virtual, FPS/memória e fluxo mínimo de gameplay em aparelho real. |
| **Fase 3 — Decisão e integração do servidor** | **Em progresso (OpenMU adotado + `CSimpleModulus` real + E2E Login/CharList validado)** | OpenMU (`MUnique/OpenMU`, `.NET 10`) compilado no WSL; stub `CSimpleModulus` substituído por `SimpleModulusPortable.cpp` (`8/8` testes C++ passando); E2E real (`OpenMuE2EProbe`) validou `0xF4`, Welcome, Login cifrado `0xF1 0x01` (`Okay`) e `CharacterList` (`34B`/char). **Falta para fechar Fase 3:** perfil configurável de `Xor32Key` (`0xAB...` OpenMU vs `0xE7...` RoxGaming), `Version`/`Serial`/`Enc1.dat`/`Dec2.dat` e teste completo entrada no mapa + movimento + persistência em PC e Android. |
| **Fase 4 — Launcher PC** | **Em progresso (`patcher/`, `server-directory/`, `preload` e UI entregues)** | Domínios `patcher/` (`13/13` testes, SHA-256, `forceRepair`, rollback) e `server-directory/` (`6/6` testes, seleção, probe TCP online/offline, notícias e fallback), Electron endurecido (`preload.ts` + `contextIsolation: true` + `nodeIntegration: false`), `ServerNewsPanel`, `RepairButton` e `package`/`make` validados (`exit 0`). **Pendente para fechar Fase 4:** teste visual/manual em GUI Windows abrindo o `.exe` e validação com manifest/catálogo HTTP reais. |
| **Fase 5 — Launcher/app Android** | **Não iniciada** | Criar app/fluxo mobile reutilizando o contrato HTTPS de patch/news/status (sem APIs Electron) para atualizar recursos e abrir o cliente Android. |
| **Fase 6 — Serviço comum de configuração e patch** | **Não iniciada** | API HTTPS / manifestos versionados com SHA-256 compartilhados entre PC e Android, sem expor segredos. |
| **Fase 7 — Site e comunidade** | **Não iniciada** | Portal com cadastro/login seguro, download, notícias, status e ranking integrado ao backend compartilhado. |
| **Fase 8 — QA, beta e lançamento** | **Não iniciada** | Testes de rede/latência, aparelhos variados, falhas de atualização, backup/restore, observabilidade, plano de rollback e beta fechado. |

---

## Próximos Passos Imediatos Recomendados

1. **Continuar Fase 3 (Alinhamento Cliente ↔ OpenMU):**
   - Implementar suporte selecionável de `Xor32Key` (`0xAB...` OpenMU vs `0xE7...` RoxGaming) no `StreamPacketEngine`/`PacketManager`/`GameServerBootstrap`, configurar `Enc1.dat`/`Dec2.dat` + `10404`/`k1Pk2jcET48mxL3b` e evoluir o E2E até entrada no mapa e persistência (conforme [PROTOCOL_GATE_OPENMU.md](./PROTOCOL_GATE_OPENMU.md)).
2. **Fechar Fase 1 (Android) quando houver dispositivo + `Data/`:**
   - Testar o APK em aparelho/emulador real com `Data/` licenciado e decidir se incluiremos `armeabi-v7a` em modo leve (`CMAKE_BUILD_PARALLEL_LEVEL=2`) ou após reabilitação do GitHub Actions na conta `eusouanderson`.
3. **Opcional em paralelo (Fase 4 / Fase 6):**
   - Testar visualmente `C:\dev\mu-launcher\out\mu-launcher-win32-x64\mu-launcher.exe` na GUI Windows e iniciar a **Fase 6** (serviço comum HTTPS de configuração/patch/notícias).
