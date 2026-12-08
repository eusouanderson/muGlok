# Histórico de Mudanças Relevantes — MuGlok

## 2026-12-07 — Monorepo, SDK Android, Ativação de `PROJECT_MEMORY` e Release `v0.1.0-alpha.1`
- **Tarefas:** `TASK-001` (DONE), `TASK-002` (DONE), `TASK-003` (DONE), `TASK-004` (DONE)
- **Mudanças:**
  - Persistido `AGENTS.md` e skills em `.agents/skills/` (`mu-*` + correção estrutural de `project-memory-orchestrator/SKILL.md`).
  - Entregue domínio `patcher/` (`13/13` testes) e `server-directory/` (`6/6` testes) + `preload.ts` em `launcher-pc/` (`cd7893f` em `C:\dev\mu-launcher`), além de `5` testes C++ em `client-crossplatform/test/client-network/` (`4ccf124`).
  - Consolidado monorepo em `https://github.com/eusouanderson/muGlok.git` (`af35d9f`, `9e588ae`) com `client_runtime.ini` sanitizado (`127.0.0.1`), caches upstream limpos (~606 MB removidos) e workflow `.github/workflows/android-apk-release.yml`.
  - Instalados `cmdline-tools/latest`, `cmake/3.22.1`, `ndk/27.0.12077973` e `build-tools/35.0.0` no SDK Windows e criado checkout isolado `C:\dev\mu-glok`.
  - Ativada pasta `PROJECT_MEMORY/` na raiz com estado real auditado.
  - Compilado `MuGlok-android-v0.1.0-alpha.1-arm64-v8a-debug.apk` (`4.605.091` bytes, sem `Data/`) em modo leve (`CMAKE_BUILD_PARALLEL_LEVEL=2`, `--max-workers=1`) e publicado na GitHub Release `v0.1.0-alpha.1`.
- **Validação:**
  - `g++ -std=c++17` (`client-network`): `5/5` passando (`exit 0`).
  - `launcher-pc`: `npm test` (`19/19`), `npm run lint`, `npm run package` e `npm run make` (`exit 0`).
  - `gradlew.bat` (`arm64-v8a`, `-PmuAutoSyncClientData=false`): `exit 0` (`12s`).
  - `sha256sum -c`: `OK` (`1a7ddde6e86136c4eaecfa91e0569f9d211ca083f94aa0600365c98c3d495ce9`); `apksigner.bat verify --print-certs`: `exit 0`; `zipfile`: `AndroidManifest.xml`, `classes.dex`, `lib/arm64-v8a/libmu_android_bootstrap.so` (`14.031.840` bytes), `assets/client_runtime.ini` (`127.0.0.1`), `0` entradas em `assets/Data/`.
- **Pendências:** Iniciar `TASK-005` (Fase 3 — Servidor / OpenMU + `.NET SDK` + remoção do stub `CSimpleModulus`), testar APK com `Data/` em aparelho real (`TASK-007`) e validar GUI de `mu-launcher.exe` (`TASK-008`).

## 2026-12-07 — Fase 3 Marco 1: OpenMU Local (.NET 10), `CSimpleModulus` Portável e E2E TCP Real
- **Tarefas:** `TASK-005` (DONE), `TASK-009` (TODO)
- **Mudanças:**
  - Adicionado `server-openmu/` ao `.gitignore`; instalado `.NET 10.0.404 SDK` no WSL (`/home/bob/.dotnet`); clonado e compilado `MUnique/OpenMU` (`e9662579f`).
  - Implementado `client-crossplatform/source/Platform/SimpleModulusPortable.cpp` (substituindo o stub `memcpy` em `LegacyClientRuntime.cpp` e vinculado em `android/app/src/main/cpp/CMakeLists.txt`).
  - Expandida suíte offline `PacketAndProtectTests.cpp` para `8` testes (incluindo `CSimpleModulus` + paridade com `CPacketManager`), atualizado `.github/workflows/android-apk-release.yml` e criado `OpenMuE2EProbe.cpp` (teste E2E TCP opt-in).
  - Documentadas em `docs/PROTOCOL_GATE_OPENMU.md` as divergências reais detectadas (`Xor32Key` `0xAB...` vs `0xE7...`, `"10404"`/`"k1Pk2jcET48mxL3b"` e porta GameServer `45901`).
- **Validação:**
  - `dotnet build MUnique.OpenMU.Startup.csproj -c Release -m:2 /p:BuildInParallel=false`: `0` erros.
  - `g++ -std=c++17 -Wall -Wextra` (`PacketAndProtectTests.cpp`): `Total: 8, Passed: 8, Failed: 0` (zero warnings).
  - `OpenMuE2EProbe` contra OpenMU `-demo`: `ConnectServer` (`44405`→`45901`), `Welcome` (`"10404"`), `Login 0xC3` cifrado com `CSimpleModulus::Encrypt` (`LoginResult.Okay`), `CharacterList` (`144B` = `8 + 4*34`) → `E2E_OPENMU_PROBE: ALL PASSED` (`exit 0`).
