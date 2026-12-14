# Build do APK sem travar o PC (Windows)

Projeto independente MuGlok. Aplica-se a `client-crossplatform/android/`.

## Causas encontradas (2026-12-14)

| # | Causa | Evidência |
|---|-------|-----------|
| 1 | Compilava **2 ABIs** (`arm64-v8a` + `armeabi-v7a`): ~838 compilações C++ | `abiFilters` em `app/build.gradle`; existia `.cxx/Debug/*/armeabi-v7a` |
| 2 | **Sem limite de jobs**: o Ninja do AGP abre 1 `clang++` por núcleo lógico (8) em 419 `.cpp`, vários com 10–19 mil linhas (`ZzzEffect.cpp` 19 483, `WSclient.cpp` 15 706, `ZzzCharacter.cpp` 15 303) | 8 clang grandes + WSL (4 GB reservados) em 16 GB de RAM, pagefile ~2,4 GB |
| 3 | Gradle sem limite de workers/projetos em paralelo | `gradle.properties` só tinha `-Xmx2048m` |
| 4 | **JDK 26 no PATH**: `Unsupported class file major version 70` com Gradle 9.0‑milestone‑1/AGP 8.13 (suporta JDK 17–24) | `java` do PATH = `jdk-26.0.2`; existe `jdk-21.0.12` |
| 5 | Desligamentos súbitos do Windows (EventLog **6008**, sem BSOD) durante builds longos: 13/12 22:43, 22:51 e 22:57 | carga de 100 % de CPU sustentada |

> Limite do que o software resolve: desligamento sem tela azul sob carga sustentada costuma indicar
> **temperatura/fonte**. As mudanças reduzem a carga ao mínimo, mas não substituem checar a temperatura
> da CPU (limpeza/pasta térmica) se o PC ainda desligar com o build leve.

## Correções

- `app/build.gradle`: ABI padrão **só `arm64-v8a`**; `-PmuAbis=arm64-v8a,armeabi-v7a` para ambas.
- `app/src/main/cpp/CMakeLists.txt`: Ninja *job pools* — compilação `MU_NATIVE_BUILD_JOBS` (padrão **2**), link **1**.
  Confirmado em `CMakeFiles/rules.ninja`: `pool mu_compile_pool depth = 2`, `pool mu_link_pool depth = 1`.
- `gradle.properties`: `workers.max=2`, `parallel=false`, `vfs.watch=false`, `MaxMetaspaceSize=512m`.
- CI (`.github/workflows/android-apk-release.yml`) continua gerando as duas ABIs, de forma explícita (`-PmuAbis=... -PmuNativeJobs=4`).
- `tools/build-android-apk-safe.ps1`: recusa iniciar com pouca RAM/disco, escolhe JDK 17–24 **só para o processo**
  (não altera `PATH`/`JAVA_HOME` globais), usa `--no-daemon --max-workers=2` e prioridade `BelowNormal`
  herdada por `java`/`ninja`/`clang`.

## Como gerar o APK

```powershell
powershell -ExecutionPolicy Bypass -File I:\MuGlok-Dev\build-android-apk-safe.ps1 `
  -ProjectDir I:\MuGlok-Dev\mu-glok\client-crossplatform\android
# opcional: -Task assembleRelease  -Abis "arm64-v8a,armeabi-v7a"  -NativeJobs 2
```

Antes: feche Android Studio/navegador e rode `wsl --shutdown` (libera os 4 GB do WSL). Se ainda travar,
use `-NativeJobs 1`. No Android Studio os limites de `gradle.properties`/CMake/ABI também valem; ele usa o
JBR próprio (não o JDK 26).
