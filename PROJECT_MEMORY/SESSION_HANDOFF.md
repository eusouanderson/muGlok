# Handoff de Sessão — MuGlok

- **Data:** `2026-12-28`
- **Estado geral:** **Pacote `v0.1.0-alpha.42`** (`TASK-230` + **Árvore do Legado V1 `LT-001`–`LT-011`**) compilado, assinado, OpenMU reiniciado e pronto para validação ao vivo!
  - **PC (`Main.exe`):** `I:\MuGlok-Dev\run-pc-test\Main.exe` e `I:\MuGlok-Dev\releases\MuGlok-pc-Main.exe` (`7.830.528` B, SHA-256 `1dfb5ae10f6e62016a956953cf6450fbd7956389b418908037e2510ad2ff96f1`).
  - **Android Full APK (`arm64-v8a`):** `I:\MuGlok-Dev\releases\MuGlok-android-full-arm64-v8a-debug.apk` (`1.335.409.275` B, `+19.5 KB`, SHA-256 `c9c935bebeb817a9210db2842892ecbb94e3972b93aafcfc14a1bfd940fcbb5d`, `apksigner` v2 OK).
  - **OpenMU:** `LegacyTreeTests` `5/5 PASS`, `Startup.csproj` Release `0 Error(s)`, rodando em background (`/tmp/openmu-live.log`, `44405`/`45901`/`5080`).
  - **C++17 offline:** `9/9` suítes (`12.396/12.396 PASS, 0 failures`).
- **Pendente validação ao vivo (não `DONE`):**
  - `TASK-230`: conferir `ESC → Opções → aba Auto` sem `AUTO`/`CFG` cobrindo o mapa no Windows.
  - `LT-001`–`LT-011`: abrir tecla **`T`** (PC) / **`MENU → LEG`** (Android), derrotar 1 dos 14 chefes (ex.: *Ice Queen*, *Gorgon*, *Balrog*, *Hydra*), verificar toast `0xF3 0xE5`, despertar nó e conferir bônus em `C`/combate.
  - `ENH-001`–`ENH-022`: teste A/B `Remaster=OFF` vs `ON` em Lorencia.
- **Próximo passo:** Usuário testar `v0.1.0-alpha.42` e aprovar/ajustar balanceamento e eventuais novos chefes (`LT-012`).
