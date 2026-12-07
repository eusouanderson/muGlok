# Roadmap do Projeto MuGlok

Atualizado em `2026-12-07` após execução bem-sucedida do build baseline de `launcher-pc` no Windows (Ambiente Fase B parcial).

---

## Fases de Ambiente (`mu-wsl-windows-build`)

| Fase | Status | Evidências e pendências |
| :--- | :--- | :--- |
| **Ambiente Fase A — Descoberta** | **Concluída** | Hardware, WSL2, Windows, Node, Git, Android Studio/SDK e ausência de VS/NDK/CMake/.NET SDK documentados em [BUILD_ENVIRONMENT.md](./BUILD_ENVIRONMENT.md). |
| **Ambiente Fase B — Builds de referência** | **Parcial (`launcher-pc` validado)** | **`launcher-pc` concluído no Windows** (`C:\dev\mu-launcher`, `lint`/`package`/`make` com exit `0`, gerando `mu-launcher.exe` e `mu-launcher-1.0.0 Setup.exe`). Cliente Windows aguarda Visual Studio 2022 (`v143` x86); cliente Android aguarda NDK + CMake `3.22.1` no Android SDK. |
| **Ambiente Fase C — Automação** | **Não iniciada** | Criar `tools/build-*.ps1` / wrappers WSL somente após os builds manuais da Fase B funcionarem. |

---

## Fases do Produto (`mu-multiplatform-project`)

| Fase | Status | Escopo e critério de aceite |
| :--- | :--- | :--- |
| **Fase 0 — Auditoria e baseline** | **Em progresso (`launcher-pc` reproduzido; C++ bloqueado)** | Clones completos validados; docs gerados e `launcher-pc` compilado/empacotado no Windows (`exit 0`). **Bloqueios restantes da Fase 0:** ausência de Visual Studio 2022 (`v143`), Android NDK/CMake `3.22.1` e pasta `Data/`. |
| **Fase 1 — Cliente Android mínimo** | **Bloqueada (pipeline pronto; aguarda GitHub Actions ou NDK/CMake local)** | Monorepo e workflow `.github/workflows/android-apk-release.yml` enviados para `https://github.com/eusouanderson/muGlok.git` (`main` @ `af35d9f`). **Bloqueios atuais para gerar o APK:** conta GitHub `eusouanderson` retornou `HTTP 422: Actions has been disabled for this user.` no disparo do workflow, e SDK Windows local segue sem `ndk/`, `cmake/3.22.1` e `cmdline-tools/` (além da ausência de `Data/`). Depois do APK gerado, testar em dispositivo/emulador real com `Data/` licenciado e validar logs/UI/IME. |
| **Fase 2 — Gameplay Android e controle touch** | **Não iniciada** | Validar modelos 3D, animações, fontes, multi-touch, IME/teclado virtual, FPS/memória e fluxo mínimo de gameplay em aparelho real. |
| **Fase 3 — Decisão e integração do servidor** | **Em progresso (auditoria de protocolo + testes C++ iniciais)** | Auditoria byte-a-byte e checklist em [PROTOCOL_GATE_OPENMU.md](./PROTOCOL_GATE_OPENMU.md); `5` testes C++ de `PacketManager`/`Protect`/`Login` passando em `client-crossplatform/test/client-network/` (`4ccf124`). **Falta:** decisão formal pelo OpenMU, instalar `.NET SDK`, substituir stub `CSimpleModulus` no Android e validar E2E PC + Android no mesmo servidor local. |
| **Fase 4 — Launcher PC** | **Em progresso (`patcher/`, `server-directory/`, `preload` e UI entregues na `feat/phase4-patcher-domain`)** | Domínios `patcher/` (`13/13` testes, SHA-256, `forceRepair`, rollback) e `server-directory/` (`6/6` testes, seleção, probe TCP online/offline, notícias e fallback), Electron endurecido (`preload.ts` + `contextIsolation: true` + `nodeIntegration: false`), `ServerNewsPanel`, `RepairButton` e `package`/`make` validados (`exit 0`). **Pendente para fechar Fase 4:** teste visual/manual em GUI Windows abrindo o `.exe` e validação com manifest/catálogo HTTP reais. |
| **Fase 5 — Launcher/app Android** | **Não iniciada** | Criar app/fluxo mobile reutilizando o contrato HTTPS de patch/news/status (sem APIs Electron) para atualizar recursos e abrir o cliente Android. |
| **Fase 6 — Serviço comum de configuração e patch** | **Não iniciada** | API HTTPS / manifestos versionados com SHA-256 compartilhados entre PC e Android, sem expor segredos. |
| **Fase 7 — Site e comunidade** | **Não iniciada** | Portal com cadastro/login seguro, download, notícias, status e ranking integrado ao backend compartilhado. |
| **Fase 8 — QA, beta e lançamento** | **Não iniciada** | Testes de rede/latência, aparelhos variados, falhas de atualização, backup/restore, observabilidade, plano de rollback e beta fechado. |

---

## Próximos Passos Imediatos Recomendados

1. **Desbloquear geração do APK Android (escolher uma opção):**
   - **Opção A (CI / GitHub Actions na nuvem):** regularizar/reabilitar o GitHub Actions na conta `eusouanderson` e disparar `.github/workflows/android-apk-release.yml` (manualmente ou via tag `v0.1.0` / Release publicada) para gerar e anexar `MuGlok-android-*-debug.apk` + `.sha256` automaticamente; **ou**
   - **Opção B (Build local no Windows):** instalar no Android Studio → *SDK Manager → SDK Tools* os pacotes **NDK (Side by side)** (`27.0.12077973`), **CMake `3.22.1`** e **Android SDK Command-line Tools** (ou autorizar instalação via `sdkmanager`) para compilar `assembleDebug` localmente em Windows.
2. **Próxima frente solicitada pelo usuário — Fase 3 (Servidor / OpenMU):**
   - Revisar [PROTOCOL_GATE_OPENMU.md](./PROTOCOL_GATE_OPENMU.md) e confirmar o avanço com a **Opção 1** (instalar `.NET SDK`, subir **OpenMU** local e alinhar o cliente PC/Android substituindo o stub `CSimpleModulus` no Android).
3. **Opcional em paralelo (Fase 4 / Fase 6):**
   - Testar visualmente `C:\dev\mu-launcher\out\mu-launcher-win32-x64\mu-launcher.exe` na GUI Windows e iniciar a **Fase 6** (serviço comum HTTPS de configuração/patch/notícias).
