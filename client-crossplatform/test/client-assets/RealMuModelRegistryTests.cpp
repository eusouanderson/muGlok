// Offline unit tests for the data-driven RealMuModelRegistry TSV loader.
// Not compiled into production binaries.
#include "Platform/RealMuModelRegistry.h"

#include <cstdio>
#include <string>
#include <vector>

namespace
{
	int g_failed = 0;
	int g_passed = 0;

	void Check(bool condition, const char* name)
	{
		if (condition)
		{
			++g_passed;
			std::printf("PASS: %s\n", name);
		}
		else
		{
			++g_failed;
			std::printf("FAIL: %s\n", name);
		}
	}
}

int main()
{
	std::vector<platform::RealMuModelEntry> entries;

	// 1. Valid TSV with comments, CRLF and spaces
	const std::string valid =
		"# Comment line\r\n"
		"\r\n"
		"0\t42\tData\\Item\\\tblood_angelsword_s\tItem\\\r\n"
		"8\t98\tData\\Player\\\tArmorMale98\tPlayer\\\r\n";
	Check(platform::ParseRealMuModelRegistryLines(valid, &entries)
		&& entries.size() == 2
		&& entries[0].group == 0 && entries[0].index == 42
		&& entries[0].model_dir == "Data\\Item\\"
		&& entries[0].model_base_name == "blood_angelsword_s"
		&& entries[0].texture_dir == "Item\\"
		&& entries[1].group == 8 && entries[1].index == 98
		&& entries[1].model_base_name == "ArmorMale98",
		"Parses valid TSV entries with comments and CRLF");

	// 2. Rejects out-of-range group or index
	Check(!platform::ParseRealMuModelRegistryLines("16\t0\tData\\Item\\\tFoo\tItem\\\n", &entries) && entries.empty(),
		"Rejects item group > 15");
	Check(!platform::ParseRealMuModelRegistryLines("0\t512\tData\\Item\\\tFoo\tItem\\\n", &entries) && entries.empty(),
		"Rejects item index >= 512");
	Check(!platform::ParseRealMuModelRegistryLines("-1\t10\tData\\Item\\\tFoo\tItem\\\n", &entries) && entries.empty(),
		"Rejects negative group");

	// 3. Rejects malformed column counts or empty fields
	Check(!platform::ParseRealMuModelRegistryLines("0\t42\tData\\Item\\\tblood\n", &entries) && entries.empty(),
		"Rejects row with fewer than 5 columns");
	Check(!platform::ParseRealMuModelRegistryLines("0\t42\t\tFoo\tItem\\\n", &entries) && entries.empty(),
		"Rejects empty model_dir column");
	Check(!platform::ParseRealMuModelRegistryLines("abc\t42\tData\\Item\\\tFoo\tItem\\\n", &entries) && entries.empty(),
		"Rejects non-numeric group");

	// 4. Null and missing file handling
	Check(!platform::LoadRealMuModelRegistryFile(nullptr, &entries), "Rejects null file path");
	Check(!platform::LoadRealMuModelRegistryFile("/tmp/nonexistent_realmu_models_12345.tsv", &entries),
		"Returns false cleanly when registry file does not exist");

	// 5. Temp file load round-trip
	const char* tmp_path = "/tmp/realmu_model_registry_test.tsv";
	FILE* fp = std::fopen(tmp_path, "wb");
	bool file_ok = false;
	if (fp != nullptr)
	{
		std::fwrite(valid.data(), 1, valid.size(), fp);
		std::fclose(fp);
		file_ok = platform::LoadRealMuModelRegistryFile(tmp_path, &entries) && entries.size() == 2;
		std::remove(tmp_path);
	}
	Check(file_ok, "Loads valid registry TSV from disk");

	std::vector<platform::RealMuClassReqEntry> reqs;
	const std::string valid_reqs =
		"# Comment\n"
		"3\t13\t7\t1\n"
		"7\t105\t7\t3\n";
	Check(platform::ParseRealMuClassReqLines(valid_reqs, &reqs)
		&& reqs.size() == 2
		&& reqs[0].group == 3 && reqs[0].index == 13 && reqs[0].class_index == 7 && reqs[0].req_step == 1
		&& reqs[1].group == 7 && reqs[1].index == 105 && reqs[1].req_step == 3,
		"Parses valid RealMuClassReq TSV lines");
	Check(!platform::ParseRealMuClassReqLines("3\t13\t7\t4\n", &reqs),
		"Rejects req_step > 3 in RealMuClassReq");
	Check(!platform::ParseRealMuClassReqLines("3\t13\t16\t1\n", &reqs),
		"Rejects class_index >= 16 in RealMuClassReq");

	std::printf("\nTotal: %d, Passed: %d, Failed: %d\n", g_passed + g_failed, g_passed, g_failed);
	return g_failed == 0 ? 0 : 1;
}
