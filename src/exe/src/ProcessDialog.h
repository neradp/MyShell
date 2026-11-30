#pragma once

#include <restartmanager.h>
#include <ProcessPolicy.h>
#include <algorithm>

#pragma comment(lib, "Rstrtmgr.lib")

namespace Nilesoft::Shell
{
	inline void process_dialog_error(HWND owner, const wchar_t *operation, DWORD error)
	{
		std::wstring message(operation);
		message += L" (Windows error " + std::to_wstring(error) + L").";
		::MessageBoxW(owner, message.c_str(), L"Shell - Processes", MB_OK | MB_ICONERROR);
	}

	inline void refresh_shell_processes(HWND dialog)
	{
		::SetDlgItemTextW(dialog, IDC_PROCESS_HOLDERS, L"");
		std::vector<wchar_t> path(32768);
		DWORD bytes = static_cast<DWORD>(path.size() * sizeof(wchar_t));
		auto status = ::RegGetValueW(HKEY_CLASSES_ROOT,
			L"CLSID\\" CLS_ContextMenu L"\\InprocServer32", nullptr,
			RRF_RT_REG_SZ | RRF_SUBKEY_WOW6464KEY, nullptr, path.data(), &bytes);
		if(status == ERROR_FILE_NOT_FOUND || status == ERROR_PATH_NOT_FOUND)
		{
			auto length = ::GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
			if(length == 0 || length >= path.size())
			{
				process_dialog_error(dialog, L"Cannot locate shell.exe", ::GetLastError());
				return;
			}
			std::wstring dll(path.data());
			auto separator = dll.find_last_of(L'\\');
			if(separator == dll.npos)
			{
				process_dialog_error(dialog, L"Cannot locate shell.dll", ERROR_INVALID_NAME);
				return;
			}
			dll.resize(separator + 1);
			dll += L"shell.dll";
			path.assign(dll.begin(), dll.end());
			path.push_back(0);
		}
		else if(status != ERROR_SUCCESS)
		{
			process_dialog_error(dialog, L"Cannot read the registered DLL path", status);
			return;
		}

		DWORD session{};
		wchar_t session_key[CCH_RM_SESSION_KEY + 1]{};
		status = ::RmStartSession(&session, 0, session_key);
		if(status != ERROR_SUCCESS)
		{
			process_dialog_error(dialog, L"Cannot start Restart Manager", status);
			return;
		}
		struct Session
		{
			DWORD handle;
			~Session() { ::RmEndSession(handle); }
		} cleanup{session};

		LPCWSTR file = path.data();
		status = ::RmRegisterResources(session, 1, &file, 0, nullptr, 0, nullptr);
		std::vector<RM_PROCESS_INFO> processes;
		UINT count{}, needed{};
		DWORD reasons{};
		if(status == ERROR_SUCCESS)
		{
			for(int attempt = 0; attempt < 4; ++attempt)
			{
				count = static_cast<UINT>(processes.size());
				status = ::RmGetList(session, &needed, &count,
					processes.empty() ? nullptr : processes.data(), &reasons);
				if(status != ERROR_MORE_DATA || needed > 4096)
					break;
				processes.resize(needed);
			}
		}
		if(status != ERROR_SUCCESS)
		{
			process_dialog_error(dialog, L"Cannot list processes using shell.dll", status);
			return;
		}

		std::wstring text = path.data();
		text += L"\r\n\r\n";
		if(count == 0)
			text += L"No processes reported. Protected processes may not be visible.";
		for(UINT i = 0; i < count; ++i)
		{
			text += processes[i].strAppName;
			text += L" (PID " + std::to_wstring(processes[i].Process.dwProcessId) + L")\r\n";
		}
		::SetDlgItemTextW(dialog, IDC_PROCESS_HOLDERS, text.c_str());
	}

	inline INT_PTR CALLBACK process_dialog_proc(HWND dialog, UINT message, WPARAM wparam, LPARAM)
	{
		if(message == WM_INITDIALOG)
		{
			ProcessPolicy policy;
			auto status = policy.read();
			if(status != ERROR_SUCCESS)
			{
				process_dialog_error(dialog, L"Cannot read the process policy", status);
				::EndDialog(dialog, IDCANCEL);
				return TRUE;
			}
			::CheckDlgButton(dialog, IDC_PROCESS_RESTRICT, policy.restricted ? BST_CHECKED : BST_UNCHECKED);
			std::wstring text;
			for(const auto &name : policy.allowed)
				text += name + L"\r\n";
			::SendDlgItemMessageW(dialog, IDC_PROCESS_NAMES, EM_SETLIMITTEXT, 30000, 0);
			::SetDlgItemTextW(dialog, IDC_PROCESS_NAMES, text.c_str());
			refresh_shell_processes(dialog);
			return TRUE;
		}
		if(message == WM_CLOSE || (message == WM_COMMAND && LOWORD(wparam) == IDCANCEL))
		{
			::EndDialog(dialog, IDCANCEL);
			return TRUE;
		}
		if(message != WM_COMMAND)
			return FALSE;
		if(LOWORD(wparam) == IDC_PROCESS_REFRESH)
		{
			refresh_shell_processes(dialog);
			return TRUE;
		}
		if(LOWORD(wparam) == IDOK)
		{
			ProcessPolicy policy;
			policy.restricted = ::IsDlgButtonChecked(dialog, IDC_PROCESS_RESTRICT) == BST_CHECKED;
			policy.allowed.clear();
			int length = ::GetWindowTextLengthW(::GetDlgItem(dialog, IDC_PROCESS_NAMES));
			std::vector<wchar_t> buffer(static_cast<size_t>(length) + 1);
			::GetDlgItemTextW(dialog, IDC_PROCESS_NAMES, buffer.data(), length + 1);
			std::wstring text(buffer.data());
			size_t start = 0;
			while(start < text.size())
			{
				auto end = text.find(L'\n', start);
				if(end == text.npos)
					end = text.size();
				auto name = text.substr(start, end - start);
				while(!name.empty() && iswspace(name.back()))
					name.pop_back();
				auto first = name.find_first_not_of(L" \t");
				if(first != name.npos)
				{
					name.erase(0, first);
					if(!ProcessPolicy::valid_name(name))
					{
						::MessageBoxW(dialog, L"Enter executable names only, such as TOTALCMD64.EXE, one per line. Paths and wildcards are not supported.",
							L"Shell - Processes", MB_OK | MB_ICONWARNING);
						return TRUE;
					}
					auto duplicate = std::find_if(policy.allowed.begin(), policy.allowed.end(),
						[&](const auto &entry) { return _wcsicmp(entry.c_str(), name.c_str()) == 0; });
					if(duplicate == policy.allowed.end())
						policy.allowed.push_back(name);
				}
				start = end + 1;
			}
			auto status = policy.save();
			if(status != ERROR_SUCCESS)
			{
				process_dialog_error(dialog, L"Cannot save the process policy", status);
				return TRUE;
			}
			::EndDialog(dialog, IDOK);
			return TRUE;
		}
		return FALSE;
	}
}
