# Handoff de Sessão — MuGlok

## Estado
`TASK-006` concluída: Visual Studio 2022 Build Tools instalado em `I:\MuGlok-Dev\VS2022BuildTools` (`MSBuild 17.14.60.43110`, MSVC `14.44.35207` Win32/x86, ATL/MFC, Windows SDK `10.0.26100.0`), correções Win32 aplicadas, **`Main.exe` compilado (`MSBUILD_EXIT=0`, `7.252.480` bytes, SHA-256 `D4DCAF361BE73306AC82A8C58EEB175D4151B15EDD10A98D9A5FFB7B1B0DFA58`)** e staging isolado montado em `I:\MuGlok-Dev\run-pc-test\` usando `I:\MuExemploComData\Data` via junctions (preservando o exemplo intacto), `Configs.xtm`/`CustomJewel.xtm` gerados por `tools/gen_client_configs.cpp` e `client_runtime.ini` com `ProtocolProfile=openmu_s6`.

## Concluído
- `TASK-001` a `TASK-005`, `DEC-004` (`I:\MuGlok-Dev\`), `TASK-009` (`ProtocolProfile` + `10/10` testes + E2E OpenMU) e `TASK-006` (VS 2022 Build Tools + `Main.exe` PC + `tools/gen_client_configs.cpp` + staging `I:\MuGlok-Dev\run-pc-test\`).

## Em andamento
- Nenhuma tarefa em execução; servidor OpenMU transitório encerrado (`0` processos em background) e cliente PC aguardando abertura manual em sessão gráfica (`TASK-010`).

## Próximos passos
1. **Teste ao vivo Cliente PC ↔ OpenMU (`TASK-010`):** subir `./tools/run-openmu.sh` no WSL e abrir `I:\MuGlok-Dev\run-pc-test\Main.exe` no Windows para validar tela inicial, lista de servidores, login (`test0` / `test0`), seleção/criação de personagem e movimentação em Lorencia.
2. **E2E e persistência OpenMU:** após validar PC ao vivo, testar criação de personagem, movimento (`Walk`) e persistência em OpenMU; em seguida validar também o Android (`TASK-007`) reutilizando `I:\MuExemploComData\Data`.
3. **Launcher PC (`TASK-008`):** validar `I:\MuGlok-Dev\mu-launcher\out\mu-launcher-win32-x64\mu-launcher.exe` na GUI Windows apontando para o novo `Main.exe`.

## Testes
- `MSBuild` (`Main.sln`, `Release|x86` → `Global Release|Win32`, `$env:CL="/MP2"`, `/m:1`): **`MSBUILD_EXIT=0`** (`Main.exe` `7.252.480` bytes).
- `gen_client_configs.exe` (MSVC x86): `exit 0` com auto-validação (`Configs.xtm` `308 B`, `CustomJewel.xtm` `2.700 B`).
- `client-network` offline (`PacketAndProtectTests.cpp`, WSL): `10/10` passando (`exit 0`, zero warnings).
- `OpenMuE2EProbe` vs OpenMU `-demo` (WSL TCP `127.0.0.1`): `E2E_OPENMU_PROBE: ALL PASSED` até `CharacterInformation` (`MapId=0 X=140 Y=118 Dir=0`, `exit 0`).
- `I:\MuGlok-Dev\mu-launcher` (`npm test` em `I:\`): `19/19` passando (`exit 0`).

## Alertas
- **Nunca modificar `I:\MuExemploComData`:** o staging em `I:\MuGlok-Dev\run-pc-test\` usa junctions somente-leitura de estrutura; qualquer alteração de config deve ocorrer apenas em `I:\MuGlok-Dev\run-pc-test\`.
- **Proteção térmica em builds futuros:** manter sempre `$env:CL="/MP2"` e `/m:1 /p:BuildInParallel=false /p:MultiProcessorCompilation=false` no `MSBuild.exe` (e `CMAKE_BUILD_PARALLEL_LEVEL=2` / `--max-workers=1` no Android NDK).
- Nunca declarar que `Main.exe` loga/renderiza com `I:\MuExemploComData\Data` até executar `TASK-010` ao vivo.
