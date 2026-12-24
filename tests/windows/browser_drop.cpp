// Exercise Windows OLE from a separate process, without a browser or clipboard writes.
#include <windows.h>
#include <shlobj.h>
#include <iostream>
#include <string>
#include <thread>
#include <atomic>

class source final : public IDropSource
{
	HWND window;
	bool entered = false;
	int feedback = 0;
	ULONG refs = 1;

public:
	explicit source(HWND target) : window(target) {}
	HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id, void **out) override
	{
		if(!out) return E_POINTER;
		*out = nullptr;
		if(id != IID_IUnknown && id != IID_IDropSource) return E_NOINTERFACE;
		*out = static_cast<IDropSource *>(this);
		AddRef();
		return S_OK;
	}
	ULONG STDMETHODCALLTYPE AddRef() override { return ++refs; }
	ULONG STDMETHODCALLTYPE Release() override { return --refs; }
	HRESULT STDMETHODCALLTYPE GiveFeedback(DWORD effect) override
	{
		++feedback;
		if(effect & DROPEFFECT_COPY) entered = true;
		// Wake the OLE loop as a real mouse movement would. No keyboard or
		// mouse button input is sent to any application.
		if(feedback <= 5)
		{
			POINT p {};
			if(GetCursorPos(&p) && GetAncestor(WindowFromPoint(p), GA_ROOT) == window)
				SetCursorPos(p.x + 1, p.y);
		}
		return DRAGDROP_S_USEDEFAULTCURSORS;
	}
	HRESULT STDMETHODCALLTYPE QueryContinueDrag(BOOL escape, DWORD) override
	{
		POINT cursor {};
		if(escape || feedback > 4 || !GetCursorPos(&cursor) || GetAncestor(WindowFromPoint(cursor), GA_ROOT) != window)
			return DRAGDROP_S_CANCEL;
		return entered ? DRAGDROP_S_DROP : S_OK;
	}
};

bool run(HWND target, DWORD expected_pid, CLIPFORMAT format)
{
	DWORD pid = 0;
	GetWindowThreadProcessId(target, &pid);
	wchar_t title[128] {};
	GetWindowTextW(target, title, 128);
	if(pid != expected_pid || !std::wstring(title).starts_with(L"EwP Media Queue v") ||
		!IsWindowEnabled(target)) return false;
	const wchar_t url[] = L"https://example.org/lesson?one=1&two=2#chapter";
	IDataObject *data = nullptr;
	if(FAILED(SHCreateDataObject(nullptr, 0, nullptr, nullptr, IID_PPV_ARGS(&data)))) return false;
	FORMATETC fmt {format, nullptr, DVASPECT_CONTENT, -1, TYMED_HGLOBAL};
	STGMEDIUM medium {};
	medium.tymed = TYMED_HGLOBAL;
	medium.hGlobal = GlobalAlloc(GMEM_MOVEABLE, sizeof url);
	void *memory = GlobalLock(medium.hGlobal);
	if(!memory) { ReleaseStgMedium(&medium); data->Release(); return false; }
	memcpy(memory, url, sizeof url);
	GlobalUnlock(medium.hGlobal);
	if(FAILED(data->SetData(&fmt, &medium, TRUE)))
	{
		ReleaseStgMedium(&medium);
		data->Release();
		return false;
	}

	source drag {target};
	POINT saved {}, point {180, 130};
	DWORD effect = DROPEFFECT_NONE;
	const auto clipboard = GetClipboardSequenceNumber();
	if(!GetCursorPos(&saved) || !ClientToScreen(target, &point) || !SetCursorPos(point.x, point.y))
	{
		data->Release();
		return false;
	}
	HWND origin = CreateWindowExW(WS_EX_TOOLWINDOW, L"STATIC", L"Testing OLE drop",
		WS_POPUP | WS_VISIBLE, point.x + 100, point.y + 150, 200, 36, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
	if(!origin) { data->Release(); SetCursorPos(saved.x, saved.y); return false; }
	SetForegroundWindow(origin);
	UpdateWindow(origin);
	const DWORD owner = GetCurrentThreadId();
	std::atomic_bool dragging {true};
	std::thread movement {[&]
	{
		// Native drags need a cursor movement to start. Do not send clicks.
		for(int n = 0; n < 20 && dragging; ++n)
		{
			Sleep(65);
			POINT here {};
			if(!dragging || !GetCursorPos(&here) || GetAncestor(WindowFromPoint(here), GA_ROOT) != target) break;
			SetCursorPos(point.x + 1 + (n % 2), point.y);
			PostThreadMessageW(owner, WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM(point.x, point.y));
		}
	}};
	const auto begin = GetTickCount64();
	auto result = DoDragDrop(data, &drag, DROPEFFECT_COPY | DROPEFFECT_LINK, &effect);
	auto elapsed = GetTickCount64() - begin;
	dragging = false;
	movement.join();
	DestroyWindow(origin);
	SetCursorPos(saved.x, saved.y);
	data->Release();
	std::cout << "OLE result " << std::hex << result << " effect " << effect << std::dec
		<< " in " << elapsed << " ms" << std::endl;
	return result == DRAGDROP_S_DROP && effect == DROPEFFECT_COPY &&
		GetClipboardSequenceNumber() == clipboard && elapsed < 2000;
}

int wmain(int argc, wchar_t **argv)
{
	if(argc != 4 || FAILED(OleInitialize(nullptr))) return 2;
	SetProcessDPIAware();
	const bool ok = run(reinterpret_cast<HWND>(wcstoull(argv[1], nullptr, 10)),
		wcstoul(argv[2], nullptr, 10), std::wstring(argv[3]) == L"url" ?
		RegisterClipboardFormatW(L"UniformResourceLocatorW") : CF_UNICODETEXT);
	OleUninitialize();
	return ok ? 0 : 1;
}
