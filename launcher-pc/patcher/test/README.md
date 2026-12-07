# Testes do Domínio `patcher/`

## Cobertura atual

- **Unitários (`unit/`):**
  - `PatchManifestValidator.test.ts` — validação de esquema, rejeição de path traversal (`..`), caminhos absolutos, SHA-256 inválido, URL não HTTP(S), `sizeBytes` negativo e duplicatas.
  - `Sha256Verifier.test.ts` — cálculo SHA-256 real em arquivo temporário e verificação positiva/negativa.
  - `PatchPlanBuilder.test.ts` — detecção de `download`, `skip` e `repair` com cálculo de `totalBytesToDownload`.
- **Integração local (`integration/`):**
  - `ApplyPatchUseCase.test.ts` — servidor HTTP efêmero em `127.0.0.1` testando instalação limpa, execução incremental (`skip`), rejeição de arquivo adulterado antes da instalação (com rollback) e falha de servidor offline.

## Limitações / Não coberto ainda

- Testes automatizados de GUI Electron / IPC no renderer (`PlayButton`, `ProgressBar`).
- Download HTTPS com certificado real em ambiente de staging.

## Como executar

```powershell
npm test
```
