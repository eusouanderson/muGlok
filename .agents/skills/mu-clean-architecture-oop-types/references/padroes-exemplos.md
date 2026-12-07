# Padrões Detalhados: Tipagem por Domínio, POO e SOLID

## 1. Tipagem centralizada por domínio por linguagem

### TypeScript
- Arquivo central por domínio (ex.: `src/types/Patcher.types.ts`) para tipos, interfaces, enums e aliases.
- Se houver muitos tipos, dividir por subárea dentro de `types/` com `types/index.ts` como export central (evitar barrel files excessivos e imports circulares).
- Distinguir tipos de DTO/API, entidades de domínio e tipos de UI quando tiverem semânticas diferentes.
- `index.ts` na raiz do domínio pode expor a API pública organizada.

Exemplo (`launcher/patcher/src/types/Patcher.types.ts`):
```typescript
export type PatchStatus =
  | "idle"
  | "checking"
  | "downloading"
  | "verifying"
  | "installing"
  | "completed"
  | "failed";

export interface PatchFile {
  path: string;
  url: string;
  sha256: string;
  sizeBytes: number;
}

export interface PatchManifest {
  clientVersion: string;
  files: PatchFile[];
}

export interface PatchProgress {
  status: PatchStatus;
  totalBytes: number;
  downloadedBytes: number;
  currentFile?: string;
}

export interface PatcherConfig {
  manifestUrl: string;
  installDirectory: string;
}
```

### C++
- Header público do domínio: `types/PatcherTypes.hpp` ou `PatcherTypes.hpp`.
- Preferir `using`, `enum class`, `struct` e classes em vez de `typedef` genérico ou macros para tipos.
- Manter tipos internos privados; evitar incluir headers de implementação em interfaces públicas; nunca criar um header global gigantesco com todos os tipos do cliente.

### C# (código novo)
- Tipos por domínio em `Types/` ou arquivos idiomáticos próximos das entidades.
- Usar `record` para DTO/value objects e classes para objetos com identidade/comportamento; evitar tipos mutáveis compartilhados desnecessariamente.

### Kotlin/Android (código novo)
- Tipos em `types/` ou `model/` dentro do domínio.
- Usar `data class`, sealed types e enums adequadamente; não centralizar tipos de todos os módulos em um único package global.

---

## 2. Organização conceitual por domínio e exemplo `patcher/`

Adaptar às convenções da stack **sem criar subpastas vazias ou camadas desnecessárias** (em C++/Android, preservar caminhos exigidos pelo sistema de build e documentar o mapeamento):

```text
patcher/
├── src/
│   ├── types/
│   │   └── Patcher.types.ts        # tipos, enums, DTOs e contratos do domínio
│   ├── domain/                     # entidades e regras de negócio puras
│   │   ├── PatchManifest.ts
│   │   └── PatchPlan.ts
│   ├── application/                # casos de uso / orquestração
│   │   └── ApplyPatchUseCase.ts
│   ├── infrastructure/             # filesystem, HTTP, banco, APIs externas
│   │   ├── HttpFileDownloader.ts
│   │   ├── LocalFileSystem.ts
│   │   └── Sha256Verifier.ts
│   └── presentation/               # UI/adapters, se aplicável
│       └── PatcherController.ts
├── test/
│   ├── unit/
│   │   ├── PatchPlan.test.ts
│   │   └── Sha256Verifier.test.ts
│   ├── integration/
│   │   └── ApplyPatchUseCase.test.ts
│   └── fixtures/
├── docs/                           # opcional
├── README.md
└── index.ts
```

---

## 3. POO e SOLID: aplicação prática

- **S — Single Responsibility:** uma razão principal para mudar (`PatchManifestReader`, `PatchDownloader`, `ChecksumVerifier`, `PatchOrchestrator` — nunca um `LauncherManager` que faz tudo).
- **O — Open/Closed:** usar interfaces/estratégias quando houver variações concretas (ex.: múltiplas fontes de patch ou autenticação); não abstrair um único caminho simples sem previsão real de variação.
- **L — Liskov Substitution:** implementações respeitam contratos, pré-condições, erros e semântica; evitar herança com comportamento incompatível.
- **I — Interface Segregation:** interfaces pequenas e específicas (`IFileDownloader` não expõe UI ou banco).
- **D — Dependency Inversion:** regras de negócio não dependem diretamente de SO/rede/banco concretos; usar adapters e injeção via construtor; evitar Service Locator global e singletons mutáveis como atalho.

---

## 4. Testes e qualidade arquitetural

- Toda regra de negócio nova exige unit tests; toda integração crítica exige integration/contract tests na pasta `test/` do domínio.
- Executar lint, formatter, análise estática, testes e build após cada mudança arquitetural.
- Nunca afirmar cobertura sem relatório real; para protocolo, usar fixtures controladas e dados não sensíveis.

---

## 5. Primeira tarefa recomendada

> "Faça uma auditoria nos repositórios atuais sem modificar código. Identifique linguagens, módulos e domínios. Para cada domínio, proponha arquitetura POO/SOLID pragmática, arquivo central de tipos e API pública. Avalie como aplicar isso sem quebrar os builds existentes. Gere `docs/ARCHITECTURE_STANDARDS.md` e atualize o mapa de domínios. Não reescreva nem mova o projeto inteiro; proponha migração incremental e aguarde validação."
