# Domínio `server-directory/`

Responsável pelo catálogo de servidores, validação de manifesto de catálogo, verificação TCP online/offline com latência, feed de notícias e fallback local no `launcher-pc`.

## Estrutura

- `src/types/ServerDirectory.types.ts` — tipos, DTOs e contratos do domínio.
- `src/domain/ServerCatalogValidator.ts` — validação de fronteira de servidores, portas, URLs e notícias.
- `src/application/LoadLauncherFeedUseCase.ts` — carregamento com fallback + sondagem paralela de status.
- `src/infrastructure/` — `HttpCatalogClient` e `TcpServerStatusProbe`.
- `test/` — testes unitários, de integração local e fixtures.
