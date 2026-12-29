#include "Platform/AccountRegistrationClient.h"

#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <thread>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winhttp.h>
#pragma comment(lib, "winhttp.lib")
#endif

namespace platform
{
	namespace
	{
		std::mutex g_reg_mutex;
		RegistrationEndpointConfig g_active_config;
		RegistrationHttpPostFn g_custom_transport = NULL;
		std::atomic<bool> g_reg_busy(false);
		bool g_has_pending_result = false;
		RegistrationResult g_pending_result;

		std::string Trim(const std::string& input)
		{
			size_t a = 0;
			while (a < input.size() && (input[a] == ' ' || input[a] == '\t' || input[a] == '\r' || input[a] == '\n'))
			{
				++a;
			}
			size_t b = input.size();
			while (b > a && (input[b - 1] == ' ' || input[b - 1] == '\t' || input[b - 1] == '\r' || input[b - 1] == '\n'))
			{
				--b;
			}
			return input.substr(a, b - a);
		}

		std::string EscapeJsonString(const std::string& input)
		{
			std::string out;
			out.reserve(input.size() + 8);
			for (size_t i = 0; i < input.size(); ++i)
			{
				const char ch = input[i];
				switch (ch)
				{
				case '"':  out += "\\\""; break;
				case '\\': out += "\\\\"; break;
				case '\b': out += "\\b"; break;
				case '\f': out += "\\f"; break;
				case '\n': out += "\\n"; break;
				case '\r': out += "\\r"; break;
				case '\t': out += "\\t"; break;
				default:
					if (static_cast<unsigned char>(ch) >= 0x20)
					{
						out.push_back(ch);
					}
					break;
				}
			}
			return out;
		}

		std::string ExtractJsonStringField(const std::string& json, const char* key)
		{
			if (key == NULL || key[0] == '\0')
			{
				return std::string();
			}
			const std::string pattern = std::string("\"") + key + "\"";
			size_t pos = json.find(pattern);
			if (pos == std::string::npos)
			{
				return std::string();
			}
			pos = json.find(':', pos + pattern.size());
			if (pos == std::string::npos)
			{
				return std::string();
			}
			++pos;
			while (pos < json.size() && (json[pos] == ' ' || json[pos] == '\t' || json[pos] == '\r' || json[pos] == '\n'))
			{
				++pos;
			}
			if (pos >= json.size() || json[pos] != '"')
			{
				return std::string();
			}
			++pos;
			std::string out;
			while (pos < json.size())
			{
				const char ch = json[pos++];
				if (ch == '\\' && pos < json.size())
				{
					const char esc = json[pos++];
					if (esc == '"' || esc == '\\' || esc == '/') out.push_back(esc);
					else if (esc == 'n') out.push_back('\n');
					else if (esc == 'r') out.push_back('\r');
					else if (esc == 't') out.push_back('\t');
					else out.push_back(esc);
				}
				else if (ch == '"')
				{
					break;
				}
				else
				{
					out.push_back(ch);
				}
			}
			return out;
		}

#if defined(_WIN32)
		std::wstring Utf8ToWide(const std::string& text)
		{
			if (text.empty())
			{
				return std::wstring();
			}
			const int needed = MultiByteToWideChar(CP_UTF8, 0, text.c_str(), static_cast<int>(text.size()), NULL, 0);
			if (needed <= 0)
			{
				return std::wstring();
			}
			std::wstring out(static_cast<size_t>(needed), L'\0');
			MultiByteToWideChar(CP_UTF8, 0, text.c_str(), static_cast<int>(text.size()), &out[0], needed);
			return out;
		}