- **Pendências:** Alinhar perfil `Xor32Key`/chaves/versão no cliente (`TASK-009`), testar APK com `Data/` em aparelho real (`TASK-007`) e validar GUI de `mu-launcher.exe` (`TASK-008`).

## 2026-12-07 — Migração de Ambiente Windows para `I:\MuGlok-Dev\` (`DEC-004`)
- **Tarefas:** Manutenção de ambiente (`DEC-004` Aceita)
- **Mudanças:**
  - Migrados `C:\dev\mu-glok`, `C:\dev\mu-launcher`, `C:\dev\_bundles`, `Android\Sdk` (`4,16 GB`) e `.gradle` (`1,66 GB`) para `I:\MuGlok-Dev\` via `robocopy`, mantendo junctions NTFS de compatibilidade em `C:\Users\Administrador\AppData\Local\Android\Sdk` e `C:\Users\Administrador\.gradle`.
  - Atualizado `I:\MuGlok-Dev\mu-glok\client-crossplatform\android\local.properties` para `I:\MuGlok-Dev\Android\Sdk` e criado `I:\MuGlok-Dev\caches\npm`.
  - Persistida política de armazenamento `I:\MuGlok-Dev\` em `AGENTS.md`, `.agents/skills/mu-wsl-windows-build/` (`SKILL.md` e `references/comandos-build.md`), `README.md`, `docs/` e `PROJECT_MEMORY/`.
- **Validação:**
  - `robocopy`: `FALHA: 0` em todas as cópias; `C:\` passou de `9,24 GB` para `16,34 GB` livres; `I:\` com `458,39 GB` livres.
  - `Get-Item` nas junctions: apontando corretamente para `I:\MuGlok-Dev\Android\Sdk` e `I:\MuGlok-Dev\caches\gradle`; `cmake.exe` e NDK toolchain acessíveis.
  - `I:\MuGlok-Dev\mu-launcher` (`npm test` com `npm_config_cache=I:\MuGlok-Dev\caches\npm`): `13/13` + `6/6` = `19/19` passando (`exit 0`); artefatos `mu-launcher.exe` e `app-debug.apk` preservados.
- **Pendências:** `TASK-009` (`Xor32Key` / perfil OpenMU no cliente), `TASK-007` (device + `Data/`) e `TASK-008` (GUI `mu-launcher.exe`).

## 2026-12-07 — Fase 3 Marco 2: `ProtocolProfile` Compartilhado PC/Android, `tools/run-openmu.sh` e E2E até `EnterGame`
- **Tarefas:** `TASK-009` (DONE)
- **Mudanças:**
  - Criado `client-crossplatform/source/Platform/ProtocolProfile.h/.cpp` (`RoxGaming52` e `OpenMuSeason6`) e integrado a `StreamPacketEngine.h`, `PacketManager.cpp`, `GameServerBootstrap.cpp`, `GameClientRuntimeConfig.h/.cpp`, `Main.vcxproj`, `Main.vcxproj.filters`, `android/app/src/main/cpp/CMakeLists.txt` e `.github/workflows/android-apk-release.yml`.
  - Expandida suíte offline `PacketAndProtectTests.cpp` para `10` casos e `OpenMuE2EProbe.cpp` com decifração S→C (`CSimpleModulus`) e entrada no mundo (`SelectCharacter` `0xF3 0x03` → `CharacterInformation`).
  - Criado script executável `tools/run-openmu.sh` para subir o OpenMU local no WSL.
- **Validação:**
  - `g++ -std=c++17 -Wall -Wextra` (`PacketAndProtectTests.cpp`): `Total: 10, Passed: 10, Failed: 0` (zero warnings).
  - `OpenMuE2EProbe` contra OpenMU `-demo`: ConnectServer `44405`→`45901`, Welcome `"10404"`, Login `0xC3` (`Okay`), `CharacterList` (`144B`), `SelectCharacter` `"test0Dk"` → `GS Decrypted 0xC3 (71B)` (`MapId=0 X=140 Y=118 Dir=0`) → `E2E_OPENMU_PROBE: ALL PASSED` (`exit 0`).
- **Pendências:** `TASK-006` (instalar VS 2022 Build Tools `v143` Win32 + SDK + `Data/` para compilar `Main.exe`), `TASK-007` (device Android + `Data/`) e `TASK-008` (GUI `mu-launcher.exe`).
