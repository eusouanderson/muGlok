# Gate Técnico de Protocolo e Pré-Requisitos (Android + Cliente C++ + OpenMU)

Auditoria técnica gerada em `2026-12-07` sobre `/home/bob/MuGlok/client-crossplatform` (`main` @ `401674e`) e o host Windows 10.

---

## 1. Pré-Requisitos Pendentes no Windows (Ação do Usuário)

Re-checagem do ambiente realizada antes desta etapa:
- **Android SDK (`C:\Users\Administrador\AppData\Local\Android\Sdk`):** possui `platforms` (`android-34`, `android-36.1`), `build-tools` (`34.0.0`, `36.0.0`), `platform-tools` (`adb.exe`, `0` dispositivos conectados) e `emulator/`, mas **faltam `ndk/`, `cmake/` e `cmdline-tools/`**.
- **Visual Studio / MSBuild:** `vswhere.exe` ausente (`False`).
- **`.NET SDK`:** `dotnet --list-sdks` vazio (apenas runtime presente).
- **Assets `Data/`:** ausentes em `client-crossplatform/Data/` e `android/app/src/main/assets/Data/`.

### O que instalar/fornecer para destravar cada build
1. **Build Android (`assembleDebug`, Fase 1):**
   - Abrir **Android Studio** (`C:\Program Files\Android\Android Studio`) → **SDK Manager** → aba **SDK Tools** → marcar **Show Package Details** e instalar:
     - **NDK (Side by side)**
     - **CMake `3.22.1`** (exigida em `android/app/build.gradle`)
     - *(Opcional)* **Android SDK Command-line Tools (latest)**
   - Fornecer a pasta `Data/` licenciada (ou um conjunto mínimo em `android/app/src/main/assets/Data/Configs/Configs.xtm` para boot inicial) e conectar um aparelho Android com Depuração USB ou iniciar um emulador no Android Studio.
2. **Build Cliente Windows (`Main.sln`, Fase 0/3):**
   - Instalar **Visual Studio 2022** (ou Build Tools 2022) com carga **Desenvolvimento para desktop com C++** (`PlatformToolset v143`, suporte x86/Win32 e Windows 10/11 SDK) e validar libs em `Dependencies/lib/` + `Data/`.
3. **Servidor OpenMU local (Fase 3):**
   - Instalar o **.NET SDK** compatível com a versão escolhida de `MUnique/OpenMU` (ou Docker Desktop, se preferir rodar em container).

---

## 2. Evidências Byte-a-Byte no Cliente (`client-crossplatform/`) vs. OpenMU

