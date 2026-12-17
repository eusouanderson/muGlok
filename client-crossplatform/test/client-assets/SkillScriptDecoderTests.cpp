// Offline unit tests for Season 6 Ep3 Skill_eng.bmd (88-byte) detection and decoding.
// Not compiled into production binaries.
#include "Platform/SkillScriptDecoder.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

namespace
{
	struct TestSkillAttribute
	{
		char Name[32];
		std::uint8_t Level;
		std::uint16_t Damage;
		std::uint16_t Mana;
		std::uint16_t AbilityGuage;
		std::uint8_t Distance;
		std::int32_t Delay;
		std::int32_t Energy;
		std::uint16_t Charisma;
		std::uint8_t MasteryType;
		std::uint8_t SkillUseType;
		std::uint8_t SkillBrand;
		std::uint8_t KillCount;
		std::uint8_t RequireDutyClass[3];
		std::uint8_t RequireClass[7];
		std::uint16_t Magic_Icon;
		std::uint8_t TypeSkill;
		std::int32_t Strength;
		std::int32_t Dexterity;
	};

	static_assert(sizeof(TestSkillAttribute) == 80, "TestSkillAttribute must match legacy 80-byte SKILL_ATTRIBUTE");

	int g_passed = 0;
	int g_failed = 0;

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

	bool ReadWholeFile(const char* path, std::vector<std::uint8_t>* out)
	{
		if (out == nullptr)
		{
			return false;
		}
		FILE* fp = std::fopen(path, "rb");
		if (fp == nullptr)
		{
			return false;
		}
		std::fseek(fp, 0, SEEK_END);
		const long len = std::ftell(fp);
		std::rewind(fp);
		if (len <= 0)
		{
			std::fclose(fp);
			return false;
		}
		out->resize(static_cast<std::size_t>(len));
		const std::size_t read = std::fread(out->data(), 1, out->size(), fp);
		std::fclose(fp);
		return read == out->size();
	}

	void TestSynthetic88Vs80Detection()
	{
		// 650 * 88 = 57,200 bytes (divisible by both 88 and 80).
		std::vector<std::uint8_t> payload88(650 * muglok::kSkillRecordSizeSeason6, 0);
		std::uint8_t rec1[muglok::kSkillRecordSizeSeason6] = {};
		std::memcpy(rec1, "Poison", 7);
		muglok::BuxConvertSkillRecord(rec1, sizeof(rec1));
		std::memcpy(payload88.data() + muglok::kSkillRecordSizeSeason6, rec1, sizeof(rec1));

		const std::size_t detected88 = muglok::DetectSkillRecordSize(
			payload88.data(),
			payload88.size(),
			sizeof(TestSkillAttribute));
		Check(detected88 == 88, "Synthetic 650x88 (57200B, divisible by 80 and 88) detects 88B");

		// 600 * 80 = 48,000 bytes (legacy record layout).
		std::vector<std::uint8_t> payload80(600 * sizeof(TestSkillAttribute), 0);
		std::uint8_t legacyRec1[sizeof(TestSkillAttribute)] = {};
		std::memcpy(legacyRec1, "Poison", 7);
		muglok::BuxConvertSkillRecord(legacyRec1, sizeof(legacyRec1));
		std::memcpy(payload80.data() + sizeof(TestSkillAttribute), legacyRec1, sizeof(legacyRec1));

		const std::size_t detected80 = muglok::DetectSkillRecordSize(
			payload80.data(),
			payload80.size(),
			sizeof(TestSkillAttribute));
		Check(detected80 == 80, "Synthetic 600x80 (48000B) detects legacy 80B");
	}

	TestSkillAttribute DecodeSkillAt(
		const std::uint8_t* payload,
		std::size_t recordSize,
		std::size_t skillIndex)
	{
		std::vector<std::uint8_t> rec(recordSize);
		std::memcpy(rec.data(), payload + (skillIndex * recordSize), recordSize);
		muglok::BuxConvertSkillRecord(rec.data(), recordSize);

		TestSkillAttribute attr = {};
		muglok::DecodeSeason6SkillRecord88(rec.data(), attr);
		return attr;
	}

