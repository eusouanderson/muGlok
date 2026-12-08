# Handoff de Sessão — MuGlok

## Estado
`TASK-004` concluída e verificada: APK Debug Android (`arm64-v8a`, sem `Data/`) compilado no Windows, validado (`apksigner` + SHA-256 + conteúdo ZIP) e publicado na GitHub Release `v0.1.0-alpha.1`.

## Concluído
- `TASK-001`, `TASK-002` (`launcher-pc` validado no Windows), `TASK-003` (monorepo em `https://github.com/eusouanderson/muGlok.git` + workflow CI + testes C++ `5/5`).
- `TASK-004`: APK `MuGlok-android-v0.1.0-alpha.1-arm64-v8a-debug.apk` (`4.605.091` bytes, SHA-256 `1a7ddde6e86136c4eaecfa91e0569f9d211ca083f94aa0600365c98c3d495ce9`) publicado em `v0.1.0-alpha.1` no GitHub.
- `project-memory-orchestrator` corrigida em `.agents/skills/project-memory-orchestrator/SKILL.md`, vinculada em `AGENTS.md` e `PROJECT_MEMORY/` atualizado.

## Em andamento
- Nenhuma tarefa em execução no momento.

## Próximos passos
1. Confirmar com o usuário início de `TASK-005` (Fase 3 — Servidor / OpenMU, instalação do `.NET SDK` no Windows e substituição do stub `CSimpleModulus` em `LegacyClientRuntime.cpp`).
2. Quando houver aparelho/emulador + `Data/` licenciado, executar `TASK-007` (teste real do APK em runtime).
3. Opcional: executar `TASK-008` (validação visual em GUI Windows de `mu-launcher.exe`).

## Testes
- `client-network` (WSL): `5/5` passando (`exit 0`).
- `launcher-pc` (Windows): `19/19` passando (`exit 0`).
- `APK arm64-v8a` (Windows): `gradlew.bat` `exit 0`, `apksigner verify` `exit 0`, `sha256sum -c` `OK`, `0` entradas em `assets/Data/` (não executado em dispositivo real).

## Alertas
- Sempre limitar paralelismo do Ninja no host Windows (`CMAKE_BUILD_PARALLEL_LEVEL=2`, `--max-workers=1`) para evitar sobrecarga/desligamento (`EventLog 6008`).
- Não declarar o APK funcional em dispositivo real até existir teste em aparelho/emulador com `Data/` licenciado (`TASK-007`).
- Manter Git WSL restrito a `/home/bob/MuGlok` e builds Windows restritos a `C:\dev\mu-glok` / `C:\dev\mu-launcher`.
