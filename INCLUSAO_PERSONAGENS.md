# Inclusão de personagens/classes — como foi feito e como adicionar mais

> Registro da `TASK-018` (7 classes base na criação) + receita para adicionar novas classes no futuro.
> Ver também [`MAGIAS_E_MAPAS.md`](./MAGIAS_E_MAPAS.md) para a relação de skills/mapas por classe.

## 1. O que foi feito (2026-12-13, commit `6581cc61`)

Na tela de criar personagem só apareciam/escolhiam as classes clássicas. Faltavam 4 das 7 bases:

| Classe | Índice no cliente | Nº de definição (servidor) | Estava faltante porque |
| --- | --- | --- | --- |
| Dark Wizard | 0 | 0 | — (sempre pôde) |
| Dark Knight | 1 | 4 | — (sempre pôde) |
| Fairy Elf | 2 | 8 | — (sempre pôde) |
| Magic Gladiator | 3 | 12 | Botão desabilitado pelo gate de *character card* |
| Dark Lord | 4 | 16 | Botão desabilitado pelo gate de *character card* |
| Summoner | 5 | 20 | Botão desabilitado pelo gate de *character card* |
| Rage Fighter | 6 | 24 | Nem existia no build (`PBG_ADD_NEWCHAR_MONK` desligado → `MAX_CLASS=6`) |

**Correções (só no cliente Windows — o servidor já aceitava as 7):**

1. **`CharMakeWin.cpp` (`UpdateDisplay`)**: removido o bloqueio por character card que desabilitava
   MG/Dark Lord/Summoner. O servidor OpenMU Season 6 tem `CanGetCreated=true` para as 7 bases e o
   handler de criação (`CreateCharacterAction.cs`) **não** consulta cards — o gate era só cosmético
   no cliente (pacote `0xDE 0x00` com flags de `Account.UnlockedCharacterClasses`, que contas
   normais/teste não têm).
2. **`Defined_Global.h`**: ligados `PBG_ADD_NEWCHAR_MONK`, `PBG_ADD_NEWCHAR_MONK_ITEM` e
   `PBG_ADD_NEWCHAR_MONK_SKILL` **somente em `_WIN32`** (`MAX_CLASS` 6→7, enum `CLASS_RAGEFIGHTER=6`,
   modelos/ações/skills do Monk). Android continua com 6 classes até ser portado/testado.
3. **Consertos para o bloco Monk compilar** (estava desligado há tempos):
   - Chamadas soltas `GetBaseClass(...)` → `gCharacterManager.GetBaseClass(...)` nos arquivos com
     blocos `#ifdef PBG_ADD_NEWCHAR_MONK*` (ZzzCharacter, ZzzObject, ZzzInfomation, MonkSystem,
     GMHellas, NewUI*, ZzzAI, ZzzInventory, CGFxMainUi, ZzzInterface).
   - Include de `CharacterManager.h` no `MonkSystem.cpp`.
   - Stub `hanguo_check3()` no Windows (`wsclientinline.h`, com guarda compartilhada em
     `Win32SecondaryStubs.h`) — os macros `SendRequestMagic`/`SendRequestRageAtt` do Monk o chamam.
   - Branches do Monk em `ItemAngle` (ZzzObject.cpp) compactados no helper `MonkItemAngle()` —
     inline estourava o limite de aninhamento do MSVC (**C1061**).

Build: MSBuild `Release|x86` exit 0 (sem `/MP2` — com ele, os workers `cl.exe` travaram com CPU
congelada; matar e recompilar sequencial resolveu). Deploy no staging + `POST /reload` no patcher.

## 2. Como as peças se encaixam

