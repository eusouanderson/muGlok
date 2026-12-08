// Opt-in End-to-End (E2E) TCP protocol probe against a local OpenMU (-demo) server.
// NOT part of offline unit tests or production binaries.
// Requires local OpenMU listening on 127.0.0.1:44405 (ConnectServer).

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>

#include "PacketManager.h"
#include "Platform/ProtocolProfile.h"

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

namespace
{
int ConnectTcp(const char* host, uint16_t port)
{
    const int fd = ::socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0)
    {
        std::perror("socket");
        return -1;
    }

    struct timeval tv;
    tv.tv_sec = 5;
    tv.tv_usec = 0;
    ::setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    ::setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));

    sockaddr_in addr;
    std::memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    if (::inet_pton(AF_INET, host, &addr.sin_addr) != 1)
    {
        ::close(fd);
        return -1;
    }

    if (::connect(fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0)
    {
        std::perror("connect");
        ::close(fd);
        return -1;
    }

    return fd;
}

bool SendAll(int fd, const BYTE* data, size_t len)
{
    size_t sent = 0;
    while (sent < len)
    {
        const ssize_t n = ::send(fd, data + sent, len - sent, 0);
        if (n <= 0)
        {
            return false;
        }
        sent += static_cast<size_t>(n);
    }
    return true;
}

bool RecvExact(int fd, BYTE* buf, size_t len)
{
    size_t got = 0;
    while (got < len)
    {
        const ssize_t n = ::recv(fd, buf + got, len - got, 0);
        if (n <= 0)
        {
            return false;
        }
        got += static_cast<size_t>(n);
    }
    return true;
}

bool RecvMuPacket(int fd, std::vector<BYTE>* out)
{
    BYTE head[3] = { 0 };
    if (!RecvExact(fd, head, 2))
    {
        return false;
    }

    size_t total_len = 0;
    size_t already = 2;
    if (head[0] == 0xC1 || head[0] == 0xC3)
    {
        total_len = head[1];
    }
    else if (head[0] == 0xC2 || head[0] == 0xC4)
    {
        if (!RecvExact(fd, &head[2], 1))
        {
            return false;
        }
        already = 3;
        total_len = (static_cast<size_t>(head[1]) << 8) | head[2];
    }
    else
    {
        return false;
    }

    if (total_len < already || total_len > 8192)
    {
        return false;
    }

    out->assign(total_len, 0);
    std::memcpy(out->data(), head, already);
    if (total_len > already && !RecvExact(fd, out->data() + already, total_len - already))
    {
        return false;
    }
    return true;
}

void ApplyActiveXor32ClientToServer(std::vector<BYTE>* packet)
{
    const unsigned char* xor_key = platform::GetActiveProtocolProfile().xor32_key;
    const size_t header_size = ((*packet)[0] == 0xC1 || (*packet)[0] == 0xC3) ? 2u : 3u;
    for (size_t i = header_size + 1; i < packet->size(); ++i)
    {
        (*packet)[i] ^= ((*packet)[i - 1] ^ xor_key[i % 32]);
    }
}

void DumpHex(const char* label, const std::vector<BYTE>& data)
{
    std::cout << label << " (" << data.size() << "B):";
    for (size_t i = 0; i < data.size() && i < 64; ++i)
    {
        std::printf(" %02X", data[i]);
    }
    if (data.size() > 64)
    {
        std::cout << " ...";
    }
    std::cout << "\n";
}
} // namespace

