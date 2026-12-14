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

	struct RealMuClassReqEntry
	{
		int group;
		int index;
		int class_index;
		int req_step;
	};

	// Parses tab-separated lines:
	//   group<TAB>index<TAB>class_index<TAB>req_step
	// Validates bounds (0<=group<=15, 0<=index<512, 0<=class_index<16, 0<=req_step<=3).
	bool ParseRealMuClassReqLines(const std::string& content, std::vector<RealMuClassReqEntry>* out_entries);

	// Loads extended class requirements from disk. Returns false if missing, unreadable, or malformed.
	bool LoadRealMuClassReqFile(const char* file_path, std::vector<RealMuClassReqEntry>* out_entries);
}
