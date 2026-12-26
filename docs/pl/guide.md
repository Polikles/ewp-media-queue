# EwP Media Queue · Instrukcja użytkownika Windows

[English guide](../guide.md) · [Dokumentacja techniczna CLI po angielsku](../cli.md)

## Pierwsze uruchomienie i przeniesienie kolejki

Rozpakuj cały ZIP dla Windows x64 do folderu, w którym możesz zapisywać pliki. Zostaw razem oba programy EwP, yt-dlp, FFmpeg, FFprobe, Deno, 7z.dll i folder `queue-tools`. Uruchom `01 - Start EwP Media Queue.exe`. Do pracy nie potrzebujesz WSL, Pythona ani konta w aplikacji. Niektóre serwisy wymagają logowania. Pobieraj materiały, do których masz uprawnienia.

Aby dodać skrót na pulpicie, umieść folder programu w docelowym miejscu i wybierz **Settings → Add desktop shortcut**. Jeśli później przeniesiesz folder, zmień nazwę starego skrótu lub go usuń, a następnie utwórz nowy. Aplikacja zachowuje istniejący skrót o tej samej nazwie.

Przy zmianie wersji zamknij aplikację i zrób kopię całego folderu. Rozpakuj nowy ZIP do osobnego katalogu. Skopiuj do niego plik ustawień i folder `unfinished_qitems`. Zachowaj układ folderów, jeśli używasz ścieżek względnych. Gdy brakuje pliku `ewp-media-queue.json`, program przy pierwszym uruchomieniu skopiuje ustawienia z pliku `ytdlp-interface.json` w tym samym katalogu. Oryginał pozostanie na miejscu. Przed rozpoczęciem sprawdź ścieżkę yt-dlp, foldery docelowe i kolejkę. Nie uruchamiaj dwóch wersji na tej samej kolejce.

## Przygotowanie kolejki

1. Wybierz **Add links**, naciśnij Ctrl+V lub przeciągnij link z przeglądarki do kolejki. Podczas przeglądania opcji nadal możesz korzystać z przeglądarki. Wklej adresy HTTP(S) albo kliknij **Import TXT...**, aby dopisać do edytora listę w UTF-8. Sprawdź zgłoszone błędy i duplikaty. Poniższe adresy są przykładowe.
2. Wybierz format w polu **Output** i katalog docelowy. Program pamięta ostatni folder. **Browse...** pozwala go zmienić, a **Default** wskazuje systemowy folder Pobrane. Kliknij **Add to queue**.
3. Dla playlisty YouTube wybierz **Review playlists...**. Podczas odczytu listy widać komunikat **Please wait**. Przycisk **Back** przerywa odczyt. Opcja **This video only** dotyczy filmu z linku. **Entire playlist** dodaje dostępne pozycje. Możesz też zaznaczyć kilka filmów i wybrać **Use selected**. Każdy dostaje osobny wiersz.
4. Kliknij pole **Output** w wierszu, aby wybrać audio, wideo, limit rozdzielczości, napisy lub film z dodatkowym plikiem audio. Kliknij **Destination**, aby zmienić folder. Zaznacz kilka wierszy polami wyboru lub kliknięciami z Ctrl albo Shift. W panelu bocznym ustaw tylko pola do zmiany i wybierz **Apply changes**. Sam limit wysokości dotyczy tylko wideo. **Cancel** czyści zaznaczenie. W preferencjach pozostaw włączone **Each queue item has its own download options**.
5. Sprawdź sumę w **Remaining** i miejsce na dyskach w **Disk space...**. Program osobno oznacza brakujące oszacowania. Łączenie strumieni i konwersja mogą wymagać dodatkowego miejsca na pliki tymczasowe.

**View → Group by folder** grupuje zadania bez zmiany kolejności pobierania i eksportu TXT. Kliknij nagłówek folderu, żeby go zwinąć, lub pole wyboru, żeby zaznaczyć grupę. **View → Show advanced settings** odsłania dodatkowe opcje pod kolejką. **View → Detailed columns and reordering** otwiera tabelę techniczną z możliwością przeciągania pozycji. Ustawienia aplikacji są w **Settings → Preferences...**. Gwiazdka przy Settings oznacza dostępną aktualizację yt-dlp.

```text
# Moduł 1
https://example.org/lekcja-1.mp4

  # Cały ten wiersz zostanie pominięty, https://example.org/pomin.mp4
https://example.org/lekcja-2.mp4#rozdzial
```

Program pomija puste wiersze i komentarze rozpoczynające się od `#`, również po wcięciu. Adresy w tym samym wierszu rozdzielaj przecinkiem ze spacją. Przecinek bez spacji i fragment po `#` w adresie pozostają jego częścią.

