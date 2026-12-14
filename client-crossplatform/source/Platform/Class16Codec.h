#pragma once

#include <cstdint>

namespace muglok::classes16
{
inline constexpr std::uint8_t kMaxClasses = 16;
inline constexpr std::uint8_t kBaseClassMask = 0x0F;
inline constexpr std::uint8_t kSecondClassBit = 0x10;
inline constexpr std::uint8_t kThirdClassBit = 0x20;
inline constexpr std::uint8_t kPreviewExtendedBit = 0x10; // preview[17] bit 4 carries server class bit 5 (0x20)

inline constexpr std::uint8_t EncodeServerClassByte0(std::uint8_t serverClassNumber, std::uint8_t pose = 0)
{
    return static_cast<std::uint8_t>(((serverClassNumber << 3) & 0xF8) | (pose & 0x07));
}

inline constexpr std::uint8_t EncodeServerClassPreview17(std::uint8_t serverClassNumber, std::uint8_t existingPreview17 = 0)
{
    const std::uint8_t cleared = static_cast<std::uint8_t>(existingPreview17 & static_cast<std::uint8_t>(~kPreviewExtendedBit));
    return (serverClassNumber & 0x20) != 0 ? static_cast<std::uint8_t>(cleared | kPreviewExtendedBit) : cleared;
}

inline constexpr std::uint8_t EncodeCreatedCharacterClassByte(std::uint8_t serverClassNumber)
{
    const std::uint8_t low = static_cast<std::uint8_t>((serverClassNumber << 3) & 0xF8);
    return (serverClassNumber & 0x20) != 0 ? static_cast<std::uint8_t>(low | 0x01) : low;
}

inline constexpr std::uint8_t ExtractExtendedPreviewFromCreatedClassByte(std::uint8_t createdClassByte)
{
    return (createdClassByte & 0x01) != 0 ? kPreviewExtendedBit : 0x00;
}

inline constexpr std::uint8_t DecodeServerClassTypeToClient16(std::uint8_t serverClassByte0, std::uint8_t extendedPreviewByte17 = 0)
{
    const std::uint8_t fullServerNum = static_cast<std::uint8_t>(
        ((serverClassByte0 >> 3) & 0x1F) |
        ((extendedPreviewByte17 & kPreviewExtendedBit) != 0 ? 0x20 : 0x00));
    const std::uint8_t baseClass = static_cast<std::uint8_t>((fullServerNum >> 2) & kBaseClassMask);
    const std::uint8_t secondClass = static_cast<std::uint8_t>((fullServerNum >> 1) & 0x01);
    const std::uint8_t thirdClass = static_cast<std::uint8_t>(fullServerNum & 0x01);
    return static_cast<std::uint8_t>(baseClass | (secondClass << 4) | (thirdClass << 5));
}

inline constexpr int GetBaseClass16(int clientClass)
{
    return clientClass & kBaseClassMask;
}

inline constexpr bool IsSecondClass16(std::uint8_t clientClass)
{
    return (clientClass & kSecondClassBit) != 0;
}

inline constexpr bool IsThirdClass16(std::uint8_t clientClass)
{
    return (clientClass & kThirdClassBit) != 0;
}

inline constexpr bool HasSecondEvolutionModel16(std::uint8_t baseClass)
{
    return baseClass == 0 || baseClass == 1 || baseClass == 2 || baseClass == 5;
}

inline constexpr std::uint8_t GetSkinModelIndex16(std::uint8_t clientClass, std::uint8_t maxClass = kMaxClasses)
{
    const std::uint8_t baseClass = static_cast<std::uint8_t>(clientClass & kBaseClassMask);
    const std::uint8_t secondClass = static_cast<std::uint8_t>((clientClass >> 4) & 0x01);
    const std::uint8_t thirdClass = static_cast<std::uint8_t>((clientClass >> 5) & 0x01);

    if (HasSecondEvolutionModel16(baseClass))
    {
        return static_cast<std::uint8_t>(baseClass + (secondClass + thirdClass) * maxClass);
    }
    return static_cast<std::uint8_t>(baseClass + (thirdClass * 2) * maxClass);
}
} // namespace muglok::classes16
