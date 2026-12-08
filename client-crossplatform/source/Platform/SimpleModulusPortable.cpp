// Portable CSimpleModulus implementation for non-Windows targets (Android NDK & Linux tests).
// Windows builds continue linking the upstream prebuilt SimpleModulus.lib.

#if !defined(_WIN32)

#if defined(__ANDROID__)
#include "stdafx.h"
#endif

#include <cstdint>
#include <cstdio>
#include <cstring>

#if !defined(__ANDROID__)
#ifndef BYTE
typedef uint8_t BYTE;
#endif
#ifndef WORD
typedef uint16_t WORD;
#endif
#ifndef DWORD
typedef uint32_t DWORD;
#endif
#ifndef BOOL
typedef int BOOL;
#endif
#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif
#endif

#include "SimpleModulus.h"

namespace
{
	void ReadChunkWithXor(const DWORD src[SIZE_ENCRYPTION_KEY], DWORD dst[SIZE_ENCRYPTION_KEY], const DWORD xor_mask[SIZE_ENCRYPTION_KEY])
	{
		for (int i = 0; i < SIZE_ENCRYPTION_KEY; ++i)
		{
			dst[i] = src[i] ^ xor_mask[i];
		}
	}

	void WriteChunkWithXor(const DWORD src[SIZE_ENCRYPTION_KEY], DWORD dst[SIZE_ENCRYPTION_KEY], const DWORD xor_mask[SIZE_ENCRYPTION_KEY])
	{
		for (int i = 0; i < SIZE_ENCRYPTION_KEY; ++i)
		{
			dst[i] = src[i] ^ xor_mask[i];
		}
	}
}

DWORD CSimpleModulus::s_dwSaveLoadXOR[SIZE_ENCRYPTION_KEY] = {
	0x3F08A79Bu,
	0xE25CC287u,
	0x93D27AB9u,
	0x20DEA7BFu
};

CSimpleModulus::CSimpleModulus()
{
	Init();
}

CSimpleModulus::~CSimpleModulus()
{
}

void CSimpleModulus::Init(void)
{
	std::memset(m_dwModulus, 0, sizeof(m_dwModulus));
	std::memset(m_dwEncryptionKey, 0, sizeof(m_dwEncryptionKey));
	std::memset(m_dwDecryptionKey, 0, sizeof(m_dwDecryptionKey));
	std::memset(m_dwXORKey, 0, sizeof(m_dwXORKey));
}

int CSimpleModulus::Encrypt(void* lpTarget, void* lpSource, int iSize)
{
	if (lpSource == nullptr || iSize <= 0)
	{
		return 0;
	}

	const int block_count = (iSize + SIZE_ENCRYPTION_BLOCK - 1) / SIZE_ENCRYPTION_BLOCK;
	const int out_size = block_count * SIZE_ENCRYPTED_BLOCK;

	if (lpTarget != nullptr)
	{
		const BYTE* src = static_cast<const BYTE*>(lpSource);
		BYTE* dst = static_cast<BYTE*>(lpTarget);
		int remaining = iSize;

		for (int offset = 0; offset < iSize; offset += SIZE_ENCRYPTION_BLOCK, remaining -= SIZE_ENCRYPTION_BLOCK, dst += SIZE_ENCRYPTED_BLOCK)
		{
			const int chunk_size = (remaining >= SIZE_ENCRYPTION_BLOCK) ? SIZE_ENCRYPTION_BLOCK : remaining;
			EncryptBlock(dst, const_cast<BYTE*>(src + offset), chunk_size);
		}
	}

	return out_size;
}

int CSimpleModulus::Decrypt(void* lpTarget, void* lpSource, int iSize)
{
	if (lpSource == nullptr || iSize <= 0 || (iSize % SIZE_ENCRYPTED_BLOCK) != 0)
	{
		return (iSize <= 0) ? 0 : -1;
	}

	if (lpTarget == nullptr)
	{
		return (iSize / SIZE_ENCRYPTED_BLOCK) * SIZE_ENCRYPTION_BLOCK;
	}

	const BYTE* src = static_cast<const BYTE*>(lpSource);
	BYTE* dst = static_cast<BYTE*>(lpTarget);
	int total_decrypted = 0;

	for (int offset = 0; offset < iSize; offset += SIZE_ENCRYPTED_BLOCK, dst += SIZE_ENCRYPTION_BLOCK)
	{
		const int block_len = DecryptBlock(dst, const_cast<BYTE*>(src + offset));
		if (block_len < 0)
		{
			return -1;
		}
		total_decrypted += block_len;
	}

	return total_decrypted;
}

