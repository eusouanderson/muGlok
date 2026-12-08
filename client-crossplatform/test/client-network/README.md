# Testes do Domínio `client-network`

Suíte de testes em C++ para validar `CPacketManager` (`PacketManager.cpp`), `CSimpleModulus` portável (`Platform/SimpleModulusPortable.cpp`), `CProtect` (`Protect.cpp` + `CCRC32.cpp`) e o gate E2E contra OpenMU local.

## 1. Suíte Unitária Offline (`PacketAndProtectTests.cpp` — 8 casos)

Usa **apenas dados e chaves sintéticas** (sem rede pública ou assets proprietários):

1. `TestLoadKeysValidation` — validação de `ENCDEC_HEADER` (`6` bytes, `header = 4370`) e carregamento XOR de chaves sintéticas em `CPacketManager`.
2. `TestEncryptDecryptRoundTripAndTamperRejection` — round-trip de 1 bloco (`8→11→8`) e múltiplos blocos (`20→33→20`) + rejeição de pacote adulterado (`DecryptBlock == -1`).
3. `TestStreamBufferAndXorExtraction` — `AddData` + `ExtractPacket` em pacote `0xC1` e rejeição de cabeçalho inválido.
4. `TestProtectReadMainFileAndSizeValidation` — leitura de `Configs.xtm` sintético via `CProtect::ReadMainFile` com cálculo de `CRC32` e rejeição de arquivo com tamanho inválido.
5. `TestLoginVersionSerialAndBuxConvertContract` — validação do contrato de versão (`"10405"`) e inversão do `BuxConvert` (`{ 0xFC, 0xCF, 0xAB }`).
6. `TestSimpleModulusEncryptSizeQueryAndRoundTrip` — consulta de tamanho (`Encrypt(nullptr, ...)`), round-trip de múltiplos blocos em `CSimpleModulus` e rejeição de bloco adulterado (`-1`).
7. `TestSimpleModulusLoadSaveKeyAndBuffer` — persistência e carga via `LoadKeyFromBuffer`, `SaveAllKey` e `LoadAllKey`.
8. `TestSimpleModulusCrossCompatibilityWithPacketManager` — paridade byte-a-byte cifrando com `CSimpleModulus` e decifrando com `CPacketManager` (e vice-versa).

### Como compilar e executar no WSL

```bash
cd client-crossplatform
mkdir -p test/client-network/build
g++ -std=c++17 -Wall -Wextra -Isource \
  test/client-network/PacketAndProtectTests.cpp \
  source/PacketManager.cpp \
  source/Platform/SimpleModulusPortable.cpp \
  source/Protect.cpp \
  source/CCRC32.cpp \
  -o test/client-network/build/network_tests \
  && ./test/client-network/build/network_tests
```

## 2. Sonda E2E Opt-in contra OpenMU Local (`OpenMuE2EProbe.cpp`)

**Não faz parte** dos testes unitários offline nem dos binários de produção. Requer uma instância local do OpenMU rodando em `127.0.0.1` (`-demo -autostart -version:season6 -resolveIP:127.0.0.1`).

Valida em TCP real: ConnectServer (`127.0.0.1:44405`, `0xF4 0x06`/`0x03` → `127.0.0.1:45901`), GameServer Welcome (`0xF1 0x00`), Login `0xC3` (`0xF1 0x01`) cifrado com `CSimpleModulus::Encrypt` + `DefaultKeys.Xor32Key` e `CharacterList` (`0xF3 0x00`).

```bash
g++ -std=c++17 -Wall -Wextra -Isource \
  test/client-network/OpenMuE2EProbe.cpp \
  source/Platform/SimpleModulusPortable.cpp \
  -o test/client-network/build/openmu_e2e_probe
```
