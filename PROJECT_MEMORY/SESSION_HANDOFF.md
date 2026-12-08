# Handoff de Sessão — MuGlok

## Estado
Workspace Windows completo (`mu-glok`, `mu-launcher`, `_bundles`, `Android\Sdk` e `.gradle`) migrado de `C:\` para **`I:\MuGlok-Dev\`** (`DEC-004`), liberando `7,10 GB` em `C:\` (`16,34 GB` livres) com `458,39 GB` livres em `I:\`, e política persistida em `AGENTS.md` e `mu-wsl-windows-build`.

## Concluído
- `TASK-001` a `TASK-005` concluídas (`launcher-pc` `19/19`, APK `v0.1.0-alpha.1` publicado, `OpenMU` `.NET 10` no WSL + `SimpleModulusPortable` `8/8` + `OpenMuE2EProbe` aprovado).
- `DEC-004`: migração via `robocopy` (`FALHA: 0`) para `I:\MuGlok-Dev\`, junctions NTFS configuradas em `C:\Users\Administrador\AppData\Local\Android\Sdk` e `C:\Users\Administrador\.gradle`, `local.properties` atualizado e `npm test` (`19/19`) validado direto em `I:\MuGlok-Dev\mu-launcher`.

## Em andamento
- Nenhuma tarefa em execução no momento.

## Próximos passos
1. Executar `TASK-009`: implementar perfil configurável `Xor32Key` (`0xAB...` OpenMU vs `0xE7...` RoxGaming), `Version`/`Serial` (`10404`/`k1Pk2jcET48mxL3b`) e `Enc1.dat`/`Dec2.dat` no cliente PC/Android + E2E até `EnterGame`/movimento/persistência.
2. Quando houver aparelho/emulador + `Data/` licenciado, executar `TASK-007` (teste real do APK em runtime).
3. Opcional: validar visualmente `I:\MuGlok-Dev\mu-launcher\out\mu-launcher-win32-x64\mu-launcher.exe` (`TASK-008`).

## Testes
- `I:\MuGlok-Dev\mu-launcher` (`npm test` no disco `I:\`): `19/19` passando (`exit 0`).
- `client-network` offline (`PacketAndProtectTests.cpp`, WSL): `8/8` passando (`exit 0`).
- `OpenMuE2EProbe` vs OpenMU `-demo` (WSL `127.0.0.1`): `E2E_OPENMU_PROBE: ALL PASSED` (`exit 0`).

## Alertas
- **Nunca** voltar a criar checkouts Windows, SDKs ou caches em `C:\`; usar sempre `I:\MuGlok-Dev\` (`/mnt/i/MuGlok-Dev`).
- Em rebuilds NDK de `I:\MuGlok-Dev\mu-glok`, limpar `app\.cxx` se necessário e manter `CMAKE_BUILD_PARALLEL_LEVEL=2` e `--max-workers=1`.