void CSimpleModulus::EncryptBlock(void* lpTarget, void* lpSource, int nSize)
{
	if (lpTarget == nullptr || lpSource == nullptr)
	{
		return;
	}

	const int clamped_size = (nSize < 0) ? 0 : ((nSize > SIZE_ENCRYPTION_BLOCK) ? SIZE_ENCRYPTION_BLOCK : nSize);
	BYTE plain_block[SIZE_ENCRYPTION_BLOCK] = { 0 };
	if (clamped_size > 0)
	{
		std::memcpy(plain_block, lpSource, static_cast<size_t>(clamped_size));
	}

	DWORD enc_buffer[SIZE_ENCRYPTION_KEY] = { 0 };
	DWORD enc_value = 0;
	BYTE* dst = static_cast<BYTE*>(lpTarget);
	std::memset(dst, 0, SIZE_ENCRYPTED_BLOCK);

	for (int i = 0; i < SIZE_ENCRYPTION_KEY; ++i)
	{
		WORD plain_word = 0;
		std::memcpy(&plain_word, &plain_block[i * 2], sizeof(plain_word));
		const DWORD modulus = m_dwModulus[i];
		if (modulus == 0)
		{
			return;
		}
		enc_buffer[i] = (((m_dwXORKey[i] ^ plain_word) ^ enc_value) * m_dwEncryptionKey[i]) % modulus;
		enc_value = static_cast<WORD>(enc_buffer[i]);
	}

	for (int i = 0; i < SIZE_ENCRYPTION_KEY - 1; ++i)
	{
		enc_buffer[i] = (enc_buffer[i] ^ m_dwXORKey[i]) ^ static_cast<WORD>(enc_buffer[i + 1]);
	}

	int bit_pos = 0;
	for (int i = 0; i < SIZE_ENCRYPTION_KEY; ++i)
	{
		bit_pos = AddBits(dst, bit_pos, &enc_buffer[i], 0, 16);
		bit_pos = AddBits(dst, bit_pos, &enc_buffer[i], 22, 2);
	}

	BYTE checksum = 0xF8;
	for (int i = 0; i < SIZE_ENCRYPTION_BLOCK; ++i)
	{
		checksum ^= plain_block[i];
	}

	BYTE tail[2];
	tail[0] = static_cast<BYTE>((checksum ^ static_cast<BYTE>(clamped_size)) ^ 0x3D);
	tail[1] = checksum;

	AddBits(dst, bit_pos, tail, 0, 16);
}

int CSimpleModulus::DecryptBlock(void* lpTarget, void* lpSource)
{
	if (lpTarget == nullptr || lpSource == nullptr)
	{
		return -1;
	}

	DWORD dec_buffer[SIZE_ENCRYPTION_KEY] = { 0 };
	const BYTE* src = static_cast<const BYTE*>(lpSource);
	BYTE* dst = static_cast<BYTE*>(lpTarget);
	std::memset(dst, 0, SIZE_ENCRYPTION_BLOCK);

	int bit_pos = 0;
	for (int i = 0; i < SIZE_ENCRYPTION_KEY; ++i)
	{
		AddBits(&dec_buffer[i], 0, const_cast<BYTE*>(src), bit_pos, 16);
		bit_pos += 16;
		AddBits(&dec_buffer[i], 22, const_cast<BYTE*>(src), bit_pos, 2);
		bit_pos += 2;
	}

	for (int i = SIZE_ENCRYPTION_KEY - 2; i >= 0; --i)
	{
		dec_buffer[i] = (dec_buffer[i] ^ m_dwXORKey[i]) ^ static_cast<WORD>(dec_buffer[i + 1]);
	}

	DWORD value = 0;
	for (int i = 0; i < SIZE_ENCRYPTION_KEY; ++i)
	{
		const DWORD modulus = m_dwModulus[i];
		if (modulus == 0)
		{
			return -1;
		}
		const WORD plain_word = static_cast<WORD>((((m_dwDecryptionKey[i] * dec_buffer[i]) % modulus) ^ m_dwXORKey[i]) ^ value);
		std::memcpy(&dst[i * 2], &plain_word, sizeof(plain_word));
		value = static_cast<WORD>(dec_buffer[i]);
	}

	BYTE tail[4] = { 0 };
	AddBits(tail, 0, const_cast<BYTE*>(src), bit_pos, 16);
	tail[0] = static_cast<BYTE>((tail[0] ^ tail[1]) ^ 0x3D);

	BYTE checksum = 0xF8;
	for (int i = 0; i < SIZE_ENCRYPTION_BLOCK; ++i)
	{
		checksum ^= dst[i];
	}

	if (checksum != tail[1])
	{
		return -1;
	}

	if (tail[0] > SIZE_ENCRYPTION_BLOCK)
	{
		return -1;
	}

	return tail[0];
}

