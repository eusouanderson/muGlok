# Estado Atual do Projeto

- **Última atualização:** `2026-12-07`
- **Resumo:** `TASK-006` concluída: **Visual Studio 2022 Build Tools** (`v143` Win32/x86 + ATL/MFC + Windows SDK `10.0.26100.0`) instalado em `I:\MuGlok-Dev\VS2022BuildTools` (`C:` com `11,64 GB` livres; `I:` com `452,77 GB` livres), regressões Win32 corrigidas e **`Main.exe` compilado com `MSBUILD_EXIT=0`** (`7.252.480` bytes, SHA-256 `D4DCAF361BE73306AC82A8C58EEB175D4151B15EDD10A98D9A5FFB7B1B0DFA58`). Também criada ferramenta `tools/gen_client_configs.cpp`, validado que `I:\MuExemploComData\Data\Enc1.dat`/`Dec2.dat` usam exatamente as chaves `SimpleModulus` do OpenMU (`OpenMuSeason6`) e montado staging isolado em `I:\MuGlok-Dev\run-pc-test\` (mantendo `I:\MuExemploComData` intacto).
- **Tarefa ativa:** `TASK-010` — Teste ao vivo da GUI PC `I:\MuGlok-Dev\run-pc-test\Main.exe` conectando no OpenMU local (`./tools/run-openmu.sh`).
- **Último ponto de retomada:** `Main.exe` compilado e verificado via `dumpbin /dependents`, `Configs.xtm`/`CustomJewel.xtm` gerados e auto-validados (`127.0.0.1:44405`, `1.04.04`, `k1Pk2jcET48mxL3b`), staging `I:\MuGlok-Dev\run-pc-test\` pronto; suíte offline C++ (`PacketAndProtectTests`) re-validada (`10/10` passando). OpenMU e `Main.exe` ainda não foram iniciados juntos em sessão gráfica.
- **Bloqueios:**
  - **APK Android (`TASK-007`):** `0` dispositivos em `adb devices` (já há `Data/` de exemplo disponível em `I:\MuExemploComData\Data`).
  - GitHub Actions na conta `eusouanderson` desabilitado (`HTTP 422`).
- **Próxima ação:** Subir `./tools/run-openmu.sh` e abrir `I:\MuGlok-Dev\run-pc-test\Main.exe` no Windows para testar boot com `Data/`, login (`test0` / `test0`), seleção de personagem e entrada em Lorencia.

## Última Validação
- `MSBuild` (`Main.sln`, `Release|x86` → `Global Release|Win32`, `$env:CL="/MP2"`, `/m:1`): **`MSBUILD_EXIT=0`** → `Main.exe` (`7.252.480` bytes, SHA-256 `D4DCAF361BE73306AC82A8C58EEB175D4151B15EDD10A98D9A5FFB7B1B0DFA58`).
- `dumpbin /dependents Main.exe`: única DLL não-Windows requerida é `wzAudio.dll` (que puxa `vorbisfile.dll` → `ogg.dll`); todas presentes em `I:\MuGlok-Dev\run-pc-test\`.
- `gen_client_configs.exe` (MSVC x86): `exit 0`, auto-validação via `CProtect::ReadMainFile` (`308 B`) + `CProtect::ReadCustomJewelConfig` (`2700 B`) OK.
- `client-network` (WSL): `g++ -std=c++17 -Wall -Wextra` → `10/10` passando (`exit 0`, zero warnings após todos os ajustes Win32).
- `OpenMuE2EProbe` vs OpenMU `-demo` (WSL TCP `127.0.0.1`): `ALL PASSED` até `CharacterInformation` (`exit 0`).
- `I:\MuGlok-Dev\mu-launcher` (`npm test` em `I:\`): `19/19` passando (`exit 0`).
- `APK Android v0.1.0-alpha.1` (`arm64-v8a`): `apksigner` OK, `sha256sum -c` OK (`4.605.091` bytes).

## Riscos / Dúvidas
- **Execução visual/GUI não testada:** `Main.exe` foi compilado e linkado (`exit 0`) com staging montado, porém ainda não foi aberto em sessão gráfica do Windows contra o OpenMU nem testado com os assets de `I:\MuExemploComData\Data` (pode haver ajustes visuais ou de versão de `.bmd`s entre cliente 1.05.25 e Season 6 OpenMU `10404`).
- `android/app/src/main/cpp` (APK Android) ainda não foi recompilado após a última edição em `ZzzCharacter.cpp`/`ZzzInfomation.cpp`/`OpenGLESRenderBackend.cpp` (todas protegidas por `#ifdef`, mas vale rodar um build Android antes da próxima release APK).
