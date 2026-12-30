# Registro de Decisões — MuGlok

## DEC-001 — Unificação em monorepo (`https://github.com/eusouanderson/muGlok.git`)
- **Data:** `2026-12-07`
- **Status:** Aceita
- **Contexto:** O workspace possuía dois repositórios Git aninhados (`client-crossplatform/` e `launcher-pc/`), além de `docs/`, `AGENTS.md` e `.agents/` na raiz, sendo solicitado envio único com pipeline de APK para `eusouanderson/muGlok.git`.
- **Opções consideradas:** (1) Submódulos Git; (2) Monorepo unificado com backups `.bundle` do histórico original.
- **Decisão:** Adotar monorepo em `main` preservando os backups completos em bundle fora do Git (`scratch/*.bundle`) e sanitizando IPs/caches upstream antes do push.
- **Justificativa:** Evita gitlinks quebrados e simplifica CI/CD e versionamento coordenado entre cliente, launcher e docs.
- **Consequências e trade-offs:** Histórico pré-monorepo dos sub-repositórios fica nos `.bundle` de backup e nos forks de origem; `.gitignore` unificado protege contra binários e caches.
- **Impacto:** `.gitignore`, `README.md`, `docs/BASELINE.md`.

## DEC-002 — Build local do APK Android no Windows + publicação na GitHub Release via `gh release`
- **Data:** `2026-12-07`
- **Status:** Aceita (com autorização explícita do usuário)
- **Contexto:** Ao tentar disparar `.github/workflows/android-apk-release.yml`, a API do GitHub retornou `HTTP 422: Actions has been disabled for this user.` (bloqueio na conta `eusouanderson`). O usuário autorizou gerar o APK localmente e enviá-lo para Releases.
- **Opções consideradas:** (1) Aguardar reabilitação da conta no suporte GitHub; (2) Instalar `cmdline-tools`, `cmake/3.22.1`, `ndk/27.0.12077973` e `build-tools/35.0.0` no SDK Windows oficial, compilar em checkout isolado `C:\dev\mu-glok` e anexar o APK via `gh release create`.
- **Decisão:** Executar build local em `C:\dev\mu-glok` com `-PmuAutoSyncClientData=false`, mantendo o workflow `.github/workflows/android-apk-release.yml` versionado para quando o Actions estiver ativo.
- **Justificativa:** Desbloqueia imediatamente a entrega verificável do APK sem alterar `PATH` global nem commitar binários no Git.
- **Consequências e trade-offs:** O APK gerado no alpha não embute `Data/` proprietário e exige validação em dispositivo real (`TASK-007`) quando assets licenciados estiverem disponíveis.
- **Impacto:** `C:\Users\Administrador\AppData\Local\Android\Sdk`, `C:\dev\mu-glok`, `docs/`, GitHub Release `v0.1.0-alpha.1`.

## DEC-003 — Servidor Compartilhado Fase 3 (OpenMU vs custom)
- **Data:** `2026-12-07`
- **Status:** Aceita
- **Contexto:** Auditoria inicial documentada em `docs/PROTOCOL_GATE_OPENMU.md` identificou incompatibilidades potenciais e um stub `memcpy` de `CSimpleModulus` em `LegacyClientRuntime.cpp` no Android. O usuário autorizou o uso do OpenMU, preparo do `.NET SDK` e remoção do stub.
- **Opções consideradas:** (1) Adotar OpenMU (`.NET 10`) em servidor local isolado e alinhar o cliente PC/Android; (2) Adaptar/criar servidor exclusivo para as chaves/versão exatas do RoxGaming 5.2.
- **Decisão:** Adotada Opção 1 (`MUnique/OpenMU` @ `e9662579f`, `.NET 10.0.404 SDK` em `/home/bob/.dotnet` no WSL) + implementação portável real `CSimpleModulus` em `source/Platform/SimpleModulusPortable.cpp`.
- **Justificativa:** Server maduro MIT, paridade PC × Android e gate E2E real validado (`ConnectServer`, `Welcome`, `Login 0xC3` e `CharacterList`).
- **Consequências e trade-offs:** Descoberto no E2E que RoxGaming 5.2 usa `Xor32Key` custom (`0xE7...`), versão `"10405"` e porta fallback `55901`, enquanto OpenMU Season 6 usa `DefaultKeys.Xor32Key` (`0xAB...`), versão `"10404"` (`k1Pk2jcET48mxL3b`) e GameServer `45901`. Cliente precisará de perfil configurável para OpenMU antes do gameplay completo.
- **Impacto:** `docs/PROTOCOL_GATE_OPENMU.md`, `client-crossplatform/source/Platform/LegacyClientRuntime.cpp`, `client-crossplatform/source/Platform/SimpleModulusPortable.cpp`, `client-crossplatform/android/app/src/main/cpp/CMakeLists.txt`.