```text
Tela de criação (cliente)
  CharMakeWin: botões[MAX_CLASS] com texto GlobalText[nome], stats apszStat[classe],
               descrição GlobalText[1705+classe] (Summoner=1690, RF=3152),
               preview = modelo MODEL_FACE+classe com scale/ângulo por classe em RenderCreateCharacter()
        │  SendRequestCreateCharacter(nome, classeBaseIdx, skin)
        │  byte = (classeIdx << 4) + skin        (wsclientinline.h)
        ▼
Protocolo 0xF3/0x01 (CreateCharacter, 15 bytes)
  Servidor extrai o campo Class com GetByteValue(6 bits, shift 2):
  definição = (byte >> 2) & 0x3F  →  idx 0..6 vira 0,4,8,12,16,20,24
        ▼
Servidor (OpenMU)
  CharacterCreatePacketHandlerPlugIn → CreateCharacterAction:
    procura CharacterClass por Number == definição;
    exige CanGetCreated && IsActive && HomeMap ativo;
    cria personagem com InitializeNewCharacter (stats da definição)
  Definições: Persistence/Initialization/CharacterClasses/
    CharacterClassInitialization.cs  (quem é criado, nextGenerationClass)
    Class<Nome>.cs                   (stats base, HomeMap, CreationAllowedFlag,
                                      LevelRequirementByCreation — hoje só informativo/admin,
                                      o handler de criação NÃO o aplica)
    CharacterClassNumber.cs          (número de definição de cada classe)
  Skills da classe: VersionSeasonSix/SkillsInitializer.cs (arg CharacterClasses.*)
  Itens iniciais: PlugIns/CharacterCreated/* (ex.: AddLanceForSummoner)
```

## 3. Receita: adicionar mais uma classe

### 3.1 Servidor (OpenMU)

1. **Número de definição**: escolher valor livre em
   `CharacterClasses/CharacterClassNumber.cs` (e o espelho em
   `Network/Packets/CommonEnums.cs`, enum `CharacterClassNumber` — são os mesmos números).
   Hoje ocupados: 0,2,3,4,6,7,8,10,11,12,13,16,17,20,22,23,24,25.
2. **Definição da classe**: em `CharacterClasses/Class<Novo>.cs` (partial de
   `CharacterClassInitialization`), criar `Create<Novo>(...)` copiando uma classe irmã:
   `SetGuid((byte)number)`, `CanGetCreated` (true se criável direto), `HomeMap`, `Number`, `Name`
   (recurso em `Properties/CharacterClassNames.resx`), `CreationAllowedFlag` (bit p/ pacote 0xDE;
   reusar bit livre — 1/2/4/8 já usados por Summoner/DL/MG/RF), `IsMasterClass`,
   `NextGenerationClass`, stats base (`BaseStrength/Agility/Vitality/Energy`, `PointsPerLevelUp`,
   health/mana/ability/shield atuais) e relacionamentos de atributos.
   Registrar a chamada em `CharacterClassInitialization.Initialize()` — **e na versão certa**:
   o servidor de produção roda `VersionSeasonSix`, mas as definições de classe vivem na pasta
   comum `CharacterClasses/` (compartilhada pelas versões).
3. **Skills**: em `VersionSeasonSix/SkillsInitializer.cs`, usar a nova classe no argumento
   `CharacterClasses.*` dos `CreateSkill` (`CharacterClasses.cs` define os grupos `All*` —
   criar um grupo novo se fizer sentido). Sem isso a classe nasce sem skill nenhuma.
4. **Itens iniciais (opcional)**: novo `PlugIns/CharacterCreated/Add<...>.cs` ou ajustar os existentes.
5. **Rebuild + restart do servidor**: `dotnet build` e subir com `tools/run-openmu.sh`.
   Atenção: no modo `-demo` as contas de teste são **recriadas a cada boot** pelos initializers —
   para conta persistente (DB real), a definição nova entra via migração/initializer de configuração.

### 3.2 Cliente (C++)

6. **Enum/índice**: declarar a classe em `_enum.h` (`CLASS_TYPE`). Cuidado: inserir **antes** das
   evoluídas desloca os valores `CLASS_SOULMASTER...` (são usados em skins/aparência, tudo
   recompilado junto — seguro se rebuildar tudo; **nunca** misturar binários de builds diferentes).
7. **`MAX_CLASS`** (`_define.h`): se for classe *base* nova, incrementar (6→7 como o RF) — isso
   muda offsets de modelos em todo o cliente (`MODEL_FACE+MAX_CLASS`, conjuntos `HelmClass2/3`
   em `ZzzOpenData.cpp` carregados por `MAX_CLASS` e `MAX_CLASS*2`, `MODEL_BODY_NUM`).
   Para classe **evoluída criável direto**, `MAX_CLASS` **não** muda (ela não é base).
