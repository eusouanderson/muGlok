#pragma once

#include <cstddef>
#include <cstring>

namespace platform
{
	/**
	 * Returns true when the (uppercased) map name appears as a standalone token in
	 * the (uppercased) chat text, i.e. bounded by start/whitespace and end/whitespace.
	 * Avoids prefix false positives such as "/MOVE ATLANS2" matching "ATLANS".
	 */
	inline bool IsMapNameTokenInChatText(const char* chatTextUpper, const char* mapNameUpper)
	{
		if (chatTextUpper == nullptr || mapNameUpper == nullptr || mapNameUpper[0] == '\0')
		{
			return false;
		}

		const std::size_t nameLen = std::strlen(mapNameUpper);
		const char* p = chatTextUpper;
		while ((p = std::strstr(p, mapNameUpper)) != nullptr)
		{
			const bool startOk = (p == chatTextUpper) || (p[-1] == ' ') || (p[-1] == '\t');
			const bool endOk = (p[nameLen] == '\0') || (p[nameLen] == ' ') || (p[nameLen] == '\t');
			if (startOk && endOk)
			{
				return true;
			}

			p += nameLen;
		}

		return false;
	}
}