## DEC-004 — Migração de builds, Android SDK e caches Windows de `C:\` para `I:\MuGlok-Dev\`
- **Data:** `2026-12-07`
- **Status:** Aceita
- **Contexto:** O volume `C:\` (`111,68 GB`) atingiu apenas `9,24 GB` livres, enquanto `I:\` (`465,74 GB` NTFS fixo) estava 100% vazio (`465,63 GB` livres).
- **Opções consideradas:** (1) Limpar caches perdendo builds incrementais; (2) Mover checkouts (`mu-glok`, `mu-launcher`, `_bundles`), Android SDK (`4,16 GB`) e `.gradle` (`1,66 GB`) para `I:\MuGlok-Dev\` via `robocopy` e manter junctions NTFS em `C:\` para Android Studio / Gradle.
- **Decisão:** Adotada Opção 2 (`I:\MuGlok-Dev\` como raiz oficial de desenvolvimento/cache Windows, registrada em `AGENTS.md` e `.agents/skills/mu-wsl-windows-build/`).
- **Consequências e trade-offs:** `C:\` liberou `7,10 GB` (subindo para `16,34 GB` livres) e `I:\` ficou com `458,39 GB` livres; futuros rebuilds NDK de `mu-glok` no novo caminho exigirão atualizar/limpar `app\.cxx` se houver paths antigos em caches CMake.
- **Impacto:** `AGENTS.md`, `.agents/skills/mu-wsl-windows-build/`, `docs/BUILD_ENVIRONMENT.md`, `PROJECT_MEMORY/`, `I:\MuGlok-Dev\`.

## DEC-005 — `client_runtime.ini` como fonte de verdade da resolução (não o registo)
- **Data:** `2026-12-13`
- **Status:** Aceita
- **Contexto:** O painel de opções do launcher gravava `DisplayDeviceModeIndex` em `HKCU\Software\WEBZEN\Mu\Config` com tabela própria (`0..15`, `0`=800×600), mas o cliente atual lê primeiro `client_runtime.ini` (`Resolution=`/`WindowMode=`) e só cai para o registo com outras chaves — escolher resolução no launcher não tinha efeito. A tabela C++ tinha ainda taxa fixa `1.6` para índices `>3`.
- **Opções consideradas:** (1) Manter registo e ensinar o cliente a ler `DisplayDeviceModeIndex`; (2) Launcher escrever no `client_runtime.ini` que o cliente já lê em PC e Android.
- **Decisão:** Opção 2. Tabela canónica única `0..14` espelhada em `client-settings/ResolutionPresets.ts` e `kResolutionPresets` (C++), nunca renumerar; escrita atómica preservando chaves de servidor/protocolo; escala da UI por `altura/480`; painel só oferece resoluções que cabem no monitor no modo selecionado.
- **Consequências e trade-offs:** Clientes legados externos que leem o registo deixam de ser configurados por este launcher (aceitável: não são o cliente do projeto); índices `>8` e a nova taxa exigem recompilar o `Main.exe` (feito em `I:\MuGlok-Dev\run-pc-test\`, SHA-256 `b25c9e43…`).
- **Impacto:** `launcher-pc/client-settings/`, `Window.ts`, `config.ts`, `ConfigPanel`, `GameClientRuntimeConfig.cpp`, `docs/CLIENT_RESOLUTION.md`.
- **Emenda (2026-12-13):** tabela estendida só por acréscimo — `15`=3440×1440, `16`=3840×2160, `17`=2560×1080 (pedido do utilizador, monitor 3440×1440). Nenhum índice existente renumerado.

## DEC-006 — Codificação de protocolo e bit-layout para 16 classes (`0..15`, OpenMU `0..63`)
- **Data:** `2026-12-14`
- **Status:** Aceita
- **Contexto:** O protocolo Season 6 aloca apenas 5 bits em `preview[0]` (`Number << 3`) para `CharacterClass.Number` (limite `0..31` = classes `0..7`), e o byte interno `c->Class` no cliente usava bits `0..2` (`& 0x07`) para classe base e bits `3`/`4` para 2ª/3ª evolução — qualquer classe `#9+` (`base >= 8`) estouraria `preview[0]` e colidiria com evolução em `c->Class`.
- **Opções consideradas:** (1) Alterar o tamanho de todos os pacotes de personagem (`CharacterList`, `CreatePlayerViewport`, `CharacterCreationSuccessful`); (2) Aproveitar o bit `0x10` (bit 4) ocioso em `preview[17]` (`Equipment[16]`) + bit `0x01` ocioso em `CharacterCreationSuccessful[18]`, mantendo todos os pacotes com o mesmo tamanho byte a byte e retrocompatibilidade total para classes `0..7`.
- **Decisão:** Adotada Opção 2 (`Platform/Class16Codec.h` + `AppearanceSerializer.cs` + `ShowCreatedCharacterPlugIn.cs`), associada ao novo layout interno de `BYTE c->Class` (`0x0F` = base `0..15`, `0x10` = 2ª evolução, `0x20` = 3ª evolução), separando `MAX_BMD_CLASS = 7` (structs em disco) de `MAX_CLASS = 16` e `MUGLOK_ACTIVE_CLASS_COUNT` (atualmente `9`, ativando gradualmente as classes conforme assets existirem no staging).
- **Justificativa:** Zero mudança de tamanho de pacotes de rede, zero impacto nos formatos `.bmd` legados e desbloqueio imediato de todas as 16 classes (`Rune Wizard` .. `Crusader`).
- **Impacto:** `AppearanceSerializer.cs`, `ShowCreatedCharacterPlugIn.cs`, `CharacterClasses.cs` (`All = -1L`), `Platform/Class16Codec.h`, `_define.h`, `_enum.h`, `CharacterManager.*`, `WSclient.cpp`, `CharMakeWin.cpp`, `ZzzOpenData.cpp`.

