# Testes do Domínio `client-network`

Suíte automatizada em C++ para validar o comportamento real de `CPacketManager` (`PacketManager.cpp`), `CProtect` (`Protect.cpp` + `CCRC32.cpp`) e contratos de enquadramento/ofuscação de login no cliente C++, usando **apenas dados e chaves sintéticas de teste** (sem dependências de rede pública ou assets proprietários).

## Cobertura atual (5 casos)

1. `TestLoadKeysValidation` — validação de cabeçalho `ENCDEC_HEADER` (`6` bytes, `header = 4370`) e carregamento XOR de chaves sintéticas em `CPacketManager`.
2. `TestEncryptDecryptRoundTripAndTamperRejection` — round-trip de 1 bloco (`8→11→8`) e múltiplos blocos (`20→33→20`) + rejeição de pacote adulterado (`DecryptBlock == -1`).
3. `TestStreamBufferAndXorExtraction` — `AddData` + `ExtractPacket` em pacote `0xC1` e rejeição de cabeçalho inválido.
4. `TestProtectReadMainFileAndSizeValidation` — leitura de `Configs.xtm` sintético via `CProtect::ReadMainFile` com cálculo de `CRC32` e rejeição de arquivo com tamanho inválido.
5. `TestLoginVersionSerialAndBuxConvertContract` — validação do contrato de versão (`"10405"`) e inversão do `BuxConvert` (`{ 0xFC, 0xCF, 0xAB }`).

## Limitações / Ainda não coberto

- Testes end-to-end contra instância local do OpenMU (aguarda decisão e `.NET SDK` na Fase 3).
- Substituição do stub `CSimpleModulus` em `source/Platform/LegacyClientRuntime.cpp` (a validar quando o loop completo `WSclient.cpp` for testado no Android).

## Como compilar e executar no WSL

```bash
mkdir -p test/client-network/build
g++ -std=c++17 -Wall -Wextra -Isource \
  test/client-network/PacketAndProtectTests.cpp \
  source/PacketManager.cpp \
  source/Protect.cpp \
  source/CCRC32.cpp \
  -o test/client-network/build/network_tests \
  && ./test/client-network/build/network_tests
```