int CSimpleModulus::AddBits(void* lpBuffer, int nNumBufferBits, void* lpBits, int nInitialBit, int nNumBits)
{
	if (lpBuffer == nullptr || lpBits == nullptr || nNumBits <= 0)
	{
		return nNumBufferBits;
	}

	const int source_bit_end = nInitialBit + nNumBits;
	const int byte_span = GetByteOfBit(source_bit_end - 1) + (1 - GetByteOfBit(nInitialBit));
	BYTE temp[32] = { 0 };
	if (byte_span <= 0 || byte_span + 1 > static_cast<int>(sizeof(temp)))
	{
		return nNumBufferBits;
	}

	const BYTE* src = static_cast<const BYTE*>(lpBits);
	std::memcpy(temp, src + GetByteOfBit(nInitialBit), static_cast<size_t>(byte_span));

	if ((source_bit_end % 8) != 0)
	{
		temp[byte_span - 1] &= static_cast<BYTE>(0xFFu << (8 - (source_bit_end % 8)));
	}

	const int shift_left = nInitialBit % 8;
	const int shift_right = nNumBufferBits % 8;

	Shift(temp, byte_span, -shift_left);
	Shift(temp, byte_span + 1, shift_right);

	const int copy_bytes = ((shift_right <= shift_left) ? 0 : 1) + byte_span;
	BYTE* dst = static_cast<BYTE*>(lpBuffer) + GetByteOfBit(nNumBufferBits);
	for (int i = 0; i < copy_bytes; ++i)
	{
		dst[i] |= temp[i];
	}

	return nNumBufferBits + nNumBits;
}

void CSimpleModulus::Shift(void* lpBuffer, int nByte, int nShift)
{
	if (lpBuffer == nullptr || nByte <= 0 || nShift == 0)
	{
		return;
	}

	BYTE* buf = static_cast<BYTE*>(lpBuffer);
	if (nShift > 0)
	{
		for (int i = nByte - 1; i > 0; --i)
		{
			buf[i] = static_cast<BYTE>((buf[i - 1] << (8 - nShift)) | (buf[i] >> nShift));
		}
		buf[0] >>= nShift;
	}
	else
	{
		const int left = -nShift;
		for (int i = 0; i < nByte - 1; ++i)
		{
			buf[i] = static_cast<BYTE>((buf[i + 1] >> (8 - left)) | (buf[i] << left));
		}
		buf[nByte - 1] <<= left;
	}
}

int CSimpleModulus::GetByteOfBit(int nBit)
{
	return nBit >> 3;
}

BOOL CSimpleModulus::SaveAllKey(char* lpszFileName)
{
	return SaveKey(lpszFileName, CHUNKID_ALLKEY, TRUE, TRUE, TRUE, TRUE);
}

BOOL CSimpleModulus::LoadAllKey(char* lpszFileName)
{
	return LoadKey(lpszFileName, CHUNKID_ALLKEY, TRUE, TRUE, TRUE, TRUE);
}

BOOL CSimpleModulus::SaveEncryptionKey(char* lpszFileName)
{
	return SaveKey(lpszFileName, CHUNKID_ONEKEY, TRUE, TRUE, FALSE, TRUE);
}

BOOL CSimpleModulus::LoadEncryptionKey(char* lpszFileName)
{
	return LoadKey(lpszFileName, CHUNKID_ONEKEY, TRUE, TRUE, FALSE, TRUE);
}

BOOL CSimpleModulus::SaveDecryptionKey(char* lpszFileName)
{
	return SaveKey(lpszFileName, CHUNKID_ONEKEY, TRUE, FALSE, TRUE, TRUE);
}

BOOL CSimpleModulus::LoadDecryptionKey(char* lpszFileName)
{
	return LoadKey(lpszFileName, CHUNKID_ONEKEY, TRUE, FALSE, TRUE, TRUE);
}

