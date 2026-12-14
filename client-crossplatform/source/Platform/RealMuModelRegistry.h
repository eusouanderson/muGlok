#pragma once

#include <string>
#include <vector>

namespace platform
{
	struct RealMuModelEntry
	{
		int group;
		int index;
		std::string model_dir;
		std::string model_base_name;
		std::string texture_dir;
	};

	// Parses tab-separated lines:
	//   group<TAB>index<TAB>model_dir<TAB>model_base_name<TAB>texture_dir
	// Ignores blank lines and '#' comments. Returns false if any non-comment line is invalid.
	bool ParseRealMuModelRegistryLines(const std::string& content, std::vector<RealMuModelEntry>* out_entries);

	// Loads entries from disk (POSIX / Win32 stdio). Returns false if the file does not exist,
	// cannot be read, or contains malformed lines.
	bool LoadRealMuModelRegistryFile(const char* file_path, std::vector<RealMuModelEntry>* out_entries);
}
