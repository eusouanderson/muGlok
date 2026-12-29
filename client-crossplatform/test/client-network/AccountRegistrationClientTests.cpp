#include <cassert>
#include <chrono>
#include <cstdio>
#include <string>
#include <thread>

#include "Platform/AccountRegistrationClient.h"

static bool MockTransportSuccess(const std::string&, const std::string&, int* out_status, std::string* out_body)
{
	*out_status = 201;
	*out_body = "{\"status\":\"created\",\"loginName\":\"novo123\",\"message\":\"Conta criada com sucesso!\"}";
	return true;
}

static bool MockTransportConflict(const std::string&, const std::string&, int* out_status, std::string* out_body)
{
	*out_status = 409;
	*out_body = "{\"status\":\"already_exists\",\"message\":\"Este usuario ja existe.\"}";
	return true;
}

int main()
{
	int passed = 0;
	std::string err;

	// 1. Validation tests
	assert(!platform::ValidateRegistrationInput("ab", "1234", "1234", &err));
	++passed;
	assert(!platform::ValidateRegistrationInput("abcdefghijk", "1234", "1234", &err));
	++passed;
	assert(!platform::ValidateRegistrationInput("bad user", "1234", "1234", &err));
	++passed;
	assert(!platform::ValidateRegistrationInput("user1", "12", "12", &err));
	++passed;
	assert(!platform::ValidateRegistrationInput("user1", "pass with space", "pass with space", &err));
	++passed;
	assert(!platform::ValidateRegistrationInput("user1", "abcd", "abce", &err));
	++passed;
	assert(platform::ValidateRegistrationInput(" Hero99 ", "Str0ng!Pw", "Str0ng!Pw", &err));
	++passed;

	// 2. JSON escaping
	const std::string body = platform::BuildRegistrationJsonBody("Hero99", "a\"b\\c");
	assert(body == "{\"loginName\":\"Hero99\",\"password\":\"a\\\"b\\\\c\"}");
	++passed;

	// 3. URL builder
	platform::RegistrationEndpointConfig cfg;
	cfg.host = "";
	cfg.port = 5081;
	cfg.url_override = "";
	platform::SetActiveRegistrationEndpoint(cfg);
	assert(platform::BuildRegistrationUrl("10.0.0.5") == "http://10.0.0.5:5081/api/public/register");
	++passed;

	cfg.url_override = "http://custom:9000/reg";
	platform::SetActiveRegistrationEndpoint(cfg);
	assert(platform::BuildRegistrationUrl("10.0.0.5") == "http://custom:9000/reg");
	++passed;

	// 4. Response parsing
	const platform::RegistrationResult r201 = platform::ParseRegistrationResponse(
		201, "{\"status\":\"created\",\"message\":\"Conta criada!\"}", "Hero99");
	assert(r201.ok && r201.status_code == 201 && r201.message == "Conta criada!" && r201.login_name == "Hero99");
	++passed;

	const platform::RegistrationResult r409 = platform::ParseRegistrationResponse(409, "", "Hero99");
	assert(!r409.ok && r409.status_code == 409 && r409.message.find("existe") != std::string::npos);
	++passed;

	const platform::RegistrationResult r429 = platform::ParseRegistrationResponse(429, "", "Hero99");
	assert(!r429.ok && r429.status_code == 429);
	++passed;

	const platform::RegistrationResult r0 = platform::ParseRegistrationResponse(0, "", "Hero99");
	assert(!r0.ok && r0.status_code == 0 && r0.message.find("conexao") != std::string::npos);
	++passed;

	// 5. Async transport success & conflict
	cfg.url_override = "";
	platform::SetActiveRegistrationEndpoint(cfg);
	platform::SetRegistrationHttpTransport(&MockTransportSuccess);
	assert(platform::StartRegistrationAsync("127.0.0.1", "novo123", "senha123", "senha123", &err));
	platform::RegistrationResult polled;
	int spins = 0;
	while (!platform::PollRegistrationResult(&polled) && spins++ < 2000)
	{
		std::this_thread::sleep_for(std::chrono::milliseconds(1));
	}
	assert(polled.ok && polled.status_code == 201 && polled.login_name == "novo123");
	++passed;

	platform::SetRegistrationHttpTransport(&MockTransportConflict);
	assert(platform::StartRegistrationAsync("127.0.0.1", "novo123", "senha123", "senha123", &err));
	spins = 0;
	while (!platform::PollRegistrationResult(&polled) && spins++ < 2000)
	{
		std::this_thread::sleep_for(std::chrono::milliseconds(1));
	}
	assert(!polled.ok && polled.status_code == 409);
	++passed;

	std::printf("AccountRegistrationClientTests: %d/%d PASS\n", passed, passed);
	return 0;
}
