# Domínio `patcher/`

Responsável pela verificação de manifesto, planejamento incremental, download resiliente, validação SHA-256 antes da instalação e rollback seguro de arquivos do cliente no `launcher-pc`.

## Estrutura

- `src/types/Patcher.types.ts` — contratos, DTOs, tipos e interfaces públicas do domínio.
- `src/domain/` — `PatchManifestValidator` (validação de fronteira e anti-path-traversal) e `PatchPlanBuilder`.
- `src/application/` — `ApplyPatchUseCase` (orquestração com staging e rollback).
- `src/infrastructure/` — `Sha256Verifier`, `LocalFileSystem` e `HttpFileDownloader`.
- `test/` — testes unitários, de integração local e fixtures.

## Como testar

No Windows (checkout `C:\dev\mu-launcher` com dependências instaladas):

```powershell
npm test
```
