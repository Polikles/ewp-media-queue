#include "gui.hpp"
#pragma warning (disable: 4244)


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

	fs::path confpath {util::get_sys_folder(FOLDERID_RoamingAppData) + L"\\ewp-media-queue.json"};
	auto appdir_confpath {appdir / "ewp-media-queue.json"};
	if(util::is_dir_writable(appdir))
	{
		// Prefer a previous portable installation in this folder only. Leave its
		// original settings untouched and never import an upstream AppData file.
		auto legacy = appdir / "ytdlp-interface.json";
		if(!fs::exists(appdir_confpath) && fs::is_regular_file(legacy, ec))
		{
			if(!fs::copy_file(legacy, appdir_confpath, ec))
			{
				msgbox box {"EwP Media Queue"};
				box.icon(msgbox::icon_error);
				(box << "Cannot copy earlier settings. Check write access to this folder.")();
				return 1;
			}
		}
		if(fs::exists(confpath) && !fs::exists(appdir_confpath))
		{
			fs::rename(confpath, appdir_confpath, ec);
			if(ec) fs::copy_file(confpath, appdir_confpath, ec);
		}
		confpath = appdir_confpath;
	}
	else if(fs::exists(appdir_confpath) && !fs::exists(confpath))
		fs::copy_file(appdir_confpath, confpath, ec);

	nlohmann::json jconf;
	if(fs::exists(confpath))
	{
		std::ifstream f {confpath};
		try { f >> jconf; }
		catch(nlohmann::detail::exception e)
		{
			msgbox mbox {"EwP Media Queue JSON error"};
			mbox.icon(msgbox::icon_error);
			(mbox << confpath.string() << "\n\nAn exception occured when trying to load the settings file:\n\n" << e.what())();
		}
		if(!jconf.empty())
		{
			GUI::conf.from_json(jconf);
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
			msgbox mbox {"EwP Media Queue - error writing settings file"};
			mbox.icon(msgbox::icon_error);
			(mbox << confpath.string() << "\n\nAn error occured when trying to save the settings file:\n\n" << error)();
		}
	});
	nana::exec();
	CoUninitialize();
}