#include "../ytdlp-interface/ui_language.cpp"
#include <cassert>

int main()
{
	using namespace l10n;
	using namespace std::literals;
	assert(!polish && tr("Settings") == "Settings"sv);
	assert(status("done") == "done");
	polish = true;
	assert(tr("Settings") == "Ustawienia"sv);
	assert(tr("Filter subtitle list...") == "Filtruj listę napisów..."sv);
	assert(tr(L"Title") == L"Tytuł"sv);
	assert(tr("undocumented") == "undocumented"sv);
	assert(status("done   ·   2:00") == "ukończono   ·   2:00");
	assert(status("2/2  6%") == "2/2  6%");
	assert(status("queued") == "w kolejce");
	polish = false;
	assert(tr(L"Title") == L"Title"sv);
}