int main()
{
    platform::SetActiveProtocolProfile(platform::ProtocolProfileId::OpenMuSeason6);
    const platform::ProtocolProfileConfig& profile = platform::GetActiveProtocolProfile();

    const char* host = "127.0.0.1";
    const uint16_t connect_port = profile.default_connect_port;

    // 1. ConnectServer handshake + server list + server selection
    const int cs_fd = ConnectTcp(host, connect_port);
    assert(cs_fd >= 0);

    std::vector<BYTE> pkt;
    assert(RecvMuPacket(cs_fd, &pkt));
    DumpHex("CS Hello", pkt);
    assert(pkt.size() == 4 && pkt[0] == 0xC1 && pkt[2] == 0x00 && pkt[3] == 0x01);

    const BYTE req_list[4] = { 0xC1, 0x04, 0xF4, 0x06 };
    assert(SendAll(cs_fd, req_list, sizeof(req_list)));

    assert(RecvMuPacket(cs_fd, &pkt));
    DumpHex("CS ServerList", pkt);
    assert(pkt[0] == 0xC2 && pkt[3] == 0xF4 && pkt[4] == 0x06);
    const uint16_t server_count = (static_cast<uint16_t>(pkt[5]) << 8) | pkt[6];
    assert(server_count >= 1);
    const uint16_t first_server_id = static_cast<uint16_t>(pkt[7]) | (static_cast<uint16_t>(pkt[8]) << 8);
    std::cout << "ConnectServer reported " << server_count << " server(s), first ID=" << first_server_id << "\n";

    const BYTE req_info[6] = {
        0xC1, 0x06, 0xF4, 0x03,
        static_cast<BYTE>(first_server_id & 0xFF),
        static_cast<BYTE>((first_server_id >> 8) & 0xFF)
    };
    assert(SendAll(cs_fd, req_info, sizeof(req_info)));

    assert(RecvMuPacket(cs_fd, &pkt));
    DumpHex("CS ServerInfo", pkt);
    assert(pkt.size() == 22 && pkt[0] == 0xC1 && pkt[2] == 0xF4 && pkt[3] == 0x03);
    char gs_host[17] = { 0 };
    std::memcpy(gs_host, &pkt[4], 16);
    const uint16_t gs_port = static_cast<uint16_t>(pkt[20]) | (static_cast<uint16_t>(pkt[21]) << 8);
    std::cout << "ConnectServer resolved GameServer endpoint: " << gs_host << ":" << gs_port << "\n";
    ::close(cs_fd);

    // 2. GameServer connect + Welcome (0xF1 0x00)
    const int gs_fd = ConnectTcp(gs_host, gs_port);
    assert(gs_fd >= 0);

    assert(RecvMuPacket(gs_fd, &pkt));
    DumpHex("GS Welcome", pkt);
    assert(pkt.size() >= 12 && pkt[0] == 0xC1 && pkt[2] == 0xF1 && pkt[3] == 0x00 && pkt[4] == 0x01);

    // 3. Configure bidirectional CSimpleModulus (C->S encrypt + S->C decrypt) from ProtocolProfile
    DWORD c2s_buf[12] = { 0 };
    DWORD s2c_buf[12] = { 0 };
    for (int i = 0; i < 4; ++i)
    {
        c2s_buf[i] = profile.c2s_modulus[i];
        c2s_buf[4 + i] = profile.c2s_encrypt_key[i];
        c2s_buf[8 + i] = profile.c2s_xor_key[i];

        s2c_buf[i] = profile.s2c_modulus[i];
        s2c_buf[4 + i] = profile.s2c_decrypt_key[i];
        s2c_buf[8 + i] = profile.s2c_xor_key[i];
    }

    CSimpleModulus simple_cs;
    assert(simple_cs.LoadKeyFromBuffer(
        reinterpret_cast<BYTE*>(c2s_buf), TRUE, TRUE, FALSE, TRUE) == TRUE);

    CSimpleModulus simple_sc;
    assert(simple_sc.LoadKeyFromBuffer(
        reinterpret_cast<BYTE*>(s2c_buf), TRUE, FALSE, TRUE, TRUE) == TRUE);

    // 4. Build LoginLongPassword (59 bytes plain -> XOR32 -> prepend counter -> CSimpleModulus 0xC3)
    std::vector<BYTE> login(59, 0);
    login[0] = 0xC1;
    login[1] = static_cast<BYTE>(login.size());
    login[2] = 0xF1;
    login[3] = 0x01;
    const char* account = "test0";
    const char* password = "test0";
    std::memcpy(&login[4], account, std::strlen(account));
    std::memcpy(&login[14], password, std::strlen(password));
    for (int i = 0; i < 10; ++i) login[4 + i] ^= profile.bux_key[i % 3];
    for (int i = 0; i < 20; ++i) login[14 + i] ^= profile.bux_key[i % 3];
    login[37] = 0xE8;
    login[36] = 0x03;
    std::memcpy(&login[38], profile.default_client_version, 5);
    std::memcpy(&login[43], profile.default_client_serial, 16);

    ApplyActiveXor32ClientToServer(&login);

    std::vector<BYTE> sm_plain(login.begin() + 1, login.end());
    sm_plain[0] = 0x00;
    const int enc_len = simple_cs.Encrypt(nullptr, sm_plain.data(), static_cast<int>(sm_plain.size()));
    assert(enc_len > 0 && enc_len + 2 < 256);

    std::vector<BYTE> c3_login(static_cast<size_t>(enc_len + 2), 0);
    c3_login[0] = 0xC3;
    c3_login[1] = static_cast<BYTE>(c3_login.size());
    assert(simple_cs.Encrypt(c3_login.data() + 2, sm_plain.data(), static_cast<int>(sm_plain.size())) == enc_len);

    assert(SendAll(gs_fd, c3_login.data(), c3_login.size()));

    bool login_ok = false;
    for (int tries = 0; tries < 5; ++tries)
    {
        assert(RecvMuPacket(gs_fd, &pkt));
        DumpHex("GS Packet", pkt);
        if (pkt.size() >= 5 && pkt[0] == 0xC1 && pkt[2] == 0xF1 && pkt[3] == 0x01)
        {
            assert(pkt[4] == 0x01);
            login_ok = true;
            break;
        }
    }
    assert(login_ok);
    std::cout << "PASS: OpenMU accepted CSimpleModulus 0xC3 LoginLongPassword (result=Okay)\n";

    // 5. Request CharacterList (C1 04 F3 00 + XOR32) and extract 1st character name
    std::vector<BYTE> char_req = { 0xC1, 0x04, 0xF3, 0x00 };
    ApplyActiveXor32ClientToServer(&char_req);
    assert(SendAll(gs_fd, char_req.data(), char_req.size()));

    char selected_char[11] = { 0 };
    bool got_char_list = false;
    for (int tries = 0; tries < 5; ++tries)
    {
        assert(RecvMuPacket(gs_fd, &pkt));
        DumpHex("GS Packet", pkt);
        if (pkt.size() >= 8 && pkt[0] == 0xC1 && pkt[2] == 0xF3 && pkt[3] == 0x00)
        {
            const BYTE char_count = pkt[6];
            const size_t expected_len = 8u + static_cast<size_t>(char_count) * 34u;
            std::cout << "CharacterList count=" << static_cast<int>(char_count)
                      << " len=" << pkt.size() << " expected(8+n*34)=" << expected_len << "\n";
            assert(char_count >= 1);
            assert(pkt.size() == expected_len);
            std::memcpy(selected_char, &pkt[9], 10);
            got_char_list = true;
            break;
        }
    }
    assert(got_char_list);
    assert(selected_char[0] != '\0');
    std::cout << "Selecting character: " << selected_char << "\n";

    // 6. Send SelectCharacter (C1 0E F3 03 <Name 10B> + XOR32) and decrypt 0xC3 CharacterInformation
    std::vector<BYTE> select_req(14, 0);
    select_req[0] = 0xC1;
    select_req[1] = 14;
    select_req[2] = 0xF3;
    select_req[3] = 0x03;
    std::memcpy(&select_req[4], selected_char, std::min<size_t>(std::strlen(selected_char), 10));
    ApplyActiveXor32ClientToServer(&select_req);
    assert(SendAll(gs_fd, select_req.data(), select_req.size()));

    bool got_char_info = false;
    for (int tries = 0; tries < 10; ++tries)
    {
        assert(RecvMuPacket(gs_fd, &pkt));
        if (pkt[0] == 0xC3 && pkt.size() > 2)
        {
            std::vector<BYTE> dec(pkt.size(), 0);
            const int dec_len = simple_sc.Decrypt(dec.data(), pkt.data() + 2, static_cast<int>(pkt.size() - 2));
            assert(dec_len > 0);
            dec.resize(static_cast<size_t>(dec_len));
            DumpHex("GS Decrypted 0xC3", dec);
            // dec[0] is counter, dec[1] is HeadCode, dec[2] is SubCode
            if (dec.size() >= 7 && dec[1] == 0xF3 && dec[2] == 0x03)
            {
                const unsigned int pos_x = dec[3];
                const unsigned int pos_y = dec[4];
                const unsigned int map_id = dec[5];
                const unsigned int dir = dec[6];
                std::cout << "PASS: Entered game world! MapId=" << map_id
                          << " X=" << pos_x << " Y=" << pos_y << " Dir=" << dir << "\n";
                assert(dec_len == 71);
                got_char_info = true;
                break;
            }
        }
        else
        {
            DumpHex("GS Packet", pkt);
        }
    }
    assert(got_char_info);
    ::close(gs_fd);

    std::cout << "E2E_OPENMU_PROBE: ALL PASSED\n";
    return 0;
}
