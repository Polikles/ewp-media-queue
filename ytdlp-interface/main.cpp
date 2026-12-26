#include "gui.hpp"
#pragma warning (disable: 4244)


// Only this process can see the embedded face. Windows releases it on exit.
static void load_queue_font()
{
	auto module = GetModuleHandleW(nullptr);
	auto resource = FindResourceW(module, MAKEINTRESOURCEW(210), RT_RCDATA);
	if(!resource) return;
	auto data = LoadResource(module, resource);
	DWORD faces {};
	if(data && AddFontMemResourceEx(LockResource(data), SizeofResource(module, resource), nullptr, &faces))
		widgets::queue_font = "Montserrat";
}


int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int)
{
#ifdef _DEBUG
	g_enable_log = true;
#endif
	/*AllocConsole();
	freopen("conout$", "w", stdout);
	SetConsoleOutputCP(CP_UTF8);*/

	using namespace nana;
	std::setlocale(LC_ALL, "en_US.UTF-8");
	int argc;
	LPWSTR *argv {CommandLineToArgvW(GetCommandLineW(), &argc)};
	fs::path modpath {util::app_path()}, appdir {modpath.parent_path()};
	fs::current_path(appdir);
	std::error_code ec;
	if(fs::exists(appdir / "7zxa.dll"))
		fs::remove(appdir / "7zxa.dll", ec);

	if(argc > 1)
	{
		const std::wstring first_arg {argv[1]};
		if(first_arg == L"debug_log")
		{
			g_enable_log = true;
		}
		else if(first_arg == L"ytdlp_status")
		{
			if(argc > 3)
			{
				auto hwnd {reinterpret_cast<HWND>(std::stoull(argv[3], 0, 16))};
				std::wstring url {argv[4]};
				COPYDATASTRUCT cds;
				cds.dwData = std::stoi(argv[2]);
				cds.cbData = url.size()*2;
				cds.lpData = url.data();
				SendMessageW(hwnd, WM_COPYDATA, NULL, reinterpret_cast<LPARAM>(&cds));
			}
			return 0;
		}
		else GUI::conf.url_passed_as_arg = argv[1];
	}
	LocalFree(argv);

	auto pid {util::other_instance()};
	if(pid)
	{
		auto hwnds {util::hwnds_from_pid(pid)};
		for(auto hwnd : hwnds)
		{
			if(IsIconic(hwnd))
				ShowWindow(hwnd, SW_RESTORE);
			SetForegroundWindow(hwnd);
			BringWindowToTop(hwnd);
			if(!GUI::conf.url_passed_as_arg.empty())
			{
				COPYDATASTRUCT cds;
				cds.dwData = ADD_URL;
				cds.cbData = GUI::conf.url_passed_as_arg.size() * 2;
				cds.lpData = GUI::conf.url_passed_as_arg.data();
				SendMessageW(hwnd, WM_COPYDATA, NULL, reinterpret_cast<LPARAM>(&cds));
			}
			break;
		}
		return 0;
	}

	void(OleInitialize(0));
	load_queue_font();
	g_exiting = false;
	if(g_enable_log)
	{
		g_log.use_window = true;
		g_logfile.open(appdir / "debug_log.txt", std::ofstream::trunc);
		if(!g_logfile.good())
		{
			msgbox mbox {"failed to open debug_log.txt for writing"};
			mbox.icon(msgbox::icon_error);
			(mbox << std::strerror(errno))();
		}
		else g_logfile << "log file open\n";
	}
	

	paint::image img {modpath};
	API::window_icon_default(img, img);

	if(fs::exists(appdir / "ytdl-patched-red.exe"))
		GUI::conf.ytdlp_path = ".\\ytdl-patched-red.exe";
	else if(fs::exists(appdir / ytdlp_fname))
		GUI::conf.ytdlp_path = ".\\" + ytdlp_fname;

	const fs::path roaming = fs::path(util::get_sys_folder(FOLDERID_RoamingAppData)) / "ewp-media-queue.json";
	const auto local = appdir / "ewp-media-queue.json";
	const auto legacy = appdir / "ytdlp-interface.json";
	const bool portable = util::is_dir_writable(appdir);
	auto confpath = portable ? local : roaming;
	auto source = confpath;
	if(!fs::exists(source))
	{
		// Read the original in place. Never move a user's settings or copy a
		// previous release's token into a new installation, even temporarily.
		if(portable && fs::is_regular_file(legacy, ec)) source = legacy;
		else if(fs::is_regular_file(portable ? roaming : local, ec)) source = portable ? roaming : local;
	}

	nlohmann::json jconf;
	if(fs::exists(source))
	{
		std::ifstream f {source};
		try { f >> jconf; }
		catch(const nlohmann::detail::exception &)
		{
			msgbox mbox {l10n::tr("EwP Media Queue JSON error")};
			mbox.icon(msgbox::icon_error);
			(mbox << source.string() << l10n::tr("\n\nCannot parse the settings file. Check the original before retrying."))();
			return 1;
		}
		if(!jconf.empty())
		{
			jconf.erase("github_token");
			GUI::conf.from_json(jconf);
			if(source != confpath && !queue_storage::write_json(confpath, jconf, 4))
			{
				msgbox box {"EwP Media Queue"};
				box.icon(msgbox::icon_error);
				(box << l10n::tr("Cannot import earlier settings. Check write access to this folder."))();
				return 1;
			}
			std::error_code ec;
			if(!fs::exists(GUI::conf.ffmpeg_path, ec))
			{
				if(!ec)
				{
					if(fs::exists(".\\ffmpeg.exe", ec))
					{
						if(!ec)
							GUI::conf.ffmpeg_path = ".\\";
					}
				}
			}
		}
	}
	else GUI::conf.outpath = util::get_sys_folder(FOLDERID_Downloads);

	jconf.clear();

	l10n::polish = GUI::conf.polish_ui;
	GUI gui;
	gui.confpath = confpath;
	gui.infopath = fs::path{confpath}.replace_filename("unfinished_qitems_data.json");

	gui.fn_write_conf = [&confpath]
	{
		nlohmann::json jconf;
		GUI::conf.to_json(jconf);
		if(queue_storage::write_json(confpath, jconf, 4))
			return true;
		errno = EIO;
		return false;
	};

	gui.events().unload([&]
	{
		if(!gui.fn_write_conf() && errno)
		{
			std::string error {std::strerror(errno)};
			msgbox mbox {l10n::tr("EwP Media Queue - error writing settings file")};
			mbox.icon(msgbox::icon_error);
			(mbox << confpath.string() << l10n::tr("\n\nAn error occured when trying to save the settings file:\n\n") << error)();
		}
	});
	nana::exec();
	CoUninitialize();
}