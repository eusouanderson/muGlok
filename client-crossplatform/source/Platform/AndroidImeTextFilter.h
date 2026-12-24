#pragma once

#include <cstddef>
#include <string>

namespace platform
{
	inline std::string SanitizeAndroidImeText(
		const char* raw,
		int max_len,
		bool number_only,
		bool serial_number)
	{
		std::string out;
		if (raw == nullptr || max_len == 0)
		{
			return out;
		}

		const size_t limit = max_len > 0 ? static_cast<size_t>(max_len) : static_cast<size_t>(256);
		out.reserve(limit < 64u ? limit : 64u);

		for (const char* p = raw; *p != '\0' && out.size() < limit; ++p)
		{
			const unsigned char uc = static_cast<unsigned char>(*p);
			if (uc < 0x20u || uc > 0x7Eu)
			{
				continue;
			}

			char ch = static_cast<char>(uc);
			if (number_only && (ch < '0' || ch > '9'))
			{
				continue;
			}
			if (serial_number)
			{
				if (ch >= 'a' && ch <= 'z')
				{
					ch = static_cast<char>(ch - ('a' - 'A'));
				}
				else if (!((ch >= '0' && ch <= '9') || (ch >= 'A' && ch <= 'Z')))
				{
					continue;
				}
			}
			out.push_back(ch);
		}

		return out;
	}
} // namespace platform