W **Queue actions → Export links to TXT** wybierz niezakończone zadania bez pominiętych, zaznaczone wiersze albo całą kolejkę. Plik zawiera po jednym adresie na wiersz, w kolejności z programu. Wybrane filmy z playlisty zachowują osobne adresy. Ustawienia formatów i folderów pozostają w GUI.

## Przenoszenie kolejki między wersjami

Przy aktualizacji wersji portable zamknij aplikację, skopiuj **cały folder programu** i rozpakuj pasującą paczkę `-app-only.zip` do kopii. Uruchom program z kopii. W ten sposób zachowasz narzędzia, ustawienia i niedokończoną kolejkę. Mniejsza paczka wymaga już zainstalowanych narzędzi. Zachowaj oryginalny folder do czasu sprawdzenia nowej wersji. Przed przełączeniem wersji zamknij obie aplikacje.

Aby zapisać osobną kopię kolejki, poczekaj na zakończenie sprawdzania linków i zatrzymaj pobieranie. Wybierz **Queue actions → Export queue backup...**. Prywatny plik `.ewpq` w formacie JSON mieści do 1000 pozycji (maksymalnie 32 MiB) w kolejności z programu. Zawiera linki, tytuły, formaty, ścieżki docelowe, własne nazwy plików, wybór strumieni, ustawienia napisów i zakresy czasu. Opcjonalne argumenty mogą zawierać dane logowania. Dodawaj je tylko wtedy, gdy są potrzebne. Chroń kopię przed dostępem osób postronnych.

W drugiej instalacji wybierz **Queue actions → Import queue backup...**. Otwórz zaufaną kopię i potwierdź liczbę pozycji. Program zachowa istniejące wpisy, pominie powtórzone adresy i dopisze nowe. Ponowne sprawdzenie niedokończonych zadań wymaga połączenia ze źródłem. Program nie zacznie sam pobierać materiałów. Błędne pozycje czekają na ręczne ponowienie. Ukończone wpisy wracają jako historia bez możliwości kasowania plików z dysku. Przed startem sprawdź foldery i ewentualne wyłączone argumenty. Kopia nie przenosi globalnych preferencji programu, cookies, narzędzi ani plików pobranych w całości lub częściowo.

## Pobieranie i pliki

- **Parallel** zmienia ten sam limit co **Preferences → Queuing**. Domyślnie program pobiera jeden materiał. Przy dużej kolejce zacznij od dwóch lub trzech. Obniżenie limitu pozwala trwającym transferom się zakończyć. W zależności od ustawień przetwarzanie może się pokrywać z kolejnymi pobraniami. Uruchomienie jednej zaznaczonej pozycji pobiera tylko ją.
- **In progress** podaje liczbę przetworzonych zadań w bieżącej partii oraz liczbę aktywnych. Niżej widać numer i tytuł wybranego aktywnego zadania lub pierwszego trwającego transferu oraz etap albo procent postępu. Oddzielne strumienie mogą mieć własne wskaźniki. Sprawdź wiersze pod kątem błędów.
- **Size** oznacza oszacowania znakiem `~`. Gdy brakuje rozmiaru, program może wykorzystać czas trwania i bitrate. Po zweryfikowaniu pobrania pokazuje sumę rozmiarów zapisanych plików, w tym osobnego audio i napisów. **Remaining** pomija pozycje pobrane i pominięte.