BOOL CSimpleModulus::SaveKey(char* lpszFileName, unsigned short sID, BOOL bMod, BOOL bEnc, BOOL bDec, BOOL bXOR)
{
	if (lpszFileName == nullptr)
	{
		return FALSE;
	}

	const int chunk_count = (bMod ? 1 : 0) + (bEnc ? 1 : 0) + (bDec ? 1 : 0) + (bXOR ? 1 : 0);
	ChunkHeader header;
	header.m_sID = sID;
	header.m_iSize = static_cast<unsigned int>(sizeof(ChunkHeader) + chunk_count * sizeof(DWORD) * SIZE_ENCRYPTION_KEY);

	FILE* file = std::fopen(lpszFileName, "wb");
	if (file == nullptr)
	{
		return FALSE;
	}

	if (std::fwrite(&header, 1, sizeof(header), file) != sizeof(header))
	{
		std::fclose(file);
		return FALSE;
	}

	DWORD encoded[SIZE_ENCRYPTION_KEY];
	auto write_section = [&](BOOL enabled, const DWORD values[SIZE_ENCRYPTION_KEY]) -> bool
	{
		if (!enabled)
		{
			return true;
		}
		WriteChunkWithXor(values, encoded, s_dwSaveLoadXOR);
		return std::fwrite(encoded, 1, sizeof(encoded), file) == sizeof(encoded);
	};

	const bool ok = write_section(bMod, m_dwModulus) &&
	                write_section(bEnc, m_dwEncryptionKey) &&
	                write_section(bDec, m_dwDecryptionKey) &&
	                write_section(bXOR, m_dwXORKey);

	std::fclose(file);
	return ok ? TRUE : FALSE;
}

BOOL CSimpleModulus::LoadKey(char* lpszFileName, unsigned short sID, BOOL bMod, BOOL bEnc, BOOL bDec, BOOL bXOR)
{
	if (lpszFileName == nullptr)
	{
		return FALSE;
	}

	FILE* file = std::fopen(lpszFileName, "rb");
	if (file == nullptr)
	{
		return FALSE;
	}

	ChunkHeader header;
	if (std::fread(&header, 1, sizeof(header), file) != sizeof(header))
	{
		std::fclose(file);
		return FALSE;
	}

	const int chunk_count = (bMod ? 1 : 0) + (bEnc ? 1 : 0) + (bDec ? 1 : 0) + (bXOR ? 1 : 0);
	const unsigned int expected_size = static_cast<unsigned int>(sizeof(ChunkHeader) + chunk_count * sizeof(DWORD) * SIZE_ENCRYPTION_KEY);
	if (header.m_sID != sID || header.m_iSize != expected_size)
	{
		std::fclose(file);
		return FALSE;
	}

	DWORD encoded[SIZE_ENCRYPTION_KEY];
	auto read_section = [&](BOOL enabled, DWORD values[SIZE_ENCRYPTION_KEY]) -> bool
	{
		if (!enabled)
		{
			return true;
		}
		if (std::fread(encoded, 1, sizeof(encoded), file) != sizeof(encoded))
		{
			return false;
		}
		ReadChunkWithXor(encoded, values, s_dwSaveLoadXOR);
		return true;
	};

	const bool ok = read_section(bMod, m_dwModulus) &&
	                read_section(bEnc, m_dwEncryptionKey) &&
	                read_section(bDec, m_dwDecryptionKey) &&
	                read_section(bXOR, m_dwXORKey);

	std::fclose(file);
	return ok ? TRUE : FALSE;
}

BOOL CSimpleModulus::LoadKeyFromBuffer(BYTE* pbyBuffer, BOOL bMod, BOOL bEnc, BOOL bDec, BOOL bXOR)
{
	if (pbyBuffer == nullptr)
	{
		return FALSE;
	}

	size_t offset = 0;
	const size_t section_bytes = sizeof(DWORD) * SIZE_ENCRYPTION_KEY;

	if (bMod)
	{
		std::memcpy(m_dwModulus, pbyBuffer + offset, section_bytes);
		offset += section_bytes;
	}
	if (bEnc)
	{
		std::memcpy(m_dwEncryptionKey, pbyBuffer + offset, section_bytes);
		offset += section_bytes;
	}
	if (bDec)
	{
		std::memcpy(m_dwDecryptionKey, pbyBuffer + offset, section_bytes);
		offset += section_bytes;
	}
	if (bXOR)
	{
		std::memcpy(m_dwXORKey, pbyBuffer + offset, section_bytes);
	}

	return TRUE;
}

#endif // !defined(_WIN32)