| Aspecto | Observado em `client-crossplatform/` (RoxGaming 5.2) | Referência esperada pelo OpenMU (Season 6 Ep. 3 / ENG) | Risco / Ação necessária |
| :--- | :--- | :--- | :--- |
| **Connect Server (`0xF4`)** | `GameConnectServerBootstrap.cpp:789,802`: envia `0xC1 0x04 0xF4 0x06` (lista) e `0xC1 0x06 0xF4 0x03` (servidor). | Mesmo enquadramento `C1/C2` (`0xF4 0x06` / `0xF4 0x03`). | Compatibilidade estrutural provável; validar parsing real em E2E. |
| **Versão e Serial** | `WSclient.cpp:132-133`: `Version[5] = { '1'+1, '0'+2, '4'+3, '0'+4, '5'+5 }` (decodifica `"10405"` via `Version[i]-(i+1)` em `wsclientinline.h:262`); `Serial[16] = "TbYehR2hFUPBKgZj"`. Sobrescrevível por `Configs.xtm` (`Protect.h:12-24`). | Versão configurável no `GameClientDefinition` do OpenMU (ex.: `10404` / `10405` conforme season/versão cadastrada). | **Alinhar explicitamente** `ClientVersion` e `ClientSerial` no `Configs.xtm` ou `GameClientDefinition` do OpenMU antes do teste de login. |
| **Pacote de Login (`0xF1 0x01`)** | `wsclientinline.h:243-269`, `_define.h:325-327`, `GameServerBootstrap.cpp:36-43,1406-1470`: header `0xC1`→`0xC3`, `Head 0xF1`, `Sub 0x01`, `Account` `10` bytes (`BuxConvert` `{ 0xFC, 0xCF, 0xAB }`), `Password` `20` bytes (`BuxConvert`), `TickCount` `4` bytes, `Version` `5` bytes, `Serial` `16` bytes. | Formato padrão Season 6 ENG (`C3 F1 01` criptografado com SimpleModulus + XOR3 `0xFC 0xCF 0xAB`). | **Atenção:** no bootstrap Android (`GameServerBootstrap.cpp`) e no legado (`wsclientinline.h`) os tamanhos batem (`10 + 20 + 4 + 5 + 16`), mas é obrigatório testar login real. |
| **Lista de Personagens** | `GameServerBootstrap.cpp:42`: `kCharacterListEntrySize = 34`. `Protect.h:21`: flag `CharListS13`. | Tamanho da entrada `0xF3 0x00` varia conforme versão/protocolo do cliente configurado no OpenMU. | Conferir se `CharListS13` ou o tamanho `34` bytes bate com a definição escolhida no OpenMU. |
| **Criptografia `SimpleModulus` (`C3/C4`)** | `PacketManager.cpp` implementa SimpleModulus portável (`8→11` bytes, `ENCDEC_HEADER` `6` bytes com `header=4370`, `m_SaveLoadXor`, `m_XorFilter[32]`) usado em `GameServerBootstrap.cpp`. Porém `WSclient.cpp:137-138,11873` usa `g_SimpleModulusCS`/`SC`, que no **Android** (`LegacyClientRuntime.cpp:91-179`) é um **stub `memcpy` no-op** (enquanto no Windows linka `SimpleModulus.lib`). | OpenMU usa `SimpleModulus` (`Enc1.dat` / `Dec2.dat`) nos pacotes `C3/C4` em ambos os sentidos. | **Bloqueador crítico no loop original Android:** substituir o stub `CSimpleModulus` em `LegacyClientRuntime.cpp` delegando para `CPacketManager` (ou implementação real compartilhada) antes da Fase 3. |
| **Configurações & Endpoints** | `android/app/src/main/assets/client_runtime.ini` trazia IP/credenciais de debug do autor upstream (sanitizado para `127.0.0.1` e `AutoLoginUser`/`AutoLoginPassword` vazios). `Protect.cpp:15` decodifica `Configs.xtm` com XOR `{ 0xF2, 0x95, 0x54 }`. | Ambiente local isolado (`127.0.0.1` / LAN de teste) sem credenciais reais ou IPs externos fixos. | Trocar `client_runtime.ini` para endpoint local de teste na Fase 1/3 e nunca commitar credenciais/IPs privados sensíveis. |

---

## 3. Opções de Decisão Antes da Fase 3

1. **Opção 1 (Recomendada):** adotar **OpenMU** (`MUnique/OpenMU`) em servidor local isolado e alinhar o cliente C++ (substituindo o stub `CSimpleModulus` no Android por implementação real via `CPacketManager` + ajustando `Version`/`Serial`/opcodes divergentes). Preserva backend open source maduro e garante paridade PC × Android.
2. **Opção 2:** adaptar o servidor para aceitar a versão/chaves exatas do cliente RoxGaming 5.2 (maior custo de manutenção em relação ao upstream do servidor).
3. **Opção 3:** escolher outro par cliente/servidor já compatível nativamente (exigiria reavaliar o port Android já construído em `client-crossplatform/`).

> **Critério de aceite da Fase 3:** nenhum protocolo será considerado integrado até PC e Android autenticarem, listarem/criarem personagem, entrarem no mapa, moverem e persistirem estado no mesmo banco local em teste end-to-end.
