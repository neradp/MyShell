#pragma once

#include <windows.h>
#include <string>
#include <string_view>
#include <vector>
#include <cwctype>
#include <cwchar>
#include <utility>

namespace Nilesoft::Shell
{
	struct ProcessPolicy
	{
		static constexpr const wchar_t *key_path = L"SOFTWARE\\Nilesoft\\Shell\\Processes";
		bool restricted = false;
		std::vector<std::wstring> allowed{L"TOTALCMD64.EXE", L"TOTALCMD.EXE", L"Everything.exe"};

		static bool valid_name(std::wstring_view name)
		{
			if(name.size() <= 4 || name.size() >= MAX_PATH ||
			   iswspace(name.front()) || iswspace(name.back()) ||
			   name.find_first_of(L"\\/:*?\"<>|") != name.npos)
				return false;
			for(auto character : name)
				if(character < L' ')
					return false;
			return _wcsnicmp(name.data() + name.size() - 4, L".exe", 4) == 0;
		}

		bool allows(const wchar_t *name) const
		{
			if(_wcsicmp(name, L"explorer.exe") == 0 || _wcsicmp(name, L"shell.exe") == 0)
				return true;
			if(!restricted)
				return true;
			for(const auto &entry : allowed)
				if(_wcsicmp(entry.c_str(), name) == 0)
					return true;
			return false;
		}

		LSTATUS parse(const std::vector<wchar_t> &data)
		{
			if(data.size() < 3 || data.back() != 0 || data[data.size() - 2] != 0)
				return ERROR_INVALID_DATA;
			ProcessPolicy result;
			result.allowed.clear();
			size_t offset = 0;
			while(offset < data.size() && data[offset])
			{
				size_t end = offset;
				while(end < data.size() && data[end])
					++end;
				std::wstring entry(data.data() + offset, end - offset);
				if(offset == 0)
				{
					if(entry != L"restricted" && entry != L"unrestricted")
						return ERROR_INVALID_DATA;
					result.restricted = entry == L"restricted";
				}
				else
				{
					if(!valid_name(entry))
						return ERROR_INVALID_DATA;
					result.allowed.push_back(entry);
				}
				offset = end + 1;
			}
			if(offset == 0)
				return ERROR_INVALID_DATA;
			for(; offset < data.size(); ++offset)
				if(data[offset])
					return ERROR_INVALID_DATA;
			*this = std::move(result);
			return ERROR_SUCCESS;
		}

		LSTATUS read()
		{
			HKEY key{};
			auto status = ::RegOpenKeyExW(HKEY_CURRENT_USER, key_path, 0,
				KEY_QUERY_VALUE | KEY_WOW64_64KEY, &key);
			if(status == ERROR_FILE_NOT_FOUND)
				return ERROR_SUCCESS;
			if(status != ERROR_SUCCESS)
				return status;
			DWORD type{}, bytes{};
			status = ::RegQueryValueExW(key, L"Policy", nullptr, &type, nullptr, &bytes);
			if(status == ERROR_FILE_NOT_FOUND)
			{
				::RegCloseKey(key);
				return ERROR_SUCCESS;
			}
			if(status == ERROR_SUCCESS && (type != REG_MULTI_SZ || bytes > 65536 ||
			   bytes % sizeof(wchar_t) != 0))
				status = ERROR_INVALID_DATA;
			std::vector<wchar_t> data;
			if(status == ERROR_SUCCESS)
			{
				data.resize(bytes / sizeof(wchar_t));
				status = ::RegQueryValueExW(key, L"Policy", nullptr, &type,
					reinterpret_cast<BYTE *>(data.data()), &bytes);
				if(status == ERROR_SUCCESS && type != REG_MULTI_SZ)
					status = ERROR_INVALID_DATA;
			}
			::RegCloseKey(key);
			return status == ERROR_SUCCESS ? parse(data) : status;
		}

		LSTATUS save() const
		{
			std::wstring data = restricted ? L"restricted" : L"unrestricted";
			data.push_back(0);
			for(const auto &entry : allowed)
			{
				if(!valid_name(entry))
					return ERROR_INVALID_DATA;
				data.append(entry);
				data.push_back(0);
			}
			data.push_back(0);
			if(data.size() * sizeof(wchar_t) > 65536)
				return ERROR_INVALID_DATA;
			HKEY key{};
			auto status = ::RegCreateKeyExW(HKEY_CURRENT_USER, key_path, 0, nullptr, 0,
				KEY_SET_VALUE | KEY_WOW64_64KEY, nullptr, &key, nullptr);
			if(status != ERROR_SUCCESS)
				return status;
			status = ::RegSetValueExW(key, L"Policy", 0, REG_MULTI_SZ,
				reinterpret_cast<const BYTE *>(data.data()),
				static_cast<DWORD>(data.size() * sizeof(wchar_t)));
			::RegCloseKey(key);
			return status;
		}
	};
}