8. **Tela de criação** (`CharMakeWin.cpp`):
   - botão: entra no loop `MAX_CLASS` automaticamente se for base — texto vem de
     `_btn_classname[]` (índice do `GlobalText`/`Text_eng.bmd` com o nome);
   - posição: `SetPosition()` tem layout manual por índice (Wizard/Knight/Elf em cima,
     Summoner no meio, resto embaixo) — ajustar para a classe nova não sobrepor;
   - stats exibidos: linha em `apszStat[MAX_CLASS][4]`;
   - descrição: textos `1705+classe` (ou índice especial como Summoner=1690/RF=3152);
   - preview 3D: branch em `RenderCreateCharacter()` com `Scale`/ângulo da classe
     (modelo = `MODEL_FACE+classe` — precisa existir no Data, ver passo 10);
   - **não** reintroduzir gate de card/desbloqueio para as bases (decisão da TASK-018).
9. **Protocolo**: o cliente manda `(idxBase << 4) + skin` e o servidor lê
   `(byte >> 2) & 0x3F` como número de definição. Para base nova com índice `n`, o nº de definição
   **precisa** ser `n*4` (0,4,8,…24,28…) — ou mudar o envio (passo 11). Conferir a conta:
   `idx 6 → byte 0x60 → 24 (Rage Fighter)`.
10. **Dados (`Data/Player/`)**: modelos da classe — face (`MODEL_FACE+idx`), corpo e conjuntos de
    armadura nos índices que o `ZzzOpenData.cpp` carrega (`ArmorClass0<idx+1>`,
    `Helm/Armor/PantsClass2/3`…). O Data de Season 6 já traz Monk/RF
    (`ArmorMonk01..04`, `ArmorClass07.bmd`); classe inventada precisa dos arquivos no Data
    (direitos/licença dos assets!) ou o preview/personagem quebra.
11. **Se criar evoluída direto** (não-base): o índice de base não comporta — mudar
    `SendRequestCreateCharacter` para enviar o **nº de definição direto**:
    `byte = (definicao << 2) | (skin >> 2)`, conferir contra `GetByteValue(6,2)` do servidor,
    e no servidor basta `CanGetCreated=true` na definição evoluída. A tela precisa de lista
    maior (18 classes não cabem na coluna atual — desenhar scroll/duas colunas) e o preview usa
    a base correspondente (`GetBaseClass`).

### 3.3 Build, deploy e validação

12. Sincronizar os arquivos alterados para o espelho Windows
    (`I:\MuGlok-Dev\mu-glok\client-crossplatform\source\...`) e compilar:
    ```powershell
    Remove-Item Env:\CL -ErrorAction SilentlyContinue   # SEM /MP2: travou com workers congelados
    & "I:\MuGlok-Dev\VS2022BuildTools\MSBuild\Current\Bin\MSBuild.exe" Main.sln `
      /p:Configuration=Release /p:Platform=x86 /m:1 /p:BuildInParallel=false `
      /p:MultiProcessorCompilation=false /nologo /v:m
    ```
    Mudança em `_enum.h`/`_define.h`/`Defined_Global.h` = rebuild (quase) completo; log em ficheiro
    (`> I:\MuGlok-Dev\build.log`) em vez de pipe (o pipe do PowerShell bufferiza e esconde progresso).
13. Deploy: backup do `Main.exe` atual em `I:\MuGlok-Dev\backups\`, copiar o novo para
    `run-pc-test\`, conferir SHA-256, `POST http://127.0.0.1:8088/reload` no patcher e conferir o
    manifesto — **sem reload o patcher baixa o binário antigo e o Play falha** (o manifesto é montado
    na subida do `patch-server.js`). Não incluir `client_runtime.ini` no manifesto (já removido).
14. Validar no jogo: criar a classe → entrar no mapa inicial → usar skill típica → equipar item →
    relogar → trocar de mapa. Conta `testunlock` (vazia) é útil quando `test0` está sem slots.
15. Registrar no `PROJECT_MEMORY/BACKLOG.md` (nova TASK), `DECISIONS.md` se mudar regra de jogo,
    e commitar.

## 4. Armadilhas conhecidas