- Po wybraniu **Add to queue** zobaczysz wiersze ze statusem **Inspecting**. Kliknij wiersz prawym przyciskiem i włącz **Extra columns → Format**, aby zobaczyć format pliku w zwykłym widoku kolejki.
- W **Select formats** wybierz MP4, MKV lub Automatic. W polu **Max height** opcja **Preferences** stosuje ustawienia programu, a **Best available** pomija preferowany limit wysokości. W **Settings → Preferences... → yt-dlp → Preferred resolution** wybierz **Best available**, aby nadać priorytet najwyższej dostępnej rozdzielczości, lub **none**, aby zachować standardową kolejność wyboru yt-dlp. Przy limicie 2160p film dostępny maksymalnie w 1080p zachowa 1080p. Poszczególne strumienie można wybrać w **Advanced streams...**, jeśli są dostępne. Własne argumenty wyboru formatu mogą zmienić wynik.
- **Video + original audio**, **Video + WAV** i **Video + MP3** zapisują film z dźwiękiem i osobny plik z pierwszej ścieżki audio, np. `Lekcja.audio.wav`, w tym samym folderze. Pierwsza opcja próbuje skopiować dźwięk bez konwersji, a w razie niepowodzenia tworzy MP3. Przy kodowaniu MP3 można wybrać jakość High, Medium lub Low. Przed usunięciem z dysku sprawdź oba pliki.
- **Video** pobiera obraz i dźwięk. **Audio (original first)** próbuje zachować oryginalny strumień audio. Gdy nie da się go skopiować, program konwertuje dźwięk do MP3. Do wyboru są również **Audio (WAV)** i **Audio (MP3)**.
- **Subtitles only** pobiera same napisy. **Save subtitle files** dodaje je do pobieranego materiału. Domyślnie program szuka napisów w języku nagrania, najpierw przygotowanych przez autora. Aby zmienić wybór, kliknij wiersz prawym przyciskiem i wybierz **Select subtitles**. Pierwsza grupa zawiera napisy od autora i w języku nagrania. Aby ograniczyć drugą grupę, wpisz kody, np. `pl, en`, w **Settings → Subtitle languages...**. Puste pole pokazuje wszystkie języki. Zaznaczone ścieżki pozostają widoczne. Dostępne są wyłącznie napisy ze źródła.
- Kliknij **Start queue** lub **Queue actions → Start selected**. **Stop queue** zatrzymuje pracę. Po ponownym otwarciu niezakończone zadania czekają na start. Nieudane pobrania ponawiasz ręcznie. Szczegóły znajdziesz w **Show output**.
- Kliknij ukończony wiersz prawym przyciskiem i wybierz **Show in File Explorer**. Do usuwania z kolejki służą Delete, **Remove completed items** i **Clear queue**. Domyślnie pliki pozostają na dysku. Zaznaczenie **Delete files from disk** zleca przeniesienie zweryfikowanych plików z lokalnego dysku stałego do Kosza. Po błędzie sprawdź zachowane wiersze.

### Zachowanie historii i wybór kontenera

Po ponownym uruchomieniu programu zweryfikowane pobrania pozostają na liście ze statusem **done** i ostatnim zmierzonym rozmiarem. **Show in File Explorer** korzysta z lokalnego zapisu plików. Aby zachować wiersze, pozostaw wyłączoną opcję **Settings → Preferences... → Queuing → Automatically remove completed queue entries (always keep files)**. Starsze wersje mogły pominąć ukończone pozycje przy zamykaniu. Aktualizacja nie przeszukuje dysku w celu ich odtworzenia. Historia zaimportowana z kopii kolejki nie daje uprawnień do otwierania ani usuwania plików na dysku.

**Auto** oznacza, że o kontenerze decyduje yt-dlp. Nawet gdy podczas sprawdzania linku pojawił się MP4, może powstać WebM. Aby wybrać MP4 dla kilku filmów, zaznacz edytowalne pozycje, w panelu bocznym ustaw **Video container → MP4** i kliknij **Apply changes**. Osobno sprawdź ręcznie wybrane strumienie i własne argumenty formatu. Jeżeli pozycja czeka na wolne miejsce w aktywnej kolejce lub już się pobiera, zatrzymaj ją w menu prawego przycisku i ponownie wybierz **Select formats**.

### Jak czytać postęp i rozmiar

Przy dwóch strumieniach **1/2 100%** oznacza koniec pierwszego, zwykle obrazu. **2/2 5%** to pięć procent drugiego strumienia, zwykle dźwięku. Po pobraniu obu program może jeszcze łączyć i przetwarzać pliki. Pojedynczy strumień nie wymaga numeracji. Przy własnych argumentach, zewnętrznym programie pobierającym lub wycinaniu fragmentów możesz zobaczyć tylko zwykły postęp.

