# Estado Atual do Projeto

- **Última atualização:** `2026-12-07`
- **Resumo:** Monorepo em `https://github.com/eusouanderson/muGlok.git`; `launcher-pc` validado na Fase 4 (`19/19` testes + `package`/`make`); APK `v0.1.0-alpha.1` (`arm64-v8a`) publicado na GitHub Release; OpenMU (`net10.0`) compilado no WSL, stub `CSimpleModulus` substituído por `SimpleModulusPortable.cpp` (`8/8` testes C++) e E2E TCP real (`ConnectServer` + `Login 0xC3` + `CharacterList`) aprovado.
- **Tarefa ativa:** `TASK-005` concluída parcialmente no primeiro marco (OpenMU + `CSimpleModulus` + E2E Login/CharList); próxima sub-etapa registrada em `TASK-009` (alinhamento de perfil `Xor32Key`/`Version`/`Serial` e entrada no mapa).
- **Último ponto de retomada:** `OpenMuE2EProbe` passou (`LoginResult.Okay`, `CharacterList` `144B = 8 + 4*34`), OpenMU encerrado de forma limpa (`0` processos em background), testes offline `8/8` passando.
- **Bloqueios:**
  - GitHub Actions na conta `eusouanderson` desabilitado (`HTTP 422`).
  - Pasta `Data/` proprietária ausente e `0` dispositivos em `adb devices` (APK não testado em aparelho real).
  - Visual Studio 2022 (`v143` Win32) ausente no Windows (bloqueia `Main.sln`).
- **Próxima ação:** Implementar suporte a perfil de chaves OpenMU (`Xor32Key` `0xAB...`, `Enc1.dat`/`Dec2.dat`, `"10404"`/`"k1Pk2jcET48mxL3b"`) no cliente (`TASK-009`).

## Última Validação
- `client-network` (WSL): `g++ -std=c++17 -Wall -Wextra` → `8/8` passando (`exit 0`, zero warnings).
- `OpenMuE2EProbe` vs OpenMU `-demo` (WSL TCP `127.0.0.1`): ConnectServer `44405` → `45901`, Welcome `"10404"`, `CSimpleModulus` `0xC3 LoginLongPassword` → `LoginResult.Okay`, `CharacterList` `4` chars × `34B` → `ALL PASSED` (`exit 0`).
- `APK Android (Windows C:\dev\mu-glok)`: `v0.1.0-alpha.1` (`4.605.091` bytes, `apksigner` OK, `sha256sum -c` OK).
- `launcher-pc` (Windows `C:\dev\mu-launcher`): `npm test` (`19/19`), `lint`, `package`, `make` → `exit 0`.

## Riscos / Dúvidas
- **Divergência `Xor32Key` confirmada:** RoxGaming 5.2 usa `{0xE7, 0x6D...}` e OpenMU Season 6 usa `{0xAB, 0x11, 0xCD, 0xFE...}` — sem perfil configurável, o binário do cliente não autenticará diretamente no OpenMU padrão.
- Execução visual em GUI Windows de `mu-launcher.exe` e execução real do APK em aparelho Android ainda pendentes.
