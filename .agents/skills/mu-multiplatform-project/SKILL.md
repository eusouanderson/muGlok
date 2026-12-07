---
name: mu-multiplatform-project
description: >-
  Guia técnico e plano por fases para desenvolver um projeto independente de MU Online
  multiplataforma (cliente C++ PC/Android, launcher Electron e servidor compartilhado).
  Use em tarefas de auditoria de baseline, arquitetura geral, mapa de repositórios,
  integração de protocolo com servidor, roadmap e documentação do projeto MuGlok.
---

# MU Online Multiplataforma (PC + Android)

## Missão

Construir, por etapas e com validação real, um projeto independente de MU Online com:
- Cliente Windows/PC baseado em `Mu-Online-CrossPlataform`.
- Cliente Android APK derivado do mesmo projeto C++ quando possível.
- Launcher Windows baseado em `mu-launcher` (Electron Forge).
- Launcher Android adaptado ou app mobile separado (nunca presumir que Electron Forge gera APK diretamente).
- Um servidor de jogo, contas e personagens compartilhados entre PC e Android.
- Site/portal opcional, patcher, notícias, ranking e painel administrativo em fases posteriores.
- Preferência por software gratuito/open source, respeitando licenças e direitos dos assets.

## Repositórios de origem

1. **Cliente cross-platform:** `https://github.com/eusouanderson/Mu-Online-CrossPlataform`
   Fork de `bhrama-br/Mu-Online-CrossPlataform` (C++ MU client, base RoxGaming 5.2, port Android em desenvolvimento).
2. **Launcher PC:** `https://github.com/eusouanderson/mu-launcher`
   Fork de `Profesor08/mu-launcher` (launcher open source com Electron Forge).

## Estrutura esperada no workspace (`MuGlok/`)

Clonar os dois repositórios completos via `git clone` (mantendo histórico e estrutura), sem mover pastas internas antes de verificar caminhos relativos, scripts de build e submódulos:

```text
MuGlok/
├── client-crossplatform/   # clone Mu-Online-CrossPlataform
├── launcher-pc/            # clone mu-launcher
├── server/                 # servidor escolhido (não existe nos dois repos)
├── mobile-launcher/        # app Android do launcher, se separado
├── web-portal/             # site/contas/ranking futuro
├── docs/                   # arquitetura, decisões, setup e testes
├── tools/                  # scripts auxiliares próprios
└── releases/               # builds locais (não commitar APK/EXE nem assets)
```

## Checklist de inspeção antes de implementar

1. Inspecionar arquivos atuais, branch, commits, `README`, `AGENTS.md`, `CLAUDE.md`, `ANDROID_PORT_README.md`, `MOBILE_PORT_ASSESSMENT.md` e licenças.
2. Confirmar que os arquivos descritos pela documentação realmente existem no checkout atual.
3. Comparar o fork com o upstream antes de importar mudanças (o fork pode estar desatualizado).
4. Fazer mudanças pequenas, documentadas e reversíveis (criar branch/commit antes de alterações grandes).

### Áreas-chave do cliente C++ (`client-crossplatform/`)
- `source/` — lógica principal, renderização e rede.
- `source/Platform/` — abstrações de plataforma e compatibilidade mobile.
- `android/` — Gradle/Android, manifest, CMake, bootstrap e scripts.
- `android/app/src/main/cpp/CMakeLists.txt` — fontes e flags Android.
- `android/app/src/main/assets/Data/` — destino esperado dos assets (não baixar/redistribuir assets proprietários automaticamente).
- `Dependencies/` — bibliotecas vendorizadas.
- `MainOLD/` — código Windows legado de referência (preservar).
- `Main.sln`, `Main.vcxproj` — build Windows/Visual Studio.

### Áreas-chave do launcher Electron (`launcher-pc/`)
- `src/` — UI, renderer, main process e lógica.
- `resources/` — ícones e recursos.
- `package.json`, `forge.config.js`, `webpack.*.config.js`, `tsconfig.json`, `.github/workflows/`, `README.md`.
- Identificar APIs exclusivas de Electron/desktop (filesystem, processos externos, download/patch, caminhos Windows, chamadas a `main.exe`) e separar a lógica compartilhável da UI.

## Arquitetura-alvo

```text
PC Launcher (Electron) ──> PC MU Client ──┐
                                         ├──> Connect/Game Server ──> Database
Android Launcher/App ──> Android MU Client┘
                   └──> HTTPS patch/config/news service
```

- O launcher instala, atualiza, configura e inicia o cliente; não substitui o jogo.
- O cliente Android é um port C++ nativo com OpenGL ES, não um APK empacotado a partir do `.exe` Windows.
- Ambos os clientes precisam falar o mesmo protocolo ou ter compatibilidade comprovada para compartilhar contas e personagens.

## Gate técnico obrigatório: escolha do servidor

Avaliar o **OpenMU** como primeira opção open source, sem integrá-lo cegamente (foco documentado em Season 6 Episode 3/ENG; não inclui cliente de jogo):
- Docs: `https://openmu-docs.munique.net/`, `https://openmu-docs.munique.net/getting-started/requirements/`, `https://openmu-docs.munique.net/getting-started/game-client/`, `https://github.com/MUnique/OpenMU`
- Validar protocolo real, Connect Server, Game Server, criptografia, versão, pacotes, seleção de servidor, login, personagem, mapa, movimento, combate, persistência, licença e requisitos.
- Se incompatível com o cliente atual, apresentar trade-offs antes de implementar:
  1. Adaptar o cliente ao protocolo do servidor open source.
  2. Adaptar o servidor ao protocolo do cliente (se legal e tecnicamente viável).
  3. Escolher outro par cliente/servidor compatível.

## Ordem de trabalho por tarefa

1. Declarar objetivo e arquivos que serão inspecionados.
2. Ler o código real antes de editar.
3. Propor plano curto e riscos.
4. Aplicar a menor mudança necessária (seguindo `mu-clean-architecture-oop-types` e `mu-domain-organization-testing`).
5. Rodar build/testes adequados (usando `mu-wsl-windows-build` no ambiente híbrido WSL/Windows).
6. Reportar arquivos alterados, comandos executados, resultado real e problemas restantes.
7. Atualizar documentação (`README`, `docs/`, roadmap).
8. Não avançar fases críticas com falhas ocultas; registrar bloqueio e propor próximo passo.

## Referências detalhadas

- **Plano por fases (Fases 0–8), critérios de aceite e tarefa inicial recomendada:** [roadmap-fases.md](./references/roadmap-fases.md)