Przy zapisie transmisji na żywo [szacunek na podstawie manifestu](https://github.com/yt-dlp/yt-dlp#differences-in-default-behavior) może znacznie odbiegać od wyniku. Podana przepływność bywa dużo wyższa od średniej. Program w pierwszej kolejności używa dokładnych rozmiarów pasujących strumieni. Przy zwykłym pobieraniu wideo koryguje wartość **~** na podstawie długości strumieni i szacunków z kolejnych fragmentów podawanych przez yt-dlp. Łączenie i dodatkowe pliki mogą jeszcze zmienić wynik. Korekta nie wymaga dodatkowego połączenia ze źródłem.

## Pojedynczy adres i cykliczna partia w PowerShellu

Otwórz PowerShell w folderze programu. Polecenia `.\ewp-fetch.exe --help` i `.\ewp-fetch.exe -h` wyświetlają listę opcji, przykłady i kody zakończenia. Zapisz listę jako `queue.txt`. Pierwsze polecenie sprawdza listę bez łączenia się z siecią. Drugie pobiera partię WAV. Trzecie pokazuje pobranie dźwięku z jednego adresu.

```powershell
.\ewp-fetch.exe --batch-file .\queue.txt --plan
.\ewp-fetch.exe --batch-file .\queue.txt --mode wav --output-dir .\audio --completed-file .\wav-done.txt
.\ewp-fetch.exe "https://example.org/lekcja-1.mp4" --mode original --output-dir .\audio
```

Wybierz jeden tryb na uruchomienie, domyślnie `video`. Pozostałe to `wav`, `mp3` i `original`. Przygotuj osobny plik ukończonych adresów dla każdego formatu i folderu. Kolejne wywołanie z tym samym plikiem pominie zapisane adresy nawet po przeniesieniu plików. Aby pobrać brakujący materiał ponownie, usuń odpowiedni wiersz z listy ukończonych. Nie uruchamiaj dwóch procesów zapisujących tę samą listę.

Program wypisuje jeden obiekt JSON na pozycję. `planned` oznacza plan, `skipped` pominięcie, `completed` gotowy plik ze ścieżką `path`, a `failed` błąd. Kod zakończenia 0 oznacza powodzenie, 1 błąd co najmniej jednej pozycji, a 2 problem z wejściem, konfiguracją lub zapisem. Niepoprawny adres lub duplikat zatrzymuje partię przed pobieraniem. Po błędzie pobierania program przechodzi do kolejnego zadania. Playlisty najpierw rozwiń w GUI i wyeksportuj wybrane filmy.

## Gdy pobieranie się nie uda

**Sign-in required** oznacza, że źródło wymaga logowania. **Access denied** może wynikać z braku uprawnień. Przy **Unavailable** sprawdź adres i dostępność materiału. Przy **Rate limited** odczekaj przed ponowieniem. Szczegóły znajdziesz w **Show output**. W CLI pole `error_kind` podaje kategorię błędu, a oryginalny komunikat trafia na stderr.

## Dlaczego podczas pobierania widać wysyłanie?

Program wysyła żądania metadanych i [fragmentów materiału](https://github.com/yt-dlp/yt-dlp/blob/master/yt_dlp/downloader/fragment.py). TCP wysyła także potwierdzenia odbioru. Przykładowo przy łącznym pobieraniu 20 MB/s, 1460 bajtach danych w segmencie i jednym potwierdzeniu o długości 40 bajtów na dwa segmenty same potwierdzenia dają około 274 kB/s. To przykład [działania TCP](https://www.rfc-editor.org/rfc/rfc5681.html#section-4.2). Wynik zależy od protokołu, wielkości pakietów, sumarycznej prędkości, VPN i sposobu pomiaru. Licznik karty sieciowej obejmuje też inne programy.

W **Monitorze zasobów** Windows (resmon.exe) otwórz kartę **Sieć**. Porównaj wysyłanie i odbieranie dla yt-dlp.exe, GUI i pozostałych procesów podczas pracy oraz po zakończeniu pobierania, sprawdzania linków i kontroli aktualizacji. Liczniki procesów mogą pomijać część ruchu widocznego na karcie sieciowej. Jeśli wysokie wysyłanie utrzymuje się w spoczynku lub widzisz nieoczekiwane adresy docelowe, warto to sprawdzić. Sama prędkość nie pozwala ustalić źródła ani treści ruchu. Zachowaj dla siebie prywatne adresy i pełne logi.

## Aktualizacje i prywatność

Przejdź do **Settings → Updates...**. Możesz wyłączyć sprawdzanie przy starcie. **Update yt-dlp** instaluje nowszą wersję po kliknięciu, gdy aplikacja nie sprawdza ani nie pobiera materiałów. Wcześniej zakończ zadania CLI. Program konsolowy korzysta z sąsiedniego `yt-dlp.exe`. Upewnij się, że GUI wskazuje ten sam plik. Samą aplikację aktualizujesz ręcznie.

Ikony kolejki są lokalne. Przywracanie sprawdzonych zadań nie pobiera ikon. Niedokończona inspekcja może ponownie połączyć się ze źródłem. Po otwarciu **Updater** aplikacja może sprawdzić wersje FFmpeg i Deno w GitHubie, nawet gdy wyłączysz sprawdzanie yt-dlp przy starcie. Pole tokenu możesz pozostawić puste. Jeżeli go wpiszesz, aplikacja użyje go wyłącznie w bieżącej sesji do sprawdzania FFmpeg i Deno. Wcześniejsze pliki ustawień i kopie zapasowe mogą nadal zawierać stary token. Program ignoruje dawne pole tokenu i zachowuje oryginalny plik z poprzedniej wersji.

Chroń listy TXT, ustawienia, kolejkę, logi i wyniki JSON. Adresy mogą zapewniać dostęp do materiałów niepublicznych. Za transkrypcję i dalsze przetwarzanie odpowiada osobny program.
