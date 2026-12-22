#pragma once

#include <atlbase.h>
#include <shlobj.h>
#include "output_files.hpp"

namespace recycle_bin
{
	// A recycle request alone is insufficient. Veto a Shell fallback to
	// permanent deletion, including a retry after the first operation failed.
	class guard final : public IFileOperationProgressSink
	{
		LONG references {1};
		const output_files::record file;

	public:
		bool recycled {false};
		explicit guard(const output_files::record &file) : file {file} {}

		IFACEMETHODIMP QueryInterface(REFIID id, void **out) override
		{
			if(!out) return E_POINTER;
			*out = nullptr;
			if(id != IID_IUnknown && id != __uuidof(IFileOperationProgressSink)) return E_NOINTERFACE;
			*out = static_cast<IFileOperationProgressSink *>(this);
			AddRef();
			return S_OK;
		}
		IFACEMETHODIMP_(ULONG) AddRef() override { return InterlockedIncrement(&references); }
		IFACEMETHODIMP_(ULONG) Release() override
		{
			const auto left = InterlockedDecrement(&references);
			if(!left) delete this;
			return left;
		}

		IFACEMETHODIMP PreDeleteItem(DWORD flags, IShellItem *item) override
		{
			if(!(flags & TSF_DELETE_RECYCLE_IF_POSSIBLE) || !item) return E_ABORT;
			CComHeapPtr<wchar_t> path;
			if(FAILED(item->GetDisplayName(SIGDN_FILESYSPATH, &path)) ||
				!path || _wcsicmp(path, file.path.c_str()) || !output_files::unchanged(file))
				return E_ABORT;
			return S_OK;
		}
		IFACEMETHODIMP PostDeleteItem(DWORD, IShellItem *, HRESULT result, IShellItem *in_bin) override
		{
			recycled = SUCCEEDED(result) && in_bin;
			return S_OK;
		}
		IFACEMETHODIMP StartOperations() override { return S_OK; }
		IFACEMETHODIMP FinishOperations(HRESULT) override { return S_OK; }
		IFACEMETHODIMP PreRenameItem(DWORD, IShellItem *, LPCWSTR) override { return E_ABORT; }
		IFACEMETHODIMP PostRenameItem(DWORD, IShellItem *, LPCWSTR, HRESULT, IShellItem *) override { return S_OK; }
		IFACEMETHODIMP PreMoveItem(DWORD, IShellItem *, IShellItem *, LPCWSTR) override { return E_ABORT; }
		IFACEMETHODIMP PostMoveItem(DWORD, IShellItem *, IShellItem *, LPCWSTR, HRESULT, IShellItem *) override { return S_OK; }
		IFACEMETHODIMP PreCopyItem(DWORD, IShellItem *, IShellItem *, LPCWSTR) override { return E_ABORT; }
		IFACEMETHODIMP PostCopyItem(DWORD, IShellItem *, IShellItem *, LPCWSTR, HRESULT, IShellItem *) override { return S_OK; }
		IFACEMETHODIMP PreNewItem(DWORD, IShellItem *, LPCWSTR) override { return E_ABORT; }
		IFACEMETHODIMP PostNewItem(DWORD, IShellItem *, LPCWSTR, LPCWSTR, DWORD, HRESULT, IShellItem *) override { return S_OK; }
		IFACEMETHODIMP UpdateProgress(UINT, UINT) override { return S_OK; }
		IFACEMETHODIMP ResetTimer() override { return S_OK; }
		IFACEMETHODIMP PauseTimer() override { return S_OK; }
		IFACEMETHODIMP ResumeTimer() override { return S_OK; }
	};

	// One operation per file gives each queue row an independent result.
	inline bool move(const output_files::record &file)
	{
		const auto root = file.path.root_path();
		if(root.native().size() != 3 || root.native()[1] != L':' || GetDriveTypeW(root.c_str()) != DRIVE_FIXED ||
			file.path.native().find(L':', 2) != std::wstring::npos || !output_files::unchanged(file))
			return false;

		auto status = new guard(file);
		CComPtr<IFileOperationProgressSink> sink;
		sink.Attach(status);
		CComPtr<IShellItem> item;
		CComPtr<IFileOperation> operation;
		BOOL aborted = TRUE;
		const DWORD flags = FOFX_RECYCLEONDELETE | FOFX_EARLYFAILURE | FOF_NO_CONNECTED_ELEMENTS |
			FOF_NOERRORUI | FOF_SILENT | FOF_NOCONFIRMATION;
		return SUCCEEDED(SHCreateItemFromParsingName(file.path.c_str(), nullptr, IID_PPV_ARGS(&item))) &&
			SUCCEEDED(operation.CoCreateInstance(CLSID_FileOperation, nullptr, CLSCTX_INPROC_SERVER)) &&
			SUCCEEDED(operation->SetOperationFlags(flags)) &&
			SUCCEEDED(operation->DeleteItem(item, sink)) &&
			SUCCEEDED(operation->PerformOperations()) &&
			SUCCEEDED(operation->GetAnyOperationsAborted(&aborted)) && !aborted && status->recycled;
	}
}
