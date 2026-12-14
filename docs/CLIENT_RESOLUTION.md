# Resolução do cliente configurável no launcher (`TASK-017`)

## Fluxo

```text
Painel de opções do launcher (ConfigPanel)
  -> IPC save-client-config (Window.ts)
  -> ClientRuntimeIniStore grava client_runtime.ini ao lado do Main.exe
       Resolution=<idx>  WindowMode=<1 janela | 0 fullscreen>
  -> Play lança Main.exe com cwd = diretório do cliente (GameClient.ts)
  -> GameClientRuntimeConfig.cpp lê o INI, mapeia o índice
  -> WindowWidth/WindowHeight + taxa = altura/480 (Winmain.cpp)
  -> Win32PlatformWindow cria a janela nesse tamanho (centrada se maior que a área útil)
```

A fonte de verdade é o **`client_runtime.ini`**, não o registo do Windows: este cliente
nunca leu `DisplayDeviceModeIndex` (a tabela antiga do launcher, `0..15`, divergia da do
cliente e escolher resolução no painel não tinha efeito). O fallback por registo do C++
usa outras chaves (`Resolution`/`WindowMode`) e só é usado sem INI.

## Tabela canónica (nunca renumerar; acrescentar no fim)

Definida em `launcher-pc/client-settings/src/domain/ResolutionPresets.ts` e espelhada em
`client-crossplatform/source/Platform/GameClientRuntimeConfig.cpp` (`kResolutionPresets`),
com testes nos dois lados (`client-settings/test/` e `client-crossplatform/test/client-config/`):

| Idx | Resolução | Idx | Resolução |
| --- | --- | --- | --- |
| 0 | 640×480 | 9 | 1280×720 |
| 1 | 800×600 (default) | 10 | 1366×768 |
| 2 | 1024×768 | 11 | 1280×1024 |
| 3 | 1280×960 | 12 | 1600×1200 |
| 4 | 1360×768 | 13 | 1920×1200 |
| 5 | 1440×900 | 14 | 2560×1440 |
| 6 | 1600×900 | 15 | 3440×1440 (21:9) |
| 7 | 1680×1050 | 16 | 3840×2160 |
| 8 | 1920×1080 | 17 | 2560×1080 (21:9) |

Índice fora de `0..17` volta para `1` (800×600) no cliente.

## Regras de UI/escala

- O painel só lista resoluções que cabem no monitor primário no modo selecionado
  (`fitsDisplay`): fullscreen usa o ecrã completo; janela usa a área útil (sem taskbar)
  mais ~16×39px de chrome da janela. A resolução atual nunca desaparece da lista.
- A escala da UI (`screen_rate_x/y`) é `altura/480`: o canvas virtual tem sempre 480px de
  altura e largura proporcional (`largura/taxa`, tratado por `CWideScreen`), por isso a
  HUD mantém proporção física em qualquer resolução e ecrãs wide só ganham área lateral.
- A escrita no INI é atómica (temp + rename) e preserva chaves não geridas pelo launcher
  (`ProtocolProfile`, `ConnectServerHost`, …) — ver `RuntimeIniDocument`.

## Validação

```bash
# C++ (WSL, offline): 6/6
cd client-crossplatform
g++ -std=c++17 -Wall -Wextra -Isource \
  test/client-config/RuntimeConfigResolutionTests.cpp \
  source/Platform/GameClientRuntimeConfig.cpp \
  source/Platform/ProtocolProfile.cpp \
  -o /tmp/resolution_tests && /tmp/resolution_tests

# Launcher (Windows, I:\MuGlok-Dev\mu-launcher): 30/30 + lint 0
npm test
npm run lint
# empacotar requer: $env:NODE_OPTIONS="--openssl-legacy-provider" (webpack antigo no Node 20)
npm run package
```

Validação GUI pendente: abrir `I:\MuGlok-Dev\run-pc-test\MuGlokLauncher.cmd`, escolher
resolução/modo, **Save**, **Play** e confirmar que o MU abre nesse tamanho
(`client_runtime.ini` deve refletir `Resolution=`/`WindowMode=` escolhidos).
