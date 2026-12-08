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
const BYTE kBuxCode[3] = { 0xFC, 0xCF, 0xAB };
// OpenMU Season 6 standard Webzen Xor32Key (DefaultKeys.cs:26-32).
// Note: RoxGaming 5.2 client currently uses a custom Xor32Key (0xE7, 0x6D, ...).
const BYTE kXorFilter[32] = {
    0xAB, 0x11, 0xCD, 0xFE, 0x18, 0x23, 0xC5, 0xA3,
    0xCA, 0x33, 0xC1, 0xCC, 0x66, 0x67, 0x21, 0xF3,
    0x32, 0x12, 0x15, 0x35, 0x29, 0xFF, 0xFE, 0x1D,
    0x44, 0xEF, 0xCD, 0x41, 0x26, 0x3C, 0x4E, 0x4D
};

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

void ApplyXor32ClientToServer(std::vector<BYTE>* packet)
{
    const size_t header_size = ((*packet)[0] == 0xC1 || (*packet)[0] == 0xC3) ? 2u : 3u;
    for (size_t i = header_size + 1; i < packet->size(); ++i)
    {
        (*packet)[i] ^= ((*packet)[i - 1] ^ kXorFilter[i % 32]);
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
    const char* host = "127.0.0.1";
    const uint16_t connect_port = 44405;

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

    // 3. Configure CSimpleModulus with OpenMU Season 6 DefaultClientKey
    // Enc keys: Modulus={128079,164742,70235,106898}, Enc={23489,11911,19816,13647}, Xor={48413,46165,15171,37433}
    const DWORD c2s_buf[12] = {
        128079u, 164742u, 70235u, 106898u,
        23489u,  11911u,  19816u, 13647u,
        48413u,  46165u,  15171u, 37433u
    };
    CSimpleModulus simple_cs;
    assert(simple_cs.LoadKeyFromBuffer(
        const_cast<BYTE*>(reinterpret_cast<const BYTE*>(c2s_buf)),
        TRUE, TRUE, FALSE, TRUE) == TRUE);

    // Build LoginLongPassword (59 bytes plain -> XOR32 -> prepend counter -> CSimpleModulus 0xC3)
    std::vector<BYTE> login(59, 0);
    login[0] = 0xC1;
    login[1] = static_cast<BYTE>(login.size());
    login[2] = 0xF1;
    login[3] = 0x01;
    const char* account = "test0";
    const char* password = "test0";
    std::memcpy(&login[4], account, std::strlen(account));
    std::memcpy(&login[14], password, std::strlen(password));
    for (int i = 0; i < 10; ++i) login[4 + i] ^= kBuxCode[i % 3];
    for (int i = 0; i < 20; ++i) login[14 + i] ^= kBuxCode[i % 3];
    // TickCount [34..37] = 1000
    login[37] = 0xE8;
    login[36] = 0x03;
    // OpenMU Season 6 Version="10404", Serial="k1Pk2jcET48mxL3b"
    std::memcpy(&login[38], "10404", 5);
    std::memcpy(&login[43], "k1Pk2jcET48mxL3b", 16);

    ApplyXor32ClientToServer(&login);

    // Prepare SimpleModulus plaintext: [counter=0][0xF1][0x01][...]
    std::vector<BYTE> sm_plain(login.begin() + 1, login.end());
    sm_plain[0] = 0x00; // packet serial counter
    const int enc_len = simple_cs.Encrypt(nullptr, sm_plain.data(), static_cast<int>(sm_plain.size()));
    assert(enc_len > 0 && enc_len + 2 < 256);

    std::vector<BYTE> c3_login(static_cast<size_t>(enc_len + 2), 0);
    c3_login[0] = 0xC3;
    c3_login[1] = static_cast<BYTE>(c3_login.size());
    assert(simple_cs.Encrypt(c3_login.data() + 2, sm_plain.data(), static_cast<int>(sm_plain.size())) == enc_len);

    assert(SendAll(gs_fd, c3_login.data(), c3_login.size()));

    // Expect LoginResponse: C1 05 F1 01 01 (Okay)
    bool login_ok = false;
    for (int tries = 0; tries < 5; ++tries)
    {
        assert(RecvMuPacket(gs_fd, &pkt));
        DumpHex("GS Packet", pkt);
        if (pkt.size() >= 5 && pkt[0] == 0xC1 && pkt[2] == 0xF1 && pkt[3] == 0x01)
        {
            assert(pkt[4] == 0x01); // LoginResult.Okay
            login_ok = true;
            break;
        }
    }
    assert(login_ok);
    std::cout << "PASS: OpenMU accepted CSimpleModulus 0xC3 LoginLongPassword (result=Okay)\n";

    // 4. Request CharacterList (C1 04 F3 00 + XOR32)
    std::vector<BYTE> char_req = { 0xC1, 0x04, 0xF3, 0x00 };
    ApplyXor32ClientToServer(&char_req);
    assert(SendAll(gs_fd, char_req.data(), char_req.size()));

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
            got_char_list = true;
            break;
        }
    }
    assert(got_char_list);
    ::close(gs_fd);

    std::cout << "E2E_OPENMU_PROBE: ALL PASSED\n";
    return 0;
}
