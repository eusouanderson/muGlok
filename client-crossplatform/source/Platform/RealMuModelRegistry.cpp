#include "Platform/RealMuModelRegistry.h"

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <sstream>

namespace platform
{
	namespace
	{
		constexpr int kMaxItemGroup = 15;
		constexpr int kMaxItemIndexPerGroup = 512;

		std::string TrimWhitespace(const std::string& text)
		{
			std::size_t start = 0;
			while (start < text.size() && std::isspace(static_cast<unsigned char>(text[start])) != 0)
			{
				++start;
			}
			std::size_t end = text.size();
			while (end > start && std::isspace(static_cast<unsigned char>(text[end - 1])) != 0)
			{
				--end;
			}
			return text.substr(start, end - start);
		}

		bool ParseStrictInt(const std::string& text, int* out_value)
		{
			if (text.empty() || out_value == nullptr)
			{
				return false;
			}
			char* end_ptr = nullptr;
			const long parsed = std::strtol(text.c_str(), &end_ptr, 10);
			if (end_ptr == text.c_str() || *end_ptr != '\0')
			{
				return false;
			}
			*out_value = static_cast<int>(parsed);
			return true;
		}
		bool ReadEntireTextFile(const char* file_path, std::string* out_content)
		{
			if (file_path == nullptr || file_path[0] == '\0' || out_content == nullptr)
			{
				return false;
			}

			FILE* fp = std::fopen(file_path, "rb");
			if (fp == nullptr)
			{
				return false;
			}

			out_content->clear();
			char chunk[4096];
			while (true)
			{
				const std::size_t n = std::fread(chunk, 1, sizeof(chunk), fp);
				if (n > 0)
				{
					out_content->append(chunk, n);
				}
				if (n < sizeof(chunk))
				{
					break;
				}
			}
			std::fclose(fp);
			return true;
		}
	}

	bool ParseRealMuModelRegistryLines(const std::string& content, std::vector<RealMuModelEntry>* out_entries)
	{
		if (out_entries == nullptr)
		{
			return false;
		}
		out_entries->clear();

		std::istringstream stream(content);
		std::string raw_line;
		while (std::getline(stream, raw_line))
		{
			const std::string line = TrimWhitespace(raw_line);
			if (line.empty() || line[0] == '#')
			{
				continue;
			}

			std::vector<std::string> fields;
			std::size_t pos = 0;
			while (pos <= line.size())
			{
				const std::size_t tab = line.find('\t', pos);
				if (tab == std::string::npos)
				{
					fields.push_back(TrimWhitespace(line.substr(pos)));
					break;
				}
				fields.push_back(TrimWhitespace(line.substr(pos, tab - pos)));
				pos = tab + 1;
			}

			if (fields.size() != 5)
			{
				out_entries->clear();
				return false;
			}

			int group = -1;
			int index = -1;
			if (!ParseStrictInt(fields[0], &group) || !ParseStrictInt(fields[1], &index))
			{
				out_entries->clear();
				return false;
			}
			if (group < 0 || group > kMaxItemGroup || index < 0 || index >= kMaxItemIndexPerGroup)
			{
				out_entries->clear();
				return false;
			}
			if (fields[2].empty() || fields[3].empty() || fields[4].empty())
			{
				out_entries->clear();
				return false;
			}

			RealMuModelEntry entry;
			entry.group = group;
			entry.index = index;
			entry.model_dir = fields[2];
			entry.model_base_name = fields[3];
			entry.texture_dir = fields[4];
			out_entries->push_back(entry);
		}

		return true;
	}

	bool LoadRealMuModelRegistryFile(const char* file_path, std::vector<RealMuModelEntry>* out_entries)
	{
		std::string content;
		if (!ReadEntireTextFile(file_path, &content))
		{
			return false;
		}
		return ParseRealMuModelRegistryLines(content, out_entries);
	}

	bool ParseRealMuClassReqLines(const std::string& content, std::vector<RealMuClassReqEntry>* out_entries)
	{
		if (out_entries == nullptr)
		{
			return false;
		}
		out_entries->clear();

		std::istringstream stream(content);
		std::string raw_line;
		while (std::getline(stream, raw_line))
		{
			const std::string line = TrimWhitespace(raw_line);
			if (line.empty() || line[0] == '#')
			{
				continue;
			}

			std::vector<std::string> fields;
			std::size_t pos = 0;
			while (pos <= line.size())
			{
				const std::size_t tab = line.find('\t', pos);
				if (tab == std::string::npos)
				{
					fields.push_back(TrimWhitespace(line.substr(pos)));
					break;
				}
				fields.push_back(TrimWhitespace(line.substr(pos, tab - pos)));
				pos = tab + 1;
			}

			if (fields.size() != 4)
			{
				out_entries->clear();
				return false;
			}

			int group = -1;
			int index = -1;
			int class_index = -1;
			int req_step = -1;
			if (!ParseStrictInt(fields[0], &group)
				|| !ParseStrictInt(fields[1], &index)
				|| !ParseStrictInt(fields[2], &class_index)
				|| !ParseStrictInt(fields[3], &req_step))
			{
				out_entries->clear();
				return false;
			}
			if (group < 0 || group > kMaxItemGroup
				|| index < 0 || index >= kMaxItemIndexPerGroup
				|| class_index < 0 || class_index >= 16
				|| req_step < 0 || req_step > 3)
			{
				out_entries->clear();
				return false;
			}

			RealMuClassReqEntry entry;
			entry.group = group;
			entry.index = index;
			entry.class_index = class_index;
			entry.req_step = req_step;
			out_entries->push_back(entry);
		}

		return true;
	}

	bool LoadRealMuClassReqFile(const char* file_path, std::vector<RealMuClassReqEntry>* out_entries)
	{
		std::string content;
		if (!ReadEntireTextFile(file_path, &content))
		{
			return false;
		}
		return ParseRealMuClassReqLines(content, out_entries);
	}
}