		bool WinHttpPostJson(
			const std::string& url,
			const std::string& json_body,
			int* out_http_status,
			std::string* out_response_body)
		{
			if (out_http_status != NULL) *out_http_status = 0;
			if (out_response_body != NULL) out_response_body->clear();

			const std::wstring wurl = Utf8ToWide(url);
			if (wurl.empty())
			{
				return false;
			}

			URL_COMPONENTS parts;
			ZeroMemory(&parts, sizeof(parts));
			parts.dwStructSize = sizeof(parts);
			parts.dwHostNameLength = static_cast<DWORD>(-1);
			parts.dwUrlPathLength = static_cast<DWORD>(-1);
			parts.dwExtraInfoLength = static_cast<DWORD>(-1);

			if (!WinHttpCrackUrl(wurl.c_str(), static_cast<DWORD>(wurl.size()), 0, &parts))
			{
				return false;
			}

			const std::wstring host(parts.lpszHostName, parts.dwHostNameLength);
			std::wstring path;
			if (parts.dwUrlPathLength > 0)
			{
				path.assign(parts.lpszUrlPath, parts.dwUrlPathLength);
			}
			else
			{
				path = L"/";
			}
			if (parts.dwExtraInfoLength > 0)
			{
				path.append(parts.lpszExtraInfo, parts.dwExtraInfoLength);
			}

			HINTERNET session = WinHttpOpen(
				L"MuGlokClient/1.0",
				WINHTTP_ACCESS_TYPE_NO_PROXY,
				WINHTTP_NO_PROXY_NAME,
				WINHTTP_NO_PROXY_BYPASS,
				0);
			if (session == NULL)
			{
				return false;
			}

			WinHttpSetTimeouts(session, 5000, 5000, 8000, 8000);

			HINTERNET connect = WinHttpConnect(session, host.c_str(), parts.nPort, 0);
			if (connect == NULL)
			{
				WinHttpCloseHandle(session);
				return false;
			}

			const DWORD flags = (parts.nScheme == INTERNET_SCHEME_HTTPS) ? WINHTTP_FLAG_SECURE : 0;
			HINTERNET request = WinHttpOpenRequest(
				connect,
				L"POST",
				path.c_str(),
				NULL,
				WINHTTP_NO_REFERER,
				WINHTTP_DEFAULT_ACCEPT_TYPES,
				flags);
			if (request == NULL)
			{
				WinHttpCloseHandle(connect);
				WinHttpCloseHandle(session);
				return false;
			}

			const wchar_t* headers = L"Content-Type: application/json\r\nAccept: application/json\r\n";
			const BOOL sent = WinHttpSendRequest(
				request,
				headers,
				static_cast<DWORD>(-1),
				const_cast<char*>(json_body.data()),
				static_cast<DWORD>(json_body.size()),
				static_cast<DWORD>(json_body.size()),
				0);

			bool ok = false;
			if (sent && WinHttpReceiveResponse(request, NULL))
			{
				DWORD status_code = 0;
				DWORD status_size = sizeof(status_code);
				if (WinHttpQueryHeaders(
					request,
					WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
					WINHTTP_HEADER_NAME_BY_INDEX,
					&status_code,
					&status_size,
					WINHTTP_NO_HEADER_INDEX))
				{
					if (out_http_status != NULL) *out_http_status = static_cast<int>(status_code);
					ok = true;
				}

				if (out_response_body != NULL)
				{
					DWORD available = 0;
					while (WinHttpQueryDataAvailable(request, &available) && available > 0)
					{
						if (out_response_body->size() > 8192)
						{
							break;
						}
						std::string chunk(available, '\0');
						DWORD read = 0;
						if (WinHttpReadData(request, &chunk[0], available, &read) && read > 0)
						{
							out_response_body->append(chunk.data(), read);
						}
						else
						{
							break;
						}
					}
				}
			}

			WinHttpCloseHandle(request);
			WinHttpCloseHandle(connect);
			WinHttpCloseHandle(session);
			return ok;
		}
#endif
	}

	void SetActiveRegistrationEndpoint(const RegistrationEndpointConfig& config)
	{
		std::lock_guard<std::mutex> lock(g_reg_mutex);
		g_active_config.host = Trim(config.host);
		g_active_config.port = config.port > 0 ? config.port : kDefaultRegisterPort;
		g_active_config.url_override = Trim(config.url_override);
	}

	RegistrationEndpointConfig GetActiveRegistrationEndpoint()
	{
		std::lock_guard<std::mutex> lock(g_reg_mutex);
		return g_active_config;
	}

	void SetRegistrationHttpTransport(RegistrationHttpPostFn transport_fn)
	{
		std::lock_guard<std::mutex> lock(g_reg_mutex);
		g_custom_transport = transport_fn;
	}

	std::string BuildRegistrationUrl(const std::string& fallback_host)
	{
		const RegistrationEndpointConfig cfg = GetActiveRegistrationEndpoint();
		if (!cfg.url_override.empty())
		{
			return cfg.url_override;
		}

		std::string host = !cfg.host.empty() ? cfg.host : Trim(fallback_host);
		if (host.empty())
		{
			host = "127.0.0.1";
		}

		const unsigned short port = cfg.port > 0 ? cfg.port : kDefaultRegisterPort;
		char url_buf[256];
		std::snprintf(url_buf, sizeof(url_buf), "http://%s:%u%s", host.c_str(), static_cast<unsigned int>(port), kRegisterEndpointPath);
		return std::string(url_buf);
	}

