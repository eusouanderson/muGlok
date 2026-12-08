# Estado Atual do Projeto

- **Última atualização:** `2026-12-07`
- **Resumo:** Monorepo unificado enviado para `https://github.com/eusouanderson/muGlok.git`; `launcher-pc` validado na Fase 4 (`19/19` testes + `package`/`make`); suíte C++ `client-network` passando (`5/5`); APK Android Debug (`arm64-v8a`, sem `Data/`) compilado no Windows, validado (`apksigner` + SHA-256) e publicado na GitHub Release `v0.1.0-alpha.1`.
- **Tarefa ativa:** Aguardando confirmação para iniciar `TASK-005` (Fase 3 — Servidor / OpenMU).
- **Último ponto de retomada:** `TASK-004` concluída com a geração de `MuGlok-android-v0.1.0-alpha.1-arm64-v8a-debug.apk` (`4.605.091` bytes, SHA-256 `1a7ddde6e86136c4eaecfa91e0569f9d211ca083f94aa0600365c98c3d495ce9`) e publicação na Release `v0.1.0-alpha.1`.
- **Bloqueios:**
  - GitHub Actions na conta `eusouanderson` desabilitado (`HTTP 422: Actions has been disabled for this user.`).
  - Pasta `Data/` proprietária ausente e `0` dispositivos em `adb devices` (APK não testado em aparelho real).
  - Visual Studio 2022 (`v143` Win32) e `.NET SDK` ausentes no Windows (bloqueiam `Main.sln` e Fase 3 OpenMU até instalação).
- **Próxima ação:** Confirmar início da **Fase 3 (Servidor / OpenMU)** e autorização para preparar `.NET SDK` (`TASK-005`).

## Última Validação
- `APK Android (Windows C:\dev\mu-glok)`: `.\gradlew.bat --no-daemon --console=plain --max-workers=1 assembleDebug "-PmuAutoSyncClientData=false" "-Pandroid.injected.build.abi=arm64-v8a"` (`exit 0`, `12s`); `sha256sum -c`: `OK`; `apksigner.bat verify --print-certs`: `exit 0` (`CN=Android Debug`); `zipfile`: `lib/arm64-v8a/libmu_android_bootstrap.so` (`14.031.840` bytes stripped), `assets/client_runtime.ini` (`127.0.0.1`), `0` arquivos `assets/Data/`.
- `client-network` (WSL): `g++ -std=c++17` → `5/5` passando (`exit 0`).
- `launcher-pc` (Windows `C:\dev\mu-launcher`): `npm test` (`19/19`), `npm run lint`, `npm run package` e `npm run make` → `exit 0`.

## Riscos / Dúvidas
- No host Windows (`i7-9700`, `15,93 GB` RAM), compilar C++ sem limite de threads do Ninja causou 2 desligamentos inesperados (`EventLog 6008`); manter `CMAKE_BUILD_PARALLEL_LEVEL=2` e `--max-workers=1`.
- Stub `CSimpleModulus` em `client-crossplatform/source/Platform/LegacyClientRuntime.cpp` ainda precisa ser integrado a `CPacketManager` na Fase 3.
- Execução visual em GUI Windows de `mu-launcher.exe` e execução real do APK em aparelho Android ainda pendentes.
