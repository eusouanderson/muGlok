# Gate Técnico de Protocolo e Resultados E2E (Android + Cliente C++ + OpenMU)

Auditoria técnica inicial em `2026-12-07` sobre `/home/bob/MuGlok/client-crossplatform` e validação end-to-end real executada em `2026-12-07` contra `MUnique/OpenMU` (`e9662579f79d1db325495309c2d5596d9ec857ef`, Season 6 Ep. 3, `-demo -autostart -version:season6 -resolveIP:127.0.0.1`).

---

## 1. Status dos Pré-Requisitos e Decisão da Fase 3

- **Decisão adotada (`DEC-003`):** **Opção 1 — OpenMU (`MUnique/OpenMU`, MIT, `net10.0`)** em servidor local isolado.
- **`.NET 10.0.404 SDK`:** instalado user-local no WSL em `/home/bob/.dotnet`; `server-openmu` compilado (`0` erros).
- **Android SDK (Windows):** `cmdline-tools/latest`, `cmake/3.22.1`, `ndk/27.0.12077973` e `build-tools/35.0.0` instalados; APK `arm64-v8a` compilado (`v0.1.0-alpha.1`).
- **Pendências remanescentes de ambiente:** Visual Studio 2022 (`v143` Win32) no Windows (para `Main.sln`), pasta `Data/` licenciada e dispositivo/emulador Android em `adb devices`.

---

## 2. Resultado do Teste E2E Real contra OpenMU (`OpenMuE2EProbe.cpp`)

Executado sobre TCP real em `127.0.0.1` usando diretamente `CSimpleModulus` portável (`source/Platform/SimpleModulusPortable.cpp`):

| Etapa | Envio / Recebimento Real Verificado | Resultado |
| :--- | :--- | :--- |
| **ConnectServer (`127.0.0.1:44405`)** | `CS Hello` (`C1 04 00 01`) → `0xF4 0x06` (`3` servidores) → `0xF4 0x03` (`ID=0`) → `127.0.0.1:45901` | **PASSOU** (observado: porta do GameServer é `45901`, não `55901`) |
| **GameServer Welcome (`127.0.0.1:45901`)** | `C1 0C F1 00 01 02 00 31 30 34 30 34` (`"10404"`) | **PASSOU** |
| **Login `0xC3` (`0xF1 0x01`) via `CSimpleModulus`** | `LoginLongPassword` (`59`B) com XOR32 OpenMU + `BuxConvert`, cifrado com `CSimpleModulus::Encrypt` (`DefaultClientKey`) → `C1 05 F1 01 01` (`LoginResult.Okay`) | **PASSOU** |
| **CharacterList (`0xF3 0x00`)** | `C1 04 F3 00` (+ XOR32 OpenMU) → `C1 90 F3 00 ...` (`144` bytes = `8 + 4 * 34` bytes, conta demo `test0`) | **PASSOU** (tamanho `34` bytes por entrada idêntico a `kCharacterListEntrySize = 34` em `GameServerBootstrap.cpp:42`) |
| **SelectCharacter / EnterGame (`0xF3 0x03`, S→C `0xC3`)** | `C1 0E F3 03` (`"test0Dk"`) → `0xC3` (`71B` decifrados com `simple_sc.Decrypt`) = `00 F3 03 8C 76 00 00 ...` (`MapId=0 X=140 Y=118 Dir=0`) | **PASSOU** (criptografia `SimpleModulus` bidirecional C→S e S→C validada contra OpenMU vivo) |

---

## 3. Evidências Byte-a-Byte e Divergências Descobertas (RoxGaming 5.2 × OpenMU)

| Aspecto | Observado em `client-crossplatform/` (RoxGaming 5.2) | OpenMU Season 6 Ep. 3 (verificado no código & E2E) | Ação / Status |
| :--- | :--- | :--- | :--- |
| **Criptografia `SimpleModulus` (`C3/C4`)** | Stub no-op `memcpy` em `LegacyClientRuntime.cpp` substituído por **`source/Platform/SimpleModulusPortable.cpp`** (8→11, `LoadKeyFromBuffer`, `SaveAllKey`/`LoadAllKey`, `Encrypt(NULL)`). | `DefaultClientKey` Encrypt: Mod `{128079,164742,70235,106898}`, Enc `{23489,11911,19816,13647}`, Xor `{48413,46165,15171,37433}`; Decrypt: Mod `{73326,109989,98843,171058}`, Dec `{18035,30340,24701,11141}`, Xor `{62004,64409,35374,64599}`. | **Stub removido e validado** (`8/8` testes unitários + login real E2E `Okay`). Fornecer `Enc1.dat`/`Dec2.dat` (ou perfil configurável) compatíveis ao rodar o cliente completo. |
| **Chave `Xor32Key` (Cliente → Servidor)** | `StreamPacketEngine.h`, `GameServerBootstrap.cpp` e `PacketManager.cpp` agora leem `platform::GetActiveProtocolProfile().xor32_key` (`ProtocolProfile.cpp`), alternando via `ProtocolProfile=openmu_s6` no `client_runtime.ini` (preservando `roxgaming52` como padrão upstream). | `DefaultKeys.Xor32Key` usa padrão Webzen `{ 0xAB, 0x11, 0xCD, 0xFE, 0x18, 0x23, 0xC5, 0xA3, 0xCA, 0x33, 0xC1, 0xCC, 0x66, 0x67, 0x21, 0xF3, 0x32, 0x12, 0x15, 0x35, 0x29, 0xFF, 0xFE, 0x1D, 0x44, 0xEF, 0xCD, 0x41, 0x26, 0x3C, 0x4E, 0x4D }`. | **Alinhado em código compartilhado PC + Android** e validado nos testes unitários (`10/10`) + E2E real até `EnterGame`. |
| **Versão e Serial** | Default RoxGaming 5.2: `"10405"` e `"TbYehR2hFUPBKgZj"` (sobrescrevível via `Configs.xtm` / `client_runtime.ini`). | `season6GmoClient`: `[0x31,0x30,0x34,0x30,0x34]` (`"10404"`), `Serial = "k1Pk2jcET48mxL3b"`. | Alinhar `Configs.xtm`/`client_runtime.ini` ou cadastrar definição no OpenMU. |
| **Porta do GameServer** | `client_runtime.ini` trazia fallback `55901`; ConnectServer `44405` resolve dinamicamente. | OpenMU atual usa faixa `45900–45999` (`MoveServerPortsOutOfDynamicRange`), registrando GameServer 0 em **`45901`**. | Atualizar fallback/documentação e usar sempre resolução via ConnectServer `44405`. |
| **Lista de Personagens (`0xF3 0x00`)** | `GameServerBootstrap.cpp:42`: `kCharacterListEntrySize = 34`. | `CharacterData.Length = 34` (`8 + count * 34` bytes). | **Compatível (comprovado em E2E real: `144B` para `4` chars).** |
| **Monster Health Update (`0xC1 18 0xF3 0xE2`, S→C)** | `Platform/MonsterHealthBarStore.{h,cpp}` + `WSclient.cpp` (`ReceiveDie` remove, `ReceiveJoinMapServer` limpa) + `NewUINameWindow.cpp` (HUD topo + barra flutuante). | `MonsterHealthPacketExtensions.cs` enviado em `NewNpcsInScopePlugIn.cs` e `ShowHitPlugIn.cs` para `AttackableNpcBase`. | **Implementado (little-endian: `key:u16`, `level:u16`, `currentHp:u32`, `maxHp:u32`, `reserved:u16`).** |

