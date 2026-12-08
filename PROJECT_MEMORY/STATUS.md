# Estado Atual do Projeto

- **Última atualização:** `2026-12-07`
- **Resumo:** `TASK-009` concluída no alinhamento de protocolo PC ↔ Android ↔ OpenMU: criado módulo compartilhado `ProtocolProfile` (`roxgaming52` / `openmu_s6`), integrado em `StreamPacketEngine.h`, `PacketManager.cpp`, `GameServerBootstrap.cpp`, `GameClientRuntimeConfig.*`, `Main.vcxproj` e `CMakeLists.txt`; suíte offline C++ expandida para `10/10`, E2E TCP bidirecional validado até `SelectCharacter`/`CharacterInformation` (`0xC3 0xF3 0x03`, `MapId=0 X=140 Y=118`) contra OpenMU local e script `tools/run-openmu.sh` entregue. Builds/caches Windows seguem isolados em `I:\MuGlok-Dev\`.
- **Tarefa ativa:** Aguardando desbloqueio do build PC Windows (`TASK-006`: instalação do Visual Studio 2022 Build Tools `v143` Win32 + Windows 10 SDK e pasta `Data/` licenciada) ou avanço para `TASK-010` (serviço HTTPS / Fase 6 / testes adicionais).
- **Último ponto de retomada:** `OpenMuE2EProbe` aprovado até entrada no mapa (`MapId=0 X=140 Y=118 Dir=0`), OpenMU encerrado (`0` processos em background), `10/10` testes C++ passando.
- **Bloqueios:**
  - **Build do cliente PC (`Main.sln`, `TASK-006`):** Visual Studio 2022 / Build Tools (`v143` Win32) e Windows 10 SDK não estão instalados em `C:\` nem `D:\`, e pasta `Data/` licenciada está ausente.
  - **APK Android (`TASK-007`):** pasta `Data/` ausente e `0` dispositivos em `adb devices`.
  - GitHub Actions na conta `eusouanderson` desabilitado (`HTTP 422`).
- **Próxima ação:** Decidir com o usuário entre instalar Visual Studio Build Tools (`v143`) em `I:\MuGlok-Dev\` para compilar `Main.exe` (`TASK-006`) ou avançar em criação de personagem/movimento E2E + `Enc1.dat`/`Dec2.dat` / Fase 6.

## Última Validação
- `client-network` (WSL): `g++ -std=c++17 -Wall -Wextra` → `10/10` passando (`exit 0`, zero warnings).
- `OpenMuE2EProbe` vs OpenMU `-demo` (WSL TCP `127.0.0.1`): ConnectServer `44405`→`45901`, Welcome `"10404"`, Login `0xC3` (`Okay`), `CharacterList` (`4` chars × `34B`), `SelectCharacter` (`test0Dk`) → `0xC3 CharacterInformation` decifrado (`71B`, `MapId=0 X=140 Y=118 Dir=0`) → `ALL PASSED` (`exit 0`).
- `I:\MuGlok-Dev\mu-launcher` (`npm test` em `I:\`): `19/19` passando (`exit 0`).
- `APK Android v0.1.0-alpha.1` (`arm64-v8a`): `apksigner` OK, `sha256sum -c` OK (`4.605.091` bytes).

## Riscos / Dúvidas
- `Main.vcxproj` e `Main.vcxproj.filters` foram atualizados para incluir `ProtocolProfile.*`, porém ainda não puderam ser compilados no MSVC por ausência do Visual Studio 2022 (`v143` Win32) no host Windows.
- Para o cliente PC/Android completo conectar ao OpenMU padrão em runtime, será preciso configurar `ProtocolProfile=openmu_s6`, versão `"10404"`, serial `"k1Pk2jcET48mxL3b"` e chaves `Enc1.dat`/`Dec2.dat` compatíveis em `Data/`.
