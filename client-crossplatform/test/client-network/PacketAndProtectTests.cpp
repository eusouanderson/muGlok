#include <cassert>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>

#include "PacketManager.h"
#include "Platform/ProtocolProfile.h"
#include "Protect.h"

#ifndef BOOL
typedef int BOOL;
#endif
#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif
#include "SimpleModulus.h"

#if !defined(_MSC_VER) && !defined(__forceinline)
#define __forceinline inline
#endif
#ifndef ZeroMemory
#define ZeroMemory(ptr, sz) std::memset((ptr), 0, (sz))
#endif
inline int SendPacket(char*, int, BOOL, BOOL) { return 0; }
#include "StreamPacketEngine.h"

namespace
{
const DWORD kSaveLoadXor[4] = { 0x3F08A79B, 0xE25CC287, 0x93D27AB9, 0x20DEA7BF };
const BYTE kBuxCodeLogin[3] = { 0xFC, 0xCF, 0xAB };
const BYTE kBuxCodeProtect[3] = { 0xF2, 0x95, 0x54 };
const BYTE kXorFilter[32] = {
    0xE7, 0x6D, 0x3A, 0x89, 0xBC, 0xB2, 0x9F, 0x73,
    0x23, 0xA8, 0xFE, 0xB6, 0x49, 0x5D, 0x39, 0x5D,
    0x8A, 0xCB, 0x63, 0x8D, 0xEA, 0x7D, 0x2B, 0x5F,
    0xC3, 0xB1, 0xE9, 0x83, 0x29, 0x51, 0xE8, 0x56
};

struct SyntheticKeyFiles
{
    std::string enc_path;
    std::string dec_path;
};

void WriteKeyFile(const std::string& path, WORD header_id, const DWORD modulus[4], const DWORD key[4], const DWORD xor_key[4])
{
    ENCDEC_HEADER header;
    header.header = header_id;
    header.size = static_cast<DWORD>(sizeof(ENCDEC_HEADER) + sizeof(ENCDEC_DATA));

    ENCDEC_DATA encoded;
    for (int i = 0; i < 4; ++i)
    {
        encoded.Modulus[i] = modulus[i] ^ kSaveLoadXor[i];
        encoded.Key[i] = key[i] ^ kSaveLoadXor[i];
        encoded.Xor[i] = xor_key[i] ^ kSaveLoadXor[i];
    }

    FILE* file = std::fopen(path.c_str(), "wb");
    assert(file != nullptr);
    const size_t wrote_header = std::fwrite(&header, 1, sizeof(header), file);
    const size_t wrote_data = std::fwrite(&encoded, 1, sizeof(encoded), file);
    std::fclose(file);
    assert(wrote_header == sizeof(header));
    assert(wrote_data == sizeof(encoded));
}

SyntheticKeyFiles CreateSyntheticKeyPair(const std::string& prefix)
{
    // Synthetic modular inverse pair mod 65537: 3 * 21846 = 65538 == 1 (mod 65537)
    const DWORD modulus[4] = { 65537u, 65537u, 65537u, 65537u };
    const DWORD enc_key[4] = { 3u, 3u, 3u, 3u };
    const DWORD dec_key[4] = { 21846u, 21846u, 21846u, 21846u };
    const DWORD xor_key[4] = { 0x1111u, 0x2222u, 0x3333u, 0x4444u };

    SyntheticKeyFiles files;
    files.enc_path = prefix + "_enc.dat";
    files.dec_path = prefix + "_dec.dat";
    WriteKeyFile(files.enc_path, 4370, modulus, enc_key, xor_key);
    WriteKeyFile(files.dec_path, 4370, modulus, dec_key, xor_key);
    return files;
}

void TestLoadKeysValidation()
{
    const std::string prefix = "/tmp/muglok_test_keys_case1";
    const SyntheticKeyFiles keys = CreateSyntheticKeyPair(prefix);
    const std::string bad_path = prefix + "_bad.dat";
    const DWORD dummy[4] = { 1u, 1u, 1u, 1u };
    WriteKeyFile(bad_path, 9999, dummy, dummy, dummy);

    CPacketManager manager;
    assert(sizeof(ENCDEC_HEADER) == 6);
    assert(manager.LoadEncryptionKey(keys.enc_path.c_str()) == true);
    assert(manager.LoadDecryptionKey(keys.dec_path.c_str()) == true);
    assert(manager.LoadEncryptionKey(bad_path.c_str()) == false);
    assert(manager.LoadEncryptionKey("/tmp/muglok_does_not_exist.dat") == false);

    std::remove(keys.enc_path.c_str());
    std::remove(keys.dec_path.c_str());
    std::remove(bad_path.c_str());
    std::cout << "PASS: TestLoadKeysValidation\n";
}

void TestEncryptDecryptRoundTripAndTamperRejection()
{
    const std::string prefix = "/tmp/muglok_test_keys_case2";
    const SyntheticKeyFiles keys = CreateSyntheticKeyPair(prefix);

    CPacketManager manager;
    assert(manager.LoadEncryptionKey(keys.enc_path.c_str()));
    assert(manager.LoadDecryptionKey(keys.dec_path.c_str()));

    // Single 8-byte block -> 11 encrypted bytes -> 8 decrypted bytes
    BYTE plain8[8] = { 0x01, 0xF1, 0x01, 0x12, 0x34, 0x56, 0x78, 0x9A };
    BYTE enc11[11] = { 0 };
    BYTE dec8[8] = { 0 };
    const int enc_len_1 = manager.Encrypt(enc11, plain8, 8);
    assert(enc_len_1 == 11);
    const int dec_len_1 = manager.Decrypt(dec8, enc11, enc_len_1);
    assert(dec_len_1 == 8);
    assert(std::memcmp(plain8, dec8, 8) == 0);

    // Multi-block 20-byte payload -> 33 encrypted bytes -> 20 decrypted bytes
    BYTE plain20[20];
    for (int i = 0; i < 20; ++i)
    {
        plain20[i] = static_cast<BYTE>((i * 13 + 7) & 0xFF);
    }
    BYTE enc33[33] = { 0 };
    BYTE dec24[24] = { 0 };
    const int enc_len_2 = manager.Encrypt(enc33, plain20, 20);
    assert(enc_len_2 == 33);
    const int dec_len_2 = manager.Decrypt(dec24, enc33, enc_len_2);
    assert(dec_len_2 == 20);
    assert(std::memcmp(plain20, dec24, 20) == 0);

    // Tampered encrypted block must fail checksum in DecryptBlock (-1)
    BYTE tampered[11];
    std::memcpy(tampered, enc11, sizeof(tampered));
    tampered[5] ^= 0xFF;
    assert(manager.DecryptBlock(dec8, tampered) == -1);

    std::remove(keys.enc_path.c_str());
    std::remove(keys.dec_path.c_str());
    std::cout << "PASS: TestEncryptDecryptRoundTripAndTamperRejection\n";
}

void TestStreamBufferAndXorExtraction()
{
    BYTE plain_packet[10] = { 0xC1, 0x0A, 0xF4, 0x06, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66 };
    BYTE wire_packet[10];
    std::memcpy(wire_packet, plain_packet, sizeof(plain_packet));

    // Server applies stream XOR backwards from size-1 down to 3 (end+1 for 0xC1)
    for (int n = 9; n >= 3; --n)
    {
        wire_packet[n] ^= wire_packet[n - 1] ^ kXorFilter[n % 32];
    }

    CPacketManager manager;
    assert(manager.AddData(wire_packet, sizeof(wire_packet)) == true);
    BYTE extracted[10] = { 0 };
    assert(manager.ExtractPacket(extracted) == true);
    assert(std::memcmp(extracted, plain_packet, sizeof(plain_packet)) == 0);

    // Applying XorData twice on the same range would not invert; verify invalid packet code fails
    BYTE invalid_packet[4] = { 0x99, 0x04, 0x00, 0x00 };
    assert(manager.AddData(invalid_packet, sizeof(invalid_packet)) == true);
    assert(manager.ExtractPacket(extracted) == false);

    std::cout << "PASS: TestStreamBufferAndXorExtraction\n";
}

void TestProtectReadMainFileAndSizeValidation()
{
    MAIN_FILE_INFO expected;
    std::memset(&expected, 0, sizeof(expected));
    std::snprintf(expected.CustomerName, sizeof(expected.CustomerName), "MuGlokTest");
    std::snprintf(expected.IpAddress, sizeof(expected.IpAddress), "127.0.0.1");
    expected.IpAddressPort = 44405;
    std::snprintf(expected.ClientVersion, sizeof(expected.ClientVersion), "1.04.05");
    std::snprintf(expected.ClientSerial, sizeof(expected.ClientSerial), "TbYehR2hFUPBKgZj");
    std::snprintf(expected.WindowName, sizeof(expected.WindowName), "MuGlok Client");
    expected.CharListS13 = 0;

    std::vector<BYTE> encoded(sizeof(MAIN_FILE_INFO));
    std::memcpy(encoded.data(), &expected, sizeof(MAIN_FILE_INFO));
    for (size_t i = 0; i < encoded.size(); ++i)
    {
        encoded[i] ^= kBuxCodeProtect[i % 3];
    }

    const std::string cfg_path = "/tmp/muglok_test_configs.xtm";
    const std::string bad_cfg_path = "/tmp/muglok_test_configs_bad.xtm";

    FILE* file = std::fopen(cfg_path.c_str(), "wb");
    assert(file != nullptr);
    assert(std::fwrite(encoded.data(), 1, encoded.size(), file) == encoded.size());
    std::fclose(file);

    FILE* bad_file = std::fopen(bad_cfg_path.c_str(), "wb");
    assert(bad_file != nullptr);
    assert(std::fwrite(encoded.data(), 1, 16, bad_file) == 16);
    std::fclose(bad_file);

    CProtect protect;
    assert(protect.ReadMainFile(cfg_path.c_str()) == true);
    assert(std::strcmp(protect.m_MainInfo.IpAddress, "127.0.0.1") == 0);
    assert(protect.m_MainInfo.IpAddressPort == 44405);
    assert(std::strcmp(protect.m_MainInfo.ClientVersion, "1.04.05") == 0);
    assert(std::strcmp(protect.m_MainInfo.ClientSerial, "TbYehR2hFUPBKgZj") == 0);
    assert(protect.m_ClientFileCRC != 0);

    assert(protect.ReadMainFile(bad_cfg_path.c_str()) == false);

    std::remove(cfg_path.c_str());
    std::remove(bad_cfg_path.c_str());
    std::cout << "PASS: TestProtectReadMainFileAndSizeValidation\n";
}

void TestLoginVersionSerialAndBuxConvertContract()
{
    // Matches WSclient.cpp:132-133 and wsclientinline.h:262-265
    const BYTE encoded_version[5] = { '1' + 1, '0' + 2, '4' + 3, '0' + 4, '5' + 5 };
    char decoded_version[6] = { 0 };
    for (int i = 0; i < 5; ++i)
    {
        decoded_version[i] = static_cast<char>(encoded_version[i] - (i + 1));
    }
    assert(std::strcmp(decoded_version, "10405") == 0);

    // BuxConvert 3-byte XOR is self-inverse on 10-byte account and 20-byte password fields
    BYTE account[10] = { 't', 'e', 's', 't', 'u', 's', 'e', 'r', 0, 0 };
    BYTE original[10];
    std::memcpy(original, account, sizeof(account));
    for (int i = 0; i < 10; ++i)
    {
        account[i] ^= kBuxCodeLogin[i % 3];
    }
    assert(std::memcmp(account, original, sizeof(account)) != 0);
    for (int i = 0; i < 10; ++i)
    {
        account[i] ^= kBuxCodeLogin[i % 3];
    }
    assert(std::memcmp(account, original, sizeof(account)) == 0);

    std::cout << "PASS: TestLoginVersionSerialAndBuxConvertContract\n";
}

void TestSimpleModulusEncryptSizeQueryAndRoundTrip()
{
    const std::string prefix = "/tmp/muglok_test_simplemodulus_case6";
    const SyntheticKeyFiles keys = CreateSyntheticKeyPair(prefix);

    char enc_path[256];
    char dec_path[256];
    std::snprintf(enc_path, sizeof(enc_path), "%s", keys.enc_path.c_str());
    std::snprintf(dec_path, sizeof(dec_path), "%s", keys.dec_path.c_str());

    CSimpleModulus crypto;
    assert(crypto.LoadEncryptionKey(enc_path) == TRUE);
    assert(crypto.LoadDecryptionKey(dec_path) == TRUE);

    BYTE plain[17];
    for (int i = 0; i < 17; ++i)
    {
        plain[i] = static_cast<BYTE>((i * 29 + 5) & 0xFF);
    }

    // Query required buffer size without output pointer (used by wsclientinline.h)
    const int query_size = crypto.Encrypt(nullptr, plain, sizeof(plain));
    assert(query_size == 33);

    BYTE encrypted[33] = { 0 };
    const int enc_size = crypto.Encrypt(encrypted, plain, sizeof(plain));
    assert(enc_size == 33);

    BYTE decrypted[24] = { 0 };
    const int dec_size = crypto.Decrypt(decrypted, encrypted, enc_size);
    assert(dec_size == 17);
    assert(std::memcmp(plain, decrypted, sizeof(plain)) == 0);

    // Tampered encrypted block (payload and checksum tail) must fail checksum (-1)
    BYTE tampered_payload[33];
    std::memcpy(tampered_payload, encrypted, sizeof(tampered_payload));
    tampered_payload[26] ^= 0x5A;
    assert(crypto.Decrypt(decrypted, tampered_payload, sizeof(tampered_payload)) == -1);

    BYTE tampered_tail[33];
    std::memcpy(tampered_tail, encrypted, sizeof(tampered_tail));
    tampered_tail[32] ^= 0xFF;
    assert(crypto.Decrypt(decrypted, tampered_tail, sizeof(tampered_tail)) == -1);

    std::remove(keys.enc_path.c_str());
    std::remove(keys.dec_path.c_str());
    std::cout << "PASS: TestSimpleModulusEncryptSizeQueryAndRoundTrip\n";
}

void TestSimpleModulusLoadSaveKeyAndBuffer()
{
    const DWORD buffer_keys[16] = {
        65537u, 65537u, 65537u, 65537u, // modulus
        3u, 3u, 3u, 3u,                 // encrypt key
        21846u, 21846u, 21846u, 21846u, // decrypt key
        0x1234u, 0x2345u, 0x3456u, 0x4567u
    };

    CSimpleModulus writer;
    assert(writer.LoadKeyFromBuffer(
        const_cast<BYTE*>(reinterpret_cast<const BYTE*>(buffer_keys)),
        TRUE, TRUE, TRUE, TRUE) == TRUE);

    char all_path[256] = "/tmp/muglok_test_simplemodulus_all.dat";
    assert(writer.SaveAllKey(all_path) == TRUE);

    CSimpleModulus reader;
    assert(reader.LoadAllKey(all_path) == TRUE);

    BYTE payload[11] = { 0x05, 0xF1, 0x01, 't', 'e', 's', 't', 1, 2, 3, 4 };
    BYTE encrypted[22] = { 0 };
    BYTE decrypted[16] = { 0 };
    const int enc_len = writer.Encrypt(encrypted, payload, sizeof(payload));
    assert(enc_len == 22);
    const int dec_len = reader.Decrypt(decrypted, encrypted, enc_len);
    assert(dec_len == sizeof(payload));
    assert(std::memcmp(payload, decrypted, sizeof(payload)) == 0);

    std::remove(all_path);
    std::cout << "PASS: TestSimpleModulusLoadSaveKeyAndBuffer\n";
}

void TestSimpleModulusCrossCompatibilityWithPacketManager()
{
    const std::string prefix = "/tmp/muglok_test_simplemodulus_cross";
    const SyntheticKeyFiles keys = CreateSyntheticKeyPair(prefix);

    char enc_path[256];
    char dec_path[256];
    std::snprintf(enc_path, sizeof(enc_path), "%s", keys.enc_path.c_str());
    std::snprintf(dec_path, sizeof(dec_path), "%s", keys.dec_path.c_str());

    CSimpleModulus simple;
    assert(simple.LoadEncryptionKey(enc_path) == TRUE);
    assert(simple.LoadDecryptionKey(dec_path) == TRUE);

    CPacketManager manager;
    assert(manager.LoadEncryptionKey(keys.enc_path.c_str()) == true);
    assert(manager.LoadDecryptionKey(keys.dec_path.c_str()) == true);

    // Use an exact 16-byte (2-block) buffer: upstream PacketManager::EncryptBlock reads 8 bytes even on partial blocks
    BYTE sample[16] = {
        0x01, 0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0x10, 0x20,
        0x30, 0x40, 0x50, 0x60, 0x70, 0x80, 0x90, 0xA0
    };
    BYTE enc_simple[22] = { 0 };
    BYTE enc_manager[22] = { 0 };
    BYTE out_a[16] = { 0 };
    BYTE out_b[16] = { 0 };

    assert(simple.Encrypt(enc_simple, sample, sizeof(sample)) == 22);
    assert(manager.Encrypt(enc_manager, sample, sizeof(sample)) == 22);
    assert(std::memcmp(enc_simple, enc_manager, 22) == 0);

    assert(manager.Decrypt(out_a, enc_simple, 22) == sizeof(sample));
    assert(simple.Decrypt(out_b, enc_manager, 22) == sizeof(sample));
    assert(std::memcmp(sample, out_a, sizeof(sample)) == 0);
    assert(std::memcmp(sample, out_b, sizeof(sample)) == 0);

    std::remove(keys.enc_path.c_str());
    std::remove(keys.dec_path.c_str());
    std::cout << "PASS: TestSimpleModulusCrossCompatibilityWithPacketManager\n";
}

void TestProtocolProfileSelectionAndDefaults()
{
    platform::SetActiveProtocolProfile(platform::ProtocolProfileId::RoxGaming52);
    assert(std::strcmp(platform::GetActiveProtocolProfile().name, "roxgaming52") == 0);
    assert(platform::GetActiveProtocolProfile().xor32_key[0] == 0xE7);
    assert(std::strcmp(platform::GetActiveProtocolProfile().default_client_version, "10405") == 0);
    assert(platform::GetActiveProtocolProfile().default_game_port == 55901);

    platform::ProtocolProfileId parsed = platform::ProtocolProfileId::RoxGaming52;
    assert(platform::TryParseProtocolProfileName("OpenMU_S6", &parsed) == true);
    assert(parsed == platform::ProtocolProfileId::OpenMuSeason6);
    assert(platform::TryParseProtocolProfileName("openmu", &parsed) == true);
    assert(parsed == platform::ProtocolProfileId::OpenMuSeason6);
    assert(platform::TryParseProtocolProfileName("unknown_profile", &parsed) == false);

    platform::SetActiveProtocolProfile(parsed);
    assert(std::strcmp(platform::GetActiveProtocolProfile().name, "openmu_s6") == 0);
    assert(platform::GetActiveProtocolProfile().xor32_key[0] == 0xAB);
    assert(std::strcmp(platform::GetActiveProtocolProfile().default_client_version, "10404") == 0);
    assert(std::strcmp(platform::GetActiveProtocolProfile().default_client_serial, "k1Pk2jcET48mxL3b") == 0);
    assert(platform::GetActiveProtocolProfile().default_game_port == 45901);

    platform::SetActiveProtocolProfile(platform::ProtocolProfileId::RoxGaming52);
    std::cout << "PASS: TestProtocolProfileSelectionAndDefaults\n";
}

void TestPacketManagerAndStreamEngineFollowActiveProfileXor32()
{
    // Switch active profile to OpenMuSeason6 and verify CStreamPacketEngine + CPacketManager match OpenMU Xor32Key
    platform::SetActiveProtocolProfile(platform::ProtocolProfileId::OpenMuSeason6);

    CStreamPacketEngine engine;
    engine.Init(0xC1, 0xF3);
    BYTE sub = 0x00;
    engine.AddData(&sub, 1, TRUE);
    engine.End();

    const BYTE* wire = static_cast<const BYTE*>(engine.GetBuffer());
    assert(engine.GetSize() == 4);
    // OpenMU DefaultKeys.Xor32Key[3] == 0xFE, wire[2] == 0xF3 -> wire[3] = 0x00 ^ 0xF3 ^ 0xFE = 0x0D
    assert(wire[3] == static_cast<BYTE>(0x00 ^ 0xF3 ^ 0xFE));

    CPacketManager manager;
    assert(manager.AddData(const_cast<BYTE*>(wire), engine.GetSize()) == true);
    BYTE extracted[8] = { 0 };
    assert(manager.ExtractPacket(extracted) == true);
    assert(extracted[0] == 0xC1 && extracted[1] == 0x04 && extracted[2] == 0xF3 && extracted[3] == 0x00);

    // Switch back to RoxGaming52 and verify 0xE7... key is used instead (Xor32Key[3] == 0x89)
    platform::SetActiveProtocolProfile(platform::ProtocolProfileId::RoxGaming52);
    CStreamPacketEngine legacy_engine;
    legacy_engine.Init(0xC1, 0xF3);
    legacy_engine.AddData(&sub, 1, TRUE);
    legacy_engine.End();
    const BYTE* legacy_wire = static_cast<const BYTE*>(legacy_engine.GetBuffer());
    assert(legacy_wire[3] == static_cast<BYTE>(0x00 ^ 0xF3 ^ 0x89));

    std::cout << "PASS: TestPacketManagerAndStreamEngineFollowActiveProfileXor32\n";
}
} // namespace

int main()
{
    TestLoadKeysValidation();
    TestEncryptDecryptRoundTripAndTamperRejection();
    TestStreamBufferAndXorExtraction();
    TestProtectReadMainFileAndSizeValidation();
    TestLoginVersionSerialAndBuxConvertContract();
    TestSimpleModulusEncryptSizeQueryAndRoundTrip();
    TestSimpleModulusLoadSaveKeyAndBuffer();
    TestSimpleModulusCrossCompatibilityWithPacketManager();
    TestProtocolProfileSelectionAndDefaults();
    TestPacketManagerAndStreamEngineFollowActiveProfileXor32();
    std::cout << "Total: 10, Passed: 10, Failed: 0\n";
    return 0;
}
