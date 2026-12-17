#pragma once

namespace platform
{
	/**
	 * Resolved foreground and background RGBA bytes for a MU tooltip line
	 * corresponding to the TEXT_COLOR_* indices in _define.h.
	 */
	struct TipTextColorStyle
	{
		unsigned char textR;
		unsigned char textG;
		unsigned char textB;
		unsigned char textA;
		unsigned char bgR;
		unsigned char bgG;
		unsigned char bgB;
		unsigned char bgA;
	};

	inline TipTextColorStyle ResolveTipTextColorStyle(int colorCode)
	{
		switch (colorCode)
		{
		case 1: // TEXT_COLOR_BLUE
			return { 128, 178, 255, 255, 0, 0, 0, 0 };
		case 2: // TEXT_COLOR_RED
			return { 255, 51, 25, 255, 0, 0, 0, 0 };
		case 3: // TEXT_COLOR_YELLOW
			return { 255, 204, 25, 255, 0, 0, 0, 0 };
		case 4: // TEXT_COLOR_GREEN
			return { 25, 255, 128, 255, 0, 0, 0, 0 };
		case 5: // TEXT_COLOR_DARKRED
			return { 255, 255, 255, 255, 160, 0, 0, 255 };
		case 6: // TEXT_COLOR_PURPLE
			return { 255, 25, 255, 255, 0, 0, 0, 0 };
		case 7: // TEXT_COLOR_DARKBLUE
			return { 255, 255, 255, 255, 0, 0, 160, 255 };
		case 8: // TEXT_COLOR_DARKYELLOW
			return { 255, 255, 255, 255, 160, 102, 0, 255 };
		case 9: // TEXT_COLOR_GREEN_BLUE
			return { 0, 255, 0, 255, 60, 60, 200, 255 };
		case 10: // TEXT_COLOR_GRAY
			return { 102, 102, 102, 255, 0, 0, 0, 0 };
		case 11: // TEXT_COLOR_REDPURPLE
			return { 204, 128, 204, 255, 0, 0, 0, 0 };
		case 12: // TEXT_COLOR_VIOLET
			return { 178, 102, 255, 255, 0, 0, 0, 0 };
		case 13: // TEXT_COLOR_ORANGE
			return { 230, 107, 10, 255, 0, 0, 0, 0 };
		case 0: // TEXT_COLOR_WHITE
		default:
			return { 255, 255, 255, 255, 0, 0, 0, 0 };
		}
	}
}
