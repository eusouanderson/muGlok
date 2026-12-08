# Handoff de Sessão — MuGlok

## Estado
`TASK-009` concluída e validada no WSL/C++: perfil `ProtocolProfile` (`roxgaming52` / `openmu_s6`) integrado no código compartilhado PC + Android (`Main.vcxproj`, `StreamPacketEngine.h`, `PacketManager.cpp`, `GameServerBootstrap.cpp`, `GameClientRuntimeConfig.*`, `CMakeLists.txt`), `10/10` testes offline aprovados e `OpenMuE2EProbe` aprovado até `EnterGame` (`MapId=0 X=140 Y=118 Dir=0`) com criptografia `CSimpleModulus` bidirecional (`C→S` e `S→C`).

## Concluído
- `TASK-001` a `TASK-005` + `DEC-004` (`I:\MuGlok-Dev\`) + `TASK-009` (`ProtocolProfile`, `10/10` testes, `tools/run-openmu.sh`, E2E até `CharacterInformation`).

## Em andamento
- Nenhuma tarefa em execução; servidor OpenMU transitório encerrado (`0` processos em background).

## Próximos passos
1. **Cliente PC (`TASK-006`):** instalar Visual Studio 2022 Build Tools (`v143` Win32 + Windows 10 SDK) em `I:\MuGlok-Dev\` (mediante autorização do usuário) e apontar pasta `Data/` licenciada para compilar `Main.exe` (`Main.sln`) e testar conexão PC ↔ `./tools/run-openmu.sh`.
2. **Servidor/Protocolo:** gerar utilitário/chaves `Enc1.dat`/`Dec2.dat` do perfil `openmu_s6` e expandir E2E para criação de personagem, movimento (`Walk`) e persistência fora do modo `-demo` (SQLite/PostgreSQL).
3. **Android (`TASK-007`):** testar APK em aparelho/emulador real com `Data/` licenciado.

## Testes
- `client-network` offline (`PacketAndProtectTests.cpp`, WSL): `10/10` passando (`exit 0`, zero warnings).
- `OpenMuE2EProbe` vs OpenMU `-demo` (WSL TCP `127.0.0.1`): `E2E_OPENMU_PROBE: ALL PASSED` até `CharacterInformation` (`MapId=0 X=140 Y=118 Dir=0`, `exit 0`).
- `I:\MuGlok-Dev\mu-launcher` (`npm test` em `I:\`): `19/19` passando (`exit 0`).
- `Main.sln` (PC Windows): **não compilado** (VS 2022 `v143` ausente em `C:\` e `D:\`).

## Alertas
- Nunca declarar `Main.exe` PC compilado ou conectado até instalar VS 2022 (`v143` Win32) + SDK e rodar o build real em `I:\MuGlok-Dev\mu-glok`.
- Manter builds/SDKs/caches Windows sempre em `I:\MuGlok-Dev\` (`458,39 GB` livres) e nunca em `C:\`.
