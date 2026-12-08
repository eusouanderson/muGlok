# Registro de Decisões — MuGlok

## DEC-001 — Unificação em monorepo (`https://github.com/eusouanderson/muGlok.git`)
- **Data:** `2026-12-07`
- **Status:** Aceita
- **Contexto:** O workspace possuía dois repositórios Git aninhados (`client-crossplatform/` e `launcher-pc/`), além de `docs/`, `AGENTS.md` e `.agents/` na raiz, sendo solicitado envio único com pipeline de APK para `eusouanderson/muGlok.git`.
- **Opções consideradas:** (1) Submódulos Git; (2) Monorepo unificado com backups `.bundle` do histórico original.
- **Decisão:** Adotar monorepo em `main` preservando os backups completos em bundle fora do Git (`scratch/*.bundle`) e sanitizando IPs/caches upstream antes do push.
- **Justificativa:** Evita gitlinks quebrados e simplifica CI/CD e versionamento coordenado entre cliente, launcher e docs.
- **Consequências e trade-offs:** Histórico pré-monorepo dos sub-repositórios fica nos `.bundle` de backup e nos forks de origem; `.gitignore` unificado protege contra binários e caches.
- **Impacto:** `.gitignore`, `README.md`, `docs/BASELINE.md`.

## DEC-002 — Build local do APK Android no Windows + publicação na GitHub Release via `gh release`
- **Data:** `2026-12-07`
- **Status:** Aceita (com autorização explícita do usuário)
- **Contexto:** Ao tentar disparar `.github/workflows/android-apk-release.yml`, a API do GitHub retornou `HTTP 422: Actions has been disabled for this user.` (bloqueio na conta `eusouanderson`). O usuário autorizou gerar o APK localmente e enviá-lo para Releases.
- **Opções consideradas:** (1) Aguardar reabilitação da conta no suporte GitHub; (2) Instalar `cmdline-tools`, `cmake/3.22.1`, `ndk/27.0.12077973` e `build-tools/35.0.0` no SDK Windows oficial, compilar em checkout isolado `C:\dev\mu-glok` e anexar o APK via `gh release create`.
- **Decisão:** Executar build local em `C:\dev\mu-glok` com `-PmuAutoSyncClientData=false`, mantendo o workflow `.github/workflows/android-apk-release.yml` versionado para quando o Actions estiver ativo.
- **Justificativa:** Desbloqueia imediatamente a entrega verificável do APK sem alterar `PATH` global nem commitar binários no Git.
- **Consequências e trade-offs:** O APK gerado no alpha não embute `Data/` proprietário e exige validação em dispositivo real (`TASK-007`) quando assets licenciados estiverem disponíveis.
- **Impacto:** `C:\Users\Administrador\AppData\Local\Android\Sdk`, `C:\dev\mu-glok`, `docs/`, GitHub Release `v0.1.0-alpha.1`.

## DEC-003 — Servidor Compartilhado Fase 3 (OpenMU vs custom)
- **Data:** `2026-12-07`
- **Status:** Aceita
- **Contexto:** Auditoria inicial documentada em `docs/PROTOCOL_GATE_OPENMU.md` identificou incompatibilidades potenciais e um stub `memcpy` de `CSimpleModulus` em `LegacyClientRuntime.cpp` no Android. O usuário autorizou o uso do OpenMU, preparo do `.NET SDK` e remoção do stub.
- **Opções consideradas:** (1) Adotar OpenMU (`.NET 10`) em servidor local isolado e alinhar o cliente PC/Android; (2) Adaptar/criar servidor exclusivo para as chaves/versão exatas do RoxGaming 5.2.
- **Decisão:** Adotada Opção 1 (`MUnique/OpenMU` @ `e9662579f`, `.NET 10.0.404 SDK` em `/home/bob/.dotnet` no WSL) + implementação portável real `CSimpleModulus` em `source/Platform/SimpleModulusPortable.cpp`.
- **Justificativa:** Server maduro MIT, paridade PC × Android e gate E2E real validado (`ConnectServer`, `Welcome`, `Login 0xC3` e `CharacterList`).
- **Consequências e trade-offs:** Descoberto no E2E que RoxGaming 5.2 usa `Xor32Key` custom (`0xE7...`), versão `"10405"` e porta fallback `55901`, enquanto OpenMU Season 6 usa `DefaultKeys.Xor32Key` (`0xAB...`), versão `"10404"` (`k1Pk2jcET48mxL3b`) e GameServer `45901`. Cliente precisará de perfil configurável para OpenMU antes do gameplay completo.
- **Impacto:** `docs/PROTOCOL_GATE_OPENMU.md`, `client-crossplatform/source/Platform/LegacyClientRuntime.cpp`, `client-crossplatform/source/Platform/SimpleModulusPortable.cpp`, `client-crossplatform/android/app/src/main/cpp/CMakeLists.txt`.

## DEC-004 — Migração de builds, Android SDK e caches Windows de `C:\` para `I:\MuGlok-Dev\`
- **Data:** `2026-12-07`
- **Status:** Aceita
- **Contexto:** O volume `C:\` (`111,68 GB`) atingiu apenas `9,24 GB` livres, enquanto `I:\` (`465,74 GB` NTFS fixo) estava 100% vazio (`465,63 GB` livres).
- **Opções consideradas:** (1) Limpar caches perdendo builds incrementais; (2) Mover checkouts (`mu-glok`, `mu-launcher`, `_bundles`), Android SDK (`4,16 GB`) e `.gradle` (`1,66 GB`) para `I:\MuGlok-Dev\` via `robocopy` e manter junctions NTFS em `C:\` para Android Studio / Gradle.
- **Decisão:** Adotada Opção 2 (`I:\MuGlok-Dev\` como raiz oficial de desenvolvimento/cache Windows, registrada em `AGENTS.md` e `.agents/skills/mu-wsl-windows-build/`).
- **Consequências e trade-offs:** `C:\` liberou `7,10 GB` (subindo para `16,34 GB` livres) e `I:\` ficou com `458,39 GB` livres; futuros rebuilds NDK de `mu-glok` no novo caminho exigirão atualizar/limpar `app\.cxx` se houver paths antigos em caches CMake.
- **Impacto:** `AGENTS.md`, `.agents/skills/mu-wsl-windows-build/`, `docs/BUILD_ENVIRONMENT.md`, `PROJECT_MEMORY/`, `I:\MuGlok-Dev\`.