	void TestRealStagingSkillBmd()
	{
		const char* stagingPath = "/mnt/i/MuGlok-Dev/run-pc-test/Data/Local/eng/Skill_eng.bmd";
		std::vector<std::uint8_t> fileBytes;
		const bool opened = ReadWholeFile(stagingPath, &fileBytes);
		Check(opened, "Open real staging Skill_eng.bmd");
		if (!opened || fileBytes.size() <= sizeof(std::uint32_t))
		{
			return;
		}

		const std::size_t payloadSize = fileBytes.size() - sizeof(std::uint32_t);
		const std::size_t recordSize = muglok::DetectSkillRecordSize(
			fileBytes.data(),
			payloadSize,
			sizeof(TestSkillAttribute));
		Check(recordSize == 88, "Staging Skill_eng.bmd detected as 88B record format");
		Check((payloadSize / recordSize) == 650, "Staging Skill_eng.bmd contains 650 skill records");

		const auto s1 = DecodeSkillAt(fileBytes.data(), recordSize, 1);
		Check(std::strcmp(s1.Name, "Poison") == 0 && s1.Level == 30 && s1.Damage == 12
			&& s1.Mana == 42 && s1.Distance == 6 && s1.Energy == 100 && s1.TypeSkill == 2
			&& s1.RequireClass[0] == 1 && s1.RequireClass[3] == 1,
			"Skill 1 (Poison) fields match");

		const auto s6 = DecodeSkillAt(fileBytes.data(), recordSize, 6);
		Check(std::strcmp(s6.Name, "Teleport") == 0 && s6.Level == 17 && s6.Mana == 30
			&& s6.Distance == 6 && s6.Delay == 5000 && s6.Energy == 100,
			"Skill 6 (Teleport) fields match");

		const auto s9 = DecodeSkillAt(fileBytes.data(), recordSize, 9);
		Check(std::strcmp(s9.Name, "Evil Spirit") == 0 && s9.Level == 50 && s9.Damage == 45
			&& s9.Mana == 90 && s9.AbilityGuage == 0 && s9.Distance == 6
			&& s9.Delay == 0 && s9.Energy == 100,
			"Skill 9 (Evil Spirit) fields match");

		const auto s17 = DecodeSkillAt(fileBytes.data(), recordSize, 17);
		Check(std::strcmp(s17.Name, "Energy Ball") == 0 && s17.Level == 2 && s17.Damage == 3
			&& s17.Mana == 1 && s17.Distance == 6 && s17.Energy == 0,
			"Skill 17 (Energy Ball) fields match");

		const auto s39 = DecodeSkillAt(fileBytes.data(), recordSize, 39);
		Check(std::strcmp(s39.Name, "Ice Storm") == 0 && s39.Level == 93 && s39.Damage == 80
			&& s39.Mana == 100 && s39.AbilityGuage == 5 && s39.Distance == 6 && s39.Energy == 223,
			"Skill 39 (Ice Storm) fields match");

		const auto s41 = DecodeSkillAt(fileBytes.data(), recordSize, 41);
		Check(std::strcmp(s41.Name, "Twisting Slash") == 0 && s41.Mana == 10
			&& s41.AbilityGuage == 10 && s41.Distance == 2
			&& s41.RequireClass[1] == 1 && s41.RequireClass[3] == 1,
			"Skill 41 (Twisting Slash) fields match");

		const auto s42 = DecodeSkillAt(fileBytes.data(), recordSize, 42);
		Check(std::strcmp(s42.Name, "Rageful Blow") == 0 && s42.Level == 170 && s42.Damage == 60
			&& s42.Mana == 25 && s42.AbilityGuage == 20 && s42.Distance == 3,
			"Skill 42 (Rageful Blow) fields match");

		const auto s43 = DecodeSkillAt(fileBytes.data(), recordSize, 43);
		Check(std::strcmp(s43.Name, "Death Stab") == 0 && s43.Level == 160 && s43.Damage == 70
			&& s43.Mana == 15 && s43.AbilityGuage == 12 && s43.Distance == 2,
			"Skill 43 (Death Stab) fields match");

		const auto s65 = DecodeSkillAt(fileBytes.data(), recordSize, 65);
		Check(std::strcmp(s65.Name, "Electric Spike") == 0 && s65.Level == 92 && s65.Damage == 250
			&& s65.Mana == 0 && s65.AbilityGuage == 100 && s65.Distance == 10
			&& s65.Delay == 5000 && s65.Energy == 29 && s65.Charisma == 340,
			"Skill 65 (Electric Spike) fields match");

		const auto s215 = DecodeSkillAt(fileBytes.data(), recordSize, 215);
		Check(std::strcmp(s215.Name, "Chain Lightning") == 0 && s215.Level == 75 && s215.Damage == 70
			&& s215.Mana == 85 && s215.Distance == 6 && s215.Energy == 75 && s215.RequireClass[5] == 1,
			"Skill 215 (Chain Lightning) fields match");

		const auto s232 = DecodeSkillAt(fileBytes.data(), recordSize, 232);
		Check(std::strcmp(s232.Name, "Strike of Destruction") == 0 && s232.Level == 100
			&& s232.Damage == 110 && s232.Mana == 30 && s232.AbilityGuage == 24 && s232.Distance == 5,
			"Skill 232 (Strike of Destruction) fields match");

		const auto s236 = DecodeSkillAt(fileBytes.data(), recordSize, 236);
		Check(std::strcmp(s236.Name, "Flame Strike") == 0 && s236.Level == 100 && s236.Damage == 140
			&& s236.Mana == 20 && s236.AbilityGuage == 25 && s236.Distance == 3,
			"Skill 236 (Flame Strike) fields match");

		const auto s260 = DecodeSkillAt(fileBytes.data(), recordSize, 260);
		Check(std::strcmp(s260.Name, "Killing Blow") == 0 && s260.Mana == 9
			&& s260.Distance == 2 && s260.RequireClass[6] == 1,
			"Skill 260 (Killing Blow) fields match");

		const auto s264 = DecodeSkillAt(fileBytes.data(), recordSize, 264);
		Check(std::strcmp(s264.Name, "Dragon Roar") == 0 && s264.Level == 150 && s264.Mana == 50
			&& s264.AbilityGuage == 30 && s264.Distance == 3 && s264.Delay == 700
			&& s264.RequireClass[6] == 1,
			"Skill 264 (Dragon Roar) fields match");

		const auto s265 = DecodeSkillAt(fileBytes.data(), recordSize, 265);
		Check(std::strcmp(s265.Name, "Dragon Slasher") == 0 && s265.Level == 200 && s265.Mana == 100
			&& s265.AbilityGuage == 100 && s265.Distance == 4 && s265.Delay == 3000
			&& s265.RequireClass[6] == 1,
			"Skill 265 (Dragon Slasher) fields match");

		const auto s330 = DecodeSkillAt(fileBytes.data(), recordSize, 330);
		Check(std::strcmp(s330.Name, "Twisting Slash Strengthener") == 0
			&& s330.SkillUseType == 4 && s330.SkillBrand == 41 && s330.Magic_Icon == 30,
			"Skill 330 (Twisting Slash Strengthener) fields match");

		const auto s385 = DecodeSkillAt(fileBytes.data(), recordSize, 385);
		Check(std::strcmp(s385.Name, "Evil Spirit Strengthener") == 0
			&& s385.SkillUseType == 4 && s385.SkillBrand == 9 && s385.Magic_Icon == 85,
			"Skill 385 (Evil Spirit Strengthener) fields match");
	}
}

int main()
{
	TestSynthetic88Vs80Detection();
	TestRealStagingSkillBmd();

	std::printf("\nSummary: %d passed, %d failed\n", g_passed, g_failed);
	return (g_failed == 0) ? 0 : 1;
}
