# Handoff de Sessão — MuGlok

## Estado
`TASK-005` (Fase 3 Marco 1) concluída e validada: OpenMU local compilado com `.NET 10` no WSL, stub `CSimpleModulus` substituído por `SimpleModulusPortable.cpp` (`8/8` testes C++) e gate TCP real E2E (`OpenMuE2EProbe`) aprovado contra OpenMU (`ConnectServer` `44405`→`45901`, `Login 0xC3` `Okay`, `CharacterList` `144B`).

## Concluído
- `TASK-001`, `TASK-002` (`launcher-pc` validado), `TASK-003` (monorepo `muGlok.git`), `TASK-004` (Release `v0.1.0-alpha.1` publicada com APK `arm64-v8a`).
- `TASK-005`: `.NET 10.0.404 SDK` instalado em `/home/bob/.dotnet`; `server-openmu` (`e9662579f`, gitignored) compilado; `SimpleModulusPortable.cpp` criado e conectado ao Android CMake; `PacketAndProtectTests.cpp` expandido para `8/8`; `OpenMuE2EProbe.cpp` validado contra OpenMU `-demo`.

## Em andamento
- Nenhuma tarefa em execução; servidor OpenMU transitório encerrado (`0` processos em background).

## Próximos passos
1. Autorizar e executar `TASK-009`: implementar perfil configurável `Xor32Key` (`0xAB...` OpenMU vs `0xE7...` RoxGaming), `Version`/`Serial` (`10404`/`k1Pk2jcET48mxL3b`) e `Enc1.dat`/`Dec2.dat` no cliente PC/Android, além de estender E2E até `EnterGame`/movimento/persistência.
2. Gerar nova Release Android quando `Xor32Key` e `SimpleModulusPortable` estiverem integrados ao fluxo de jogo (mantendo `CMAKE_BUILD_PARALLEL_LEVEL=2` e `--max-workers=1` no Windows).
3. Testar APK em aparelho/emulador real assim que assets `Data/` licenciados estiverem disponíveis (`TASK-007`).

## Testes
- `client-network` offline (`PacketAndProtectTests.cpp`, WSL): `8/8` passando (`exit 0`, `-Wall -Wextra` sem warnings).
- `OpenMuE2EProbe` contra OpenMU `-demo` (WSL `127.0.0.1`): `E2E_OPENMU_PROBE: ALL PASSED` (`exit 0`).
- `launcher-pc` (Windows): `19/19` passando (`exit 0`).
- `APK arm64-v8a` (`v0.1.0-alpha.1`, Windows): `apksigner verify` `exit 0`, `sha256sum -c` `OK` (sem `Data/`, não executado em dispositivo).

## Alertas
- `Xor32Key` do RoxGaming 5.2 (`0xE7...`) difere do padrão OpenMU (`0xAB...`); `GameServerBootstrap.cpp` e `StreamPacketEngine.h` precisam do perfil OpenMU antes de testar o app Android completo contra o OpenMU.
- Sempre limitar paralelismo no Windows (`CMAKE_BUILD_PARALLEL_LEVEL=2`, `--max-workers=1`) e no `.NET` (`-m:2 /p:BuildInParallel=false`) para proteger o PC.
