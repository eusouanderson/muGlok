# Estado Atual do Projeto

- **Última atualização:** `2026-12-07`
- **Resumo:** Checkouts Windows, Android SDK (`4,16 GB`) e cache Gradle (`1,66 GB`) migrados de `C:\` para **`I:\MuGlok-Dev\`** com junctions NTFS e política persistida em `AGENTS.md` e `mu-wsl-windows-build`; `C:\` subiu de `9,24 GB` para `16,34 GB` livres (`I:\` com `458,39 GB` livres). Monorepo em `https://github.com/eusouanderson/muGlok.git` (`76aae18`), APK `v0.1.0-alpha.1` publicado e Fase 3 Marco 1 (`OpenMU` + `SimpleModulusPortable` + E2E Login/CharList) validado.
- **Tarefa ativa:** `TASK-009` pendente de início (alinhamento de perfil `Xor32Key`/`Version`/`Serial` e entrada no mapa no cliente).
- **Último ponto de retomada:** `I:\MuGlok-Dev\` validado (`npm test` `19/19` direto em `I:\MuGlok-Dev\mu-launcher`, SDK/NDK/CMake acessíveis direto e via junction em `C:\`, artefatos `.exe` e `.apk` preservados).
- **Bloqueios:**
  - GitHub Actions na conta `eusouanderson` desabilitado (`HTTP 422`).
  - Pasta `Data/` proprietária ausente e `0` dispositivos em `adb devices` (APK não testado em aparelho real).
  - Visual Studio 2022 (`v143` Win32) ausente no Windows (bloqueia `Main.sln`).
- **Próxima ação:** Avançar para `TASK-009` (perfil configurável `Xor32Key`/`Enc1-Dec2`/`Version`/`Serial` para OpenMU).

## Última Validação
- `Migração I:\MuGlok-Dev\` (Windows): `robocopy` (`FALHA: 0`), junctions NTFS verificadas (`Sdk` e `.gradle`), `I:\MuGlok-Dev\mu-launcher` `npm test` → `19/19` passando (`exit 0`); `C:\` `16,34 GB` livres, `I:\` `458,39 GB` livres.
- `client-network` (WSL): `g++ -std=c++17 -Wall -Wextra` → `8/8` passando (`exit 0`, zero warnings).
- `OpenMuE2EProbe` vs OpenMU `-demo` (WSL TCP `127.0.0.1`): `E2E_OPENMU_PROBE: ALL PASSED` (`exit 0`).
- `APK Android v0.1.0-alpha.1` (`arm64-v8a`): `apksigner` OK, `sha256sum -c` OK (`4.605.091` bytes).

## Riscos / Dúvidas
- **Divergência `Xor32Key` confirmada:** RoxGaming 5.2 usa `{0xE7, 0x6D...}` e OpenMU Season 6 usa `{0xAB, 0x11, 0xCD, 0xFE...}` — `TASK-009` resolverá com perfil configurável.
- Em futuros rebuilds NDK de `I:\MuGlok-Dev\mu-glok`, limpar `app\.cxx` caso haja referências antigas a `C:\dev\mu-glok`.