> **Critério de aceite completo da Fase 3:** conexão ConnectServer, login cifrado `C3`, listagem de personagens, seleção de personagem (`0xF3 0x03`) e resposta cifrada S→C `CharacterInformation` (`MapId=0 X=140 Y=118`) foram validados em C++ via TCP contra o OpenMU local (`OpenMuE2EProbe`), e `ProtocolProfile` foi integrado a `StreamPacketEngine`, `PacketManager`, `GameServerBootstrap`, `GameClientRuntimeConfig`, `Main.vcxproj` e Android `CMakeLists.txt`. Falta validar criação de personagem/movimentação e compilar/rodar os binários completos do cliente PC (`Main.sln`, aguarda VS 2022 `v143` + `Data/`) e Android (aguarda dispositivo + `Data/`).

## Extensão `0xF3 0xE3..0xE6` — Árvore do Legado (*Legacy of Power*, `LT-006`/`LT-008`)

Pacotes server-authoritative compartilhados entre Windows e Android (little-endian, logo após `0xF3 0xE2` MonsterHealth):

| Direção | Frame | Head / Sub | Descrição |
| :---: | :---: | :---: | :--- |
| C→S | `0xC1` (5 B) | `0xF3 0xE3` | Solicita snapshot (`[C1][05][F3][E3][catalogVer:u8]`, rate-limit 1000 ms). |
| S→C | `0xC2` (var) | `0xF3 0xE3` | Snapshot completo (`[C2][lenHi][lenLo][F3][E3][ver:u8][avail:u16][spent:u16][resets:u16][nodeCount:u8][bossCount:u8]` + nodes `{nodeId:u16, rank:u8}` + bosses `{bossKey:u16, defeated:u8, rewardPts:u8}`). |
| C→S | `0xC1` (7 B) | `0xF3 0xE4` | Upgrade de nó (`[C1][07][F3][E4][nodeId:u16][expectedRank:u8]`, rate-limit 200 ms). |
| S→C | `0xC1` (12 B) | `0xF3 0xE4` | Resposta de upgrade (`result:u8, nodeId:u16, newRank:u8, avail:u16, spent:u16`). |
| S→C | `0xC1` (13 B) | `0xF3 0xE5` | Notificação de primeira derrota de chefe (`bossKey:u16, ptsGained:u8, avail:u16, defeatedCount:u16, totalBosses:u16`). |
| C→S | `0xC1` (5 B) | `0xF3 0xE6` | Solicita reset pago em Zen (`confirmToken = 0x5A`, rate-limit 1000 ms). |
| S→C | `0xC1` (9 B) | `0xF3 0xE6` | Resposta de reset (`result:u8, avail:u16, resetCount:u16`). |

## Extensão `0xC1 0x3C 0xF3 0xE7` — Níveis Acumulativos e Infinitos (`TASK-240`)

Sincronização autoritativa servidor → cliente para progressão infinita além do nível 400 e além do limite `uint16` (`65.535`) dos pacotes clássicos:

| Dir | Header | Subcódigo | Payload (little-endian, 60 B total) |
| --- | --- | --- | --- |
| S→C | `0xC1` `0x3C` (60 B) | `0xF3 0xE7` | `[4..8] level:u32`, `[8..12] levelUpPoints:u32`, `[12..20] expInLevel:u64`, `[20..28] expNeededInLevel:u64`, `[28..32] str:u32`, `[32..36] agi:u32`, `[36..40] vit:u32`, `[40..44] ene:u32`, `[44..48] cmd:u32`, `[48..52] maxHp:u32`, `[52..56] maxMp:u32`, `[56..60] flags:u32` (`1` = infinite enabled, `2` = master class). |

Pacotes clássicos (`0xF3 0x00/0x03/0x05`) continuam sendo enviados com *clamping* seguro em `ushort.MaxValue` para preservar compatibilidade.
