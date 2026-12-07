# Plano de Desenvolvimento por Fases (Fases 0–8)

## Fase 0 — Auditoria e baseline
**Objetivo:** saber o que foi baixado e reproduzir builds.
- Verificar SO, hardware, ferramentas instaladas, branches e commits.
- Ler documentos e licenças de ambos os repositórios.
- Fazer build Windows do cliente, se dependências, assets e licença permitirem.
- Fazer build Android `assembleDebug` e guardar logs.
- Instalar/abrir APK em dispositivo ou emulador; registrar tela, crash e logs.
- Executar launcher Electron em modo dev e build de distribuição.
- Criar `docs/BASELINE.md` com status confirmado, comandos, erros e versões.
- **Aceite:** builds reproduzíveis ou bloqueios descritos com logs concretos.

## Fase 1 — Cliente Android mínimo
**Objetivo:** app abre e carrega o pipeline sem crash.
- Validar Android Studio/SDK/NDK/JDK/Gradle/CMake.
- Conferir ABI `arm64-v8a` e, se necessário, `armeabi-v7a`.
- Conferir manifest, `NativeActivity`, permissões, EGL/GLES e ciclo de vida.
- Preparar assets localmente em `android/app/src/main/assets/Data/` ou mecanismo documentado de cópia.
- Resolver caminhos, diferenças de maiúsculas/minúsculas, memória e logs.
- Validar renderização de login/servidor/personagem, teclado virtual e touch.
- **Aceite:** APK instala e abre em aparelho real; logs e limitações registrados.

## Fase 2 — Gameplay Android e controle touch
**Objetivo:** cliente Android jogável em ambiente de teste.
- Corrigir renderização de modelos, animações, efeitos, UI e fontes.
- Implementar/validar IME/teclado virtual, multi-touch, botões e escala de interface.
- Validar FPS, consumo de memória, aquecimento, orientação e resolução.
- Áudio pode ficar para etapa posterior, mas deve ser listado como limitação.
- Testar login, personagem, mundo, movimento, NPC, inventário e desconexão.
- **Aceite:** fluxo mínimo de gameplay funciona em dispositivo-alvo, não apenas em emulador.

## Fase 3 — Decisão e integração do servidor
**Objetivo:** provar compatibilidade cliente-servidor.
- Criar ambiente de servidor local isolado.
- Configurar Connect Server, Game Server, banco e IP/portas de teste.
- Criar contas de teste e dados limpos.
- Inspecionar protocolo/criptografia do cliente e servidor; documentar incompatibilidades.
- Testar handshake, login, lista/criação de personagem, seleção, entrada no mapa, movimento e logout.
- Garantir que PC e Android usem o mesmo backend e persistência.
- **Aceite:** PC e Android autenticam e acessam o mesmo mundo/personagens sem duplicação ou corrupção.

## Fase 4 — Launcher PC
**Objetivo:** launcher Windows funcional, com marca própria e seguro.
- Rodar `npm install` ou comando indicado no `README` e registrar versão do Node.
- Mapear UI, config, news, patcher, processo de jogo e permissões.
- Configurar URL de patch, versão, manifest de arquivos, hash/checksum e download resiliente.
- Adicionar seleção de servidor, status online/offline, notícias e botão Jogar.
- Validar instalação limpa, atualização incremental, reparo e rollback.
- Evitar execução de arquivos baixados sem validação de hash/assinatura.
- **Aceite:** launcher instala/atualiza o cliente e inicia o jogo apontando para servidor de teste.

## Fase 5 — Launcher/app Android
**Objetivo:** experiência de instalação/atualização mobile.
- Avaliar primeiro separar a lógica compartilhável do Electron e criar UI Android com Kotlin/Jetpack Compose ou alternativa multiplataforma adequada.
- Reutilizar API/manifest de patch, notícias, versão, config e endpoint (nunca APIs Electron).
- Criar tela de servidor, notícias, estado de atualização e botão Abrir Jogo.
- Considerar limites Android para baixar/instalar APKs e assets; usar fluxo de atualização dentro do app ou distribuição apropriada.
- Atualizar cliente/recursos de forma segura, sem baixar executáveis Windows.
- **Aceite:** app Android instala, baixa/verifica os recursos necessários e inicia o cliente instalado.

## Fase 6 — Serviço comum de configuração e patch
**Objetivo:** evitar configurações divergentes entre plataformas.
- Criar API HTTPS ou arquivos versionados para endpoint/porta, versão do cliente, URLs de patch, notícias e status.
- Criar manifest com SHA-256, tamanho, versão e caminho relativo de cada arquivo.
- Não expor segredos de servidor, dados de banco ou chaves privadas.
- Implementar logs, limites de requisição e fallback quando o serviço estiver offline.
- **Aceite:** PC e Android recebem a mesma configuração de servidor e versão compatível.

## Fase 7 — Site e comunidade
**Objetivo:** portal do servidor.
- Landing page, cadastro/login, download, notícias, status e ranking.
- Integrar contas com backend de forma segura; nunca duplicar senha em texto puro.
- Usar hash de senha apropriado, HTTPS, validação, rate limit e proteção contra abuso.
- Ranking e painel GM somente após definir autorização e API.
- **Aceite:** portal não permite acesso indevido nem altera dados de jogo sem autorização.

## Fase 8 — QA, beta e lançamento
- Testar rede local, internet, latência, perda de conexão, firewall e NAT.
- Testar aparelhos Android variados e Windows limpo.
- Testar atualização interrompida, disco cheio, arquivos corrompidos, login inválido e servidor offline.
- Backup/restore de banco e dados do servidor.
- Monitoramento, logs, crash reports com privacidade, plano de rollback e documentação de suporte.
- Fazer beta fechado antes de divulgar publicamente.

---

## Primeira tarefa recomendada (Fase 0)

> "Faça somente uma auditoria de Fase 0 nos dois repositórios que já estão no workspace. Não modifique código. Leia README, arquivos de instrução, estrutura, scripts e licenças; detecte as ferramentas necessárias; tente builds apenas se o ambiente e assets permitirem; gere `docs/BASELINE.md`, `docs/ARCHITECTURE.md` e `docs/ROADMAP.md`. Informe o status real, os bloqueios e qual decisão de compatibilidade cliente-servidor precisamos tomar antes de integrar o backend."
