# Arquitetura do Projeto MuGlok (MU Online Multiplataforma)

> **Identidade do projeto:** MuGlok é um projeto de servidor e ecossistema **independente**, sem qualquer afiliação oficial com MU Online (Webzen) ou OpenMU (MUnique).

---

## 1. Arquitetura-Alvo

```text
PC Launcher (Electron) ──> PC MU Client (C++ Win32/OpenGL) ──┐
                                                             ├──> Connect/Game Server ──> Database
Android Launcher/App   ──> Android MU Client (C++/OpenGL ES) ┘
                   └──────> Serviço HTTPS comum (config / patch manifest / news / status)
```

Princípios arquiteturais centrais:
- **Launchers não substituem o jogo:** apenas instalam, validam integridade (SHA-256), atualizam, configuram e iniciam o cliente da plataforma correspondente.
- **Cliente Android nativo:** compilado do código C++ compartilhado com camada de plataforma e OpenGL ES 2.0 (`source/Platform/` + `android/`), nunca empacotando `.exe` Windows em APK.
- **Estado compartilhado PC + Android:** ambos os clientes devem se conectar ao mesmo Connect Server / Game Server e à mesma persistência de contas e personagens.
- **Lógica compartilhável fora do Electron:** o launcher Android (Fase 5) deve reutilizar o contrato HTTPS de manifesto/versão/notícias/endpoints, nunca APIs exclusivas do Electron ou Registro do Windows.

---

## 2. Arquitetura Real Observada no Checkout Atual

### 2.1 Cliente Cross-Platform (`client-crossplatform/`)
- **Windows:** `source/Winmain.cpp` (Win32 `HWND`/`HDC`/`HGLRC`, `wgl`, pipeline fixo OpenGL, `DirectSound`/`wzAudio`, `GDI`/`Imm*` IME, `Winsock` + `WSAAsyncSelect`, links estáticos em `Dependencies/lib/` incluindo `SimpleModulus.lib`).
- **Android (`android/` + `source/Platform/`):** `NativeActivity` -> `android_main()` (`android_bootstrap.cpp`), contexto EGL/OpenGL ES 2.0 (`AndroidEglWindow`, `OpenGLESRenderBackend`), compat Win32/Winsock (`AndroidWin32Compat`, `WinsockAndroidCompat`, `AndroidNetworkPollCompat` usando `poll()`), resolução de caminhos case-insensitive (`fopen_ci`), rasterização TTF via `stb_truetype` (`AndroidTextRenderer`) e áudio silenciado (`AudioAndroidStub.cpp`).
- **Configuração em runtime:** `Configs.xtm` / `CustomJewel.xtm` (`CProtect`), `config.ini` e overrides via `client_runtime.ini` (`ConnectServerHost`, `ConnectServerPort`, `GameServerHost`, `GameServerPort`).

### 2.2 Launcher PC (`launcher-pc/`)
- **Main process (`src/main/`):** Electron 14 (`nodeIntegration: true`, `contextIsolation: false`), leitura/gravação das opções do cliente diretamente no Registro do Windows (`HKCU\Software\WEBZEN\Mu\Config` via `winreg`), detecção de processo via `tasklist` e disparo de `E:\Games\Mu\main.exe` via `child_process.exec`.
- **Renderer (`src/renderer/`):** React 16 + MobX 5 + styled-components; atualizador em `src/renderer/utils/updater.ts` ainda é apenas um stub (`fakeUpdate`).

---

## 3. Gate Técnico Obrigatório: Compatibilidade de Protocolo (RoxGaming 5.2 × OpenMU)

Não existe compatibilidade automática garantida entre o cliente atual e o OpenMU. Evidências diretas encontradas no código de `client-crossplatform/`:

1. **Versão e Serial do protocolo no cliente:**
   - Em `source/WSclient.cpp` (linhas 132–133):
     - `Version[5] = { '1' + 1, '0' + 2, '4' + 3, '0' + 4, '5' + 5 }` (versão codificada `10405`, base RoxGaming 5.2 usando namespaces `SEASON3B`).
     - `Serial[17] = "TbYehR2hFUPBKgZj"`.
   - Em `source/Protect.h` (`MAIN_FILE_INFO`): `Configs.xtm` também pode sobrescrever `IpAddress`, `IpAddressPort`, `ClientVersion[8]`, `ClientSerial[17]` e `CharListS13`.
2. **Criptografia de pacotes divergente entre Windows e Android no estado atual:**
   - O protocolo utiliza `gPacketManager` (`PacketManager.cpp`, chaves direcionais `Enc1.dat`/`Dec2.dat` validadas em `GamePacketCryptoBootstrap.cpp`) **e** `CSimpleModulus` (`g_SimpleModulusCS` / `g_SimpleModulusSC` em `WSclient.cpp`, linhas 137–138 e 11873–11879).
   - No Windows, `Main.vcxproj` linka `SimpleModulus.lib` pré-compilada.
   - No Android, `source/Platform/LegacyClientRuntime.cpp` (linhas 91–179) implementa `CSimpleModulus` como **no-op pass-through (`memcpy`)** e faz `LoadEncryptionKey`/`LoadDecryptionKey` retornarem `FALSE`.
3. **Referência OpenMU:**
   - OpenMU documenta suporte principal a clientes Season 6 Episode 3 / ENG e exige alinhamento exato de versão, serial, chaves SimpleModulus (`Enc1`/`Dec2`) e opcodes de pacotes de Connect Server / Game Server.
   - Documentação oficial para consulta na Fase 3: `https://openmu-docs.munique.net/getting-started/game-client/`.

### Decisão obrigatória antes da Fase 3 (opções e trade-offs)

| Opção | Descrição | Trade-offs |
| :--- | :--- | :--- |
| **Opção 1 (Preferencial para OpenMU)** | Avaliar OpenMU (`MUnique/OpenMU`) e adaptar/alinhar o cliente C++ (`Version`, `Serial`, `CSimpleModulus` real no Android em vez de stub, e eventuais opcodes divergentes) para conversar com o protocolo suportado pelo OpenMU. | Mantém backend open source maduro, gratuito e bem documentado; exige inspeção e ajuste fino na camada de rede/criptografia do cliente (e implementação/substituição de `SimpleModulus` no Android). |
| **Opção 2** | Adaptar o servidor (OpenMU ou fork/servidor open source) para aceitar a versão/opcodes/criptografia exatos do cliente RoxGaming 5.2 (incluindo clientes sem SimpleModulus ou com chaves específicas). | Evita mexer no protocolo do cliente PC se ele já estiver fechado com `Configs.xtm`, mas cria divergência de protocolo no servidor e aumenta custo de manutenção de upstream. |
| **Opção 3** | Escolher outro par cliente/servidor open source já compatível nativamente. | Reduz risco imediato de protocolo, mas pode descartar o port Android já iniciado em `client-crossplatform/`. |

> **Regra:** nenhuma integração será declarada pronta antes de teste end-to-end comprovado com PC e Android autenticando e entrando no mesmo mundo/personagens no mesmo servidor local.