	bool ValidateRegistrationInput(
		const std::string& login_name,
		const std::string& password,
		const std::string& confirm_password,
		std::string* out_error)
	{
		const std::string trimmed_login = Trim(login_name);
		if (trimmed_login.size() < 3 || trimmed_login.size() > 10)
		{
			if (out_error != NULL) *out_error = "Usuario: use de 3 a 10 letras/numeros.";
			return false;
		}

		for (size_t i = 0; i < trimmed_login.size(); ++i)
		{
			const char ch = trimmed_login[i];
			const bool is_alpha_num = (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9');
			if (!is_alpha_num)
			{
				if (out_error != NULL) *out_error = "Usuario: apenas letras e numeros.";
				return false;
			}
		}

		if (password.size() < 3 || password.size() > 20)
		{
			if (out_error != NULL) *out_error = "Senha: use de 3 a 20 caracteres.";
			return false;
		}

		for (size_t i = 0; i < password.size(); ++i)
		{
			const unsigned char ch = static_cast<unsigned char>(password[i]);
			if (ch < 0x21 || ch > 0x7E)
			{
				if (out_error != NULL) *out_error = "Senha: sem espacos ou acentos.";
				return false;
			}
		}

		if (password != confirm_password)
		{
			if (out_error != NULL) *out_error = "As senhas nao coincidem.";
			return false;
		}

		if (out_error != NULL) out_error->clear();
		return true;
	}

	std::string BuildRegistrationJsonBody(const std::string& login_name, const std::string& password)
	{
		const std::string trimmed_login = Trim(login_name);
		return std::string("{\"loginName\":\"") + EscapeJsonString(trimmed_login)
			+ "\",\"password\":\"" + EscapeJsonString(password) + "\"}";
	}

	RegistrationResult ParseRegistrationResponse(
		int http_status,
		const std::string& response_body,
		const std::string& login_name)
	{
		RegistrationResult res;
		res.status_code = http_status;
		res.login_name = Trim(login_name);

		const std::string api_message = ExtractJsonStringField(response_body, "message");
		if (http_status == 201 || http_status == 200)
		{
			res.ok = true;
			res.message = !api_message.empty() ? api_message : "Conta criada com sucesso!";
			return res;
		}

		res.ok = false;
		if (!api_message.empty())
		{
			res.message = api_message;
			return res;
		}

		if (http_status == 409)
		{
			res.message = "Este usuario ja existe.";
		}
		else if (http_status == 429)
		{
			res.message = "Muitas tentativas. Aguarde 1 minuto.";
		}
		else if (http_status == 400)
		{
			res.message = "Dados invalidos para criar conta.";
		}
		else if (http_status == 0)
		{
			res.message = "Sem conexao com servidor de cadastro.";
		}
		else
		{
			char buf[96];
			std::snprintf(buf, sizeof(buf), "Erro ao criar conta (HTTP %d).", http_status);
			res.message = buf;
		}
		return res;
	}

	bool IsRegistrationBusy()
	{
		return g_reg_busy.load();
	}

	void ResetRegistrationState()
	{
		std::lock_guard<std::mutex> lock(g_reg_mutex);
		g_has_pending_result = false;
		g_pending_result = RegistrationResult();
	}

	bool StartRegistrationAsync(
		const std::string& fallback_host,
		const std::string& login_name,
		const std::string& password,
		const std::string& confirm_password,
		std::string* out_immediate_error)
	{
		if (g_reg_busy.load())
		{
			if (out_immediate_error != NULL) *out_immediate_error = "Aguarde a solicitacao anterior...";
			return false;
		}

		std::string validation_error;
		if (!ValidateRegistrationInput(login_name, password, confirm_password, &validation_error))
		{
			if (out_immediate_error != NULL) *out_immediate_error = validation_error;
			return false;
		}

		const std::string clean_login = Trim(login_name);
		const std::string url = BuildRegistrationUrl(fallback_host);
		const std::string body = BuildRegistrationJsonBody(clean_login, password);

		RegistrationHttpPostFn transport = NULL;
		{
			std::lock_guard<std::mutex> lock(g_reg_mutex);
			transport = g_custom_transport;
			g_has_pending_result = false;
		}

		g_reg_busy.store(true);
		if (out_immediate_error != NULL) out_immediate_error->clear();

		std::thread([url, body, clean_login, transport]() {
			int http_status = 0;
			std::string response_body;
			bool got_response = false;
			if (transport != NULL)
			{
				got_response = transport(url, body, &http_status, &response_body);
			}
#if defined(_WIN32)
			else
			{
				got_response = WinHttpPostJson(url, body, &http_status, &response_body);
			}
#endif
			const RegistrationResult result = ParseRegistrationResponse(
				got_response ? http_status : 0,
				response_body,
				clean_login);

			{
				std::lock_guard<std::mutex> lock(g_reg_mutex);
				g_pending_result = result;
				g_has_pending_result = true;
			}
			g_reg_busy.store(false);
		}).detach();

		return true;
	}

	bool PollRegistrationResult(RegistrationResult* out_result)
	{
		std::lock_guard<std::mutex> lock(g_reg_mutex);
		if (!g_has_pending_result)
		{
			return false;
		}
		if (out_result != NULL)
		{
			*out_result = g_pending_result;
		}
		g_has_pending_result = false;
		return true;
	}
}
