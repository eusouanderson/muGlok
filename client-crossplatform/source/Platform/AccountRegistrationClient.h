#pragma once

#include <string>

namespace platform
{
	struct RegistrationResult
	{
		bool ok = false;
		int status_code = 0;
		std::string login_name;
		std::string message;
	};

	struct RegistrationEndpointConfig
	{
		std::string host;
		unsigned short port = 5081;
		std::string url_override;
	};

	// Function signature for custom HTTP POST transport (used by Android JNI bridge and unit tests).
	// Returns true when an HTTP response (even 4xx/5xx) was received; false on transport/network error.
	typedef bool (*RegistrationHttpPostFn)(
		const std::string& url,
		const std::string& json_body,
		int* out_http_status,
		std::string* out_response_body);

	static constexpr unsigned short kDefaultRegisterPort = 5081;
	static constexpr const char* kRegisterEndpointPath = "/api/public/register";

	void SetActiveRegistrationEndpoint(const RegistrationEndpointConfig& config);
	RegistrationEndpointConfig GetActiveRegistrationEndpoint();
	void SetRegistrationHttpTransport(RegistrationHttpPostFn transport_fn);

	std::string BuildRegistrationUrl(const std::string& fallback_host);
	bool ValidateRegistrationInput(
		const std::string& login_name,
		const std::string& password,
		const std::string& confirm_password,
		std::string* out_error);
	std::string BuildRegistrationJsonBody(const std::string& login_name, const std::string& password);
	RegistrationResult ParseRegistrationResponse(
		int http_status,
		const std::string& response_body,
		const std::string& login_name);

	// Async API (safe to poll every frame from the UI thread).
	bool IsRegistrationBusy();
	void ResetRegistrationState();
	bool StartRegistrationAsync(
		const std::string& fallback_host,
		const std::string& login_name,
		const std::string& password,
		const std::string& confirm_password,
		std::string* out_immediate_error);
	bool PollRegistrationResult(RegistrationResult* out_result);
}
