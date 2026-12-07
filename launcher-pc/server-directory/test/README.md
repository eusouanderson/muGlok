# Testes do Domínio `server-directory/`

## Cobertura atual

- **Unitários (`unit/`):**
  - `ServerCatalogValidator.test.ts` — validação de catálogo, rejeição de porta inválida, IDs duplicados, `manifestUrl` não HTTP e `defaultServerId` inexistente.
- **Integração local (`integration/`):**
  - `LoadLauncherFeedUseCase.test.ts` — servidor HTTP local + servidor TCP local (`net.createServer` em `127.0.0.1`) validando status online/offline + latência e fallback seguro quando o catálogo remoto está indisponível.

## Como executar

```powershell
npm test
```