## DEC-007 — Política de build adaptativo + economia de tokens (`mu-wsl-windows-build`)
- **Data:** `2026-12-21`
- **Status:** Aceita
- **Contexto:** `AGENTS.md` e `references/comandos-build.md` forçavam `1 worker` fixo (`--no-daemon`) mesmo com 6–9 GB livres no host (`i7-9700`, `15,93 GB` RAM), `build.gradle` apagava e recopiava `1,3 GB` de `Data/` em todo build, e logs verbosos de compilação entravam crus no contexto consumindo tokens em excesso.
- **Decisão:** Adotar paralelismo adaptativo pela RAM livre (1 build pesado por vez + prioridade `BelowNormal` no Windows; 2–4 workers com ≥ 5 GB livres, caindo para 1 worker só abaixo de 3 GB; WSL2 `-m:2` com ≥ 2 GiB livre), loop rápido Android sem `-WithClientData` durante debug, `project.sync` incremental em `app/build.gradle` (sem `delete(generatedAssetsDir)`) e redirecionamento obrigatório de logs verbosos para arquivo (`I:\MuGlok-Dev\logs\` / `/tmp/`) retornando apenas resumo curto ao agente.
- **Impacto:** `.agents/skills/mu-wsl-windows-build/SKILL.md`, `references/comandos-build.md`, `AGENTS.md`, `tools/build-android-apk-safe.ps1`, `client-crossplatform/android/app/build.gradle`.

## DEC-008 — Níveis acumulativos e infinitos (`TASK-240`) com gate `IsInfiniteLevelEnabled` e sync `0xF3 0xE7`
- **Data:** `2026-12-28`
- **Status:** Aceita
- **Contexto:** O OpenMU limitava o nível em `GameConfiguration.MaximumLevel = 400` e usava array fixo `ExperienceTable[maximumLevel + 2]`, enquanto os pacotes clássicos (`0xF3 0x00/0x03/0x05`) usam `uint16` (`65.535`) e o cliente calculava `NextExperince` em 32 bits.
- **Decisão:** Manter a tabela clássica S6 para `1..400`, estender dinamicamente com `InfiniteLevelCurve` (`Int128` overflow-safe até `16.000.000`, precisão exata de `float`), ativar automaticamente via `IGameContext.IsInfiniteLevelEnabled => Configuration.MaximumLevel >= 400` (zero migração de banco e preservação total dos testes upstream com `MaximumLevel = 2/10`), rodar Master XP em paralelo para 3ª classe e sincronizar o cliente PC+Android com `0xC1 0x3C 0xF3 0xE7` (`InfiniteLevelStore`).
- **Impacto:** `InfiniteLevelCurve.cs`, `InfiniteLevelPacketExtensions.cs`, `PlayerExperience.cs`, `Party.cs`, `RemoteView/Character/*`, `Platform/InfiniteLevelStore.{h,cpp}`, `WSclient.cpp`, `ZzzInfomation.cpp`, `NewUIMainFrameWindow.cpp`, `NewUICharacterInfoWindow.cpp`, `docs/PROTOCOL_GATE_OPENMU.md`.

## DEC-009 — Atualizações incrementais na Árvore do Legado (nunca `0xF3 0x03` mid-map)
- **Data:** `2026-12-28`
- **Status:** Aceita
- **Contexto:** Chamar `IUpdateCharacterStatsPlugIn.UpdateCharacterStatsAsync()` ao distribuir ou resetar pontos da Árvore do Legado emitia `0xF3 0x03` (`ReceiveJoinMapServer`) no meio do mapa, fazendo o cliente clonar o herói e zerar a exibição do inventário/equipamentos até relogar.
- **Decisão:** Usar exclusivamente `IUpdateStatsPlugIn` (`MaximumHealth`/`CurrentHealth`/`MaximumMana`/`CurrentMana`) + `SendInfiniteLevelSyncAsync()` em handlers mid-map da Árvore do Legado.
- **Impacto:** `LegacyTreeUpgradeNodePacketHandlerPlugIn.cs`, `LegacyTreeResetPacketHandlerPlugIn.cs`.

## DEC-010 — PostgreSQL 17 isolado na porta `5433` + Cadastro público isolado na porta `5081` (`TASK-245`..`TASK-249`)
- **Data:** `2026-12-29`
- **Status:** Aceita
- **Contexto:** O OpenMU rodava em `-demo` (RAM apenas — todo progresso era perdido ao reiniciar), `Character.LegacyTreeState` não possuía migration EF Core, já existia um cluster PostgreSQL de outro projeto em `~/.local/share/postgresql/data`, e não havia cadastro de contas para jogadores.
- **Decisão:** (1) Usar cluster PostgreSQL 17 dedicado em `~/.local/share/muglok-pgdata` na porta `5433` com credenciais locais em `~/.config/muglok/pg.env` (`chmod 600`) fora do Git; (2) manter `ConnectionSettings.xml` com senhas fora do Git, gerado em runtime por `tools/pg-muglok.sh`; (3) isolar o Admin Panel em `127.0.0.1:5080` e expor apenas `POST /api/public/register` e `GET /api/public/register/health` em `0.0.0.0:5081` com middleware de isolamento de porta e rate-limit de `5/min` por IP; (4) implementar cadastro direto no cliente via `WinHTTP` (Windows) e JNI `HttpURLConnection` (Android) sem novas dependências externas.
- **Impacto:** `tools/pg-muglok.sh`, `tools/run-openmu.sh`, `Migrations/20261229150000_AddCharacterLegacyTreeState.*`, `CompiledModels/*/CharacterEntityType.cs`, `PublicRegistrationEndpoints.cs`, `AccountWriteOperations.cs`, `AccountRegistrationClient.{h,cpp}`, `LoginWin.{h,cpp}`, `MobilePreGameLayout.{h,cpp}`, `MuNativeActivity.java`, `AndroidManifest.xml`.

## DEC-011 — MCP local de NPCs (`tools/muglok-npc-mcp`) + sentinela `0xFF` em `KeyConfiguration` (`TASK-251`..`TASK-253`)
- **Data:** `2026-12-30`
- **Status:** Aceita
- **Contexto:** (1) Era necessário um servidor MCP para criar/mover/remover NPCs em coordenadas informadas pelo usuário; (2) `KeyConfiguration` zerado fazia todos os slots `Q/W/E` caírem em `ITEM_POTION+0` (Apple/vida).
- **Decisão:** (1) Expor `/api/local/npcs/*` estritamente em loopback (`127.0.0.1:5080`, bloqueado na porta `5081`) aproveitando `EntityFrameworkContextBase` para persistência PostgreSQL + hot-spawn automático em `MapInitializer`, consumido por um servidor MCP stdio Python stdlib (`tools/muglok-npc-mcp`) com fallback PostgreSQL offline; (2) usar `0xFF` como sentinela oficial de atalho não atribuído em `KeyConfiguration` + detecção compatível do padrão legado todo-zero em `PotionHotkeyPolicy.h`, reativando `HOTKEY_R`.
- **Impacto:** `LocalNpcBuilderEndpoints.cs`, `tools/muglok-npc-mcp/*`, `Platform/PotionHotkeyPolicy.h`, `WSclient.cpp`, `ZzzOpenData.cpp`, `NewUIMainFrameWindow.cpp`, `AccountInitializerBase.cs`.