- **`MAX_CLASS` muda TANTO faz**: qualquer alteração recompila o cliente inteiro e desloca índices
  de modelos; nunca misturar `Main.exe` de builds com `MAX_CLASS` diferente no mesmo Data/processo.
- **Cadeias `else if` gigantes** (ex.: `ItemAngle` em `ZzzObject.cpp`) estouram o limite de
  aninhamento do MSVC (**C1061**) ao ganhar branches — extrair helper para fora da cadeia.
- **`GetBaseClass`** é método de `CCharacterManager`: fora dele, qualificar
  `gCharacterManager.GetBaseClass(...)` (incluir `CharacterManager.h` se faltar).
- **`hanguo_check3()`** (macros do Monk em `wsclientinline.h`) só tinha stub Android; manter o stub
  Windows com a guarda `MU_HANGUO_CHECK3_DEFINED`.
- **Android**: Monk/RF atrás de `#if defined(_WIN32)` em `Defined_Global.h` — portar exige testar o
  `CharMakeWin` Android (há stubs em `LegacyCharacterSceneCompat.cpp` etc.) antes de ligar o define.
- **Character card ≠ permissão real**: o gate de card era só do cliente; quem manda é
  `CanGetCreated` no servidor. Mas outros clientes antigos ainda respeitam flags `0xDE` — se um dia
  distribuir cliente sem a TASK-018, semear `UnlockedCharacterClasses` (ver conta `testunlock` em
  `VersionSeasonSix/TestAccounts/Unlocked.cs`).
- **Sessão fantasma**: fechar o cliente à força (`Stop-Process -Force`) logo após login pode deixar
  a conta ocupada no servidor ("já conectada"); reiniciar o OpenMU limpa.
- **Structs binárias `.bmd` vs `MAX_CLASS` (`TASK-037`, 2026-12-14):** ao passar de `7` para `8` classes (`MUGLOK_ADD_GROWLANCER`, **Grow Lancer = 28 / Mirage Lancer = 29**), manter `MAX_BMD_CLASS = 7` nas structs em disco (`_struct.h`: `Script_Item`, `Script_Quest_Class_Act`, `SKILL_ATTRIBUTE`, `QUEST_CLASS_ACT`, `ITEM_SET_OPTION`) e fazer unpack explícito de 84B no `OpenItemScript`, carregando requisitos da 8ª+ classe via `Data\Local\RealMuClassReq.tsv` (`Platform/RealMuModelRegistry`). Assim nenhum `.bmd` legado corrompe nem desloca `sizeof`.
- **Protocolo e bit-layout para 16 classes (`TASK-039`, `DEC-006`, 2026-12-14):**
  - **OpenMU:** classes `8..15` (`Number 32..63`, começando em `RuneWizard = 32` / `GrandRuneMaster = 33`) usam bit 5 (`0x20`), codificado no bit livre `0x10` de `preview[17]` (`AppearanceSerializer.cs`) e `0x01` de `span[18]` em `CharacterCreationSuccessful` (`ShowCreatedCharacterPlugIn.cs`). `CharacterClasses.All` deve ser `-1L` (64 bits).
  - **Cliente (`MUGLOK_EXTENDED_CLASSES_16`):** `MAX_CLASS = 16`, `MODEL_BODY_NUM = 48`, `MUGLOK_ACTIVE_CLASS_COUNT = 16` (todas as 16 classes `#0..#15` / `#1..#16` ativas em `_WIN32` a partir da `TASK-041`); layout interno `BYTE c->Class` (`0x0F` base, `0x10` 2ª, `0x20` 3ª) centralizado em `Platform/Class16Codec.h`.
  - **UI de criação (`CharMakeWin.cpp`):** coluna esquerda (`x + 8`) reservada para classes `8..15`, altura `24` por linha (`121 + 7*24 + 26 = 315 < 317`).
  - **Classes estendidas #10–#16 (`TASK-041`, `2026-12-15`):** `Slayer=36/37`, `GunCrusher=40/41`, `WhiteWizard=44/45`, `Mage=48/49`, `IllusionKnight=52/53`, `Alchemist=56/57` e `Crusader=60/61` inicializadas em `ClassExtendedHeroes.cs`, com contas vitrine `herois`/`herois` e `herois2`/`herois2`.
