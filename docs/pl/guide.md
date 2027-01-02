# EwP Media Queue dla Windows

[English guide](../guide.md) · [Dokumentacja CLI po angielsku](../cli.md)

## Uruchomienie i język

1. [Pobierz App + 7-Zip dla Windows x64](https://github.com/Polikles/ewp-media-queue/releases/download/ewp-v1.0.0/ewp-media-queue-1.0.0-win64-app-7zip.zip) (`ewp-media-queue-1.0.0-win64-app-7zip.zip`). Ten sam plik służy do [aktualizacji programu](#przenoszenie-kolejki-między-wersjami).
2. Przy pierwszym uruchomieniu rozpakuj całe archiwum do pustego folderu z prawem zapisu. Otwórz **01 - Start EwP Media Queue.exe**. Paczka zawiera GUI, CLI, wtyczkę i bibliotekę 7-Zip. Nie musisz instalować 7-Zip, Pythona ani WSL.
3. Połącz się z internetem. Otwórz **Settings → Updates...** (po polsku **Ustawienia → Aktualizacje...**) i poczekaj na sprawdzenie wersji. Kliknij kolejno **Update yt-dlp**, **Update Deno** i **Update FFmpeg**. Za każdym razem zaczekaj na zakończenie pobierania. Program pobierze narzędzia bezpośrednio od wydawców. Razem z FFmpeg pobierze się FFprobe.
4. Zostaw domyślne ścieżki. Przed dodaniem linków lub pobieraniem z CLI sprawdź, czy obok `ewp-fetch.exe` znajdują się `yt-dlp.exe`, `deno.exe`, `ffmpeg.exe` i `ffprobe.exe`. Jeśli chcesz przenieść program, przenieś cały folder.

[Informacje o wydaniu](https://github.com/Polikles/ewp-media-queue/releases/tag/ewp-v1.0.0) · SHA-256 pliku ZIP `ca25b04a68468616573c996d0ebf5f9636459f466bc1d00f81f8653ceaa4c43d`

Pobieraj tylko materiały, do których masz prawo dostępu. To szczególnie ważne w przypadku materiałów niepublicznych. Dostęp do materiałów z ograniczeniami może wymagać logowania (tbd).

- **Zrzuty ekranu.** Przykłady pokazują dane testowe w wersji rozwojowej. Numer wersji w tytule okna może się różnić.
- **Język.** Przy pierwszym uruchomieniu zobaczysz angielski interfejs i ciemny motyw. Wybierz **Settings → Preferences... → Interface → Language → Polski**. Zamknij i ponownie uruchom program. Aby wrócić do angielskiego, wybierz **Ustawienia → Preferencje... → Interfejs → Język aplikacji → English** i uruchom program ponownie.
- **Wygląd.** W zakładce **Interfejs** możesz od razu wypróbować motyw ciemny lub jasny. Jeśli korzystasz z własnego motywu, wyłącz go, żeby zobaczyć domyślne kolory.
- **Skrót.** Umieść folder programu w docelowym miejscu i wybierz **Ustawienia → Dodaj skrót na pulpicie**. Po przeniesieniu folderu zmień nazwę starego skrótu lub usuń go przed utworzeniem nowego.

## Przygotowanie kolejki

1. Kliknij **Dodaj linki**, wklej adres przez Ctrl+V albo przeciągnij link z przeglądarki. W oknie dodawania wklej po jednym adresie HTTP(S) w wierszu, rozdziel je przecinkiem ze spacją lub kliknij **Importuj TXT...** i wskaż plik TXT.
2. Wybierz **Zapisz jako** i **Folder** dla całej dodawanej partii. Przycisk **Przeglądaj...** zmienia folder. Program zapamiętuje ostatni wybór. Przycisk **Domyślny** wskazuje systemowy folder Pobrane.
3. Dla playlisty YouTube wybierz **Sprawdź playlisty...**. Odczyt długiej listy może potrwać dłużej. Przycisk **Wstecz** przerywa sprawdzanie. Dla linku do filmu z playlisty możesz wybrać **Tylko ten film**. Możesz też wybrać **Cała playlista** lub zaznaczyć interesujące Cię filmy i kliknąć **Zaznaczone**. Każdy film trafi do osobnego wiersza w kolejce.
4. Wybierz **Dodaj do kolejki**. Program łączy się ze źródłem, żeby ustalić tytuły, formaty i dostępne rozmiary. Zaczekaj na wyniki. Pobieranie uruchomisz osobno.

![Okno dodawania dwóch przykładowych adresów z wyborem folderu, wideo i napisów](../images/pl-add.png)

### Jedna lista dla GUI i CLI

```text
# Moduł 1
https://example.org/lesson-1.mp4

  # Program pominie ten wiersz
https://example.org/lesson-2.mp4#rozdzial
```

Zastąp przykładowe adresy własnymi linkami. Program pomija puste wiersze i komentarze rozpoczynające się od `#`, również po wcięciu. Przecinek wewnątrz adresu oraz fragment, np. `#rozdzial`, pozostają częścią linku.

## Edycja pojedynczych nagrań i całych grup

Kliknij **Zapisz jako** w wierszu, aby zmienić format, albo **Folder docelowy**, aby skierować nagranie do innego katalogu. W wąskim widoku ta kolumna ma podpis **Folder**. Więcej opcji znajdziesz po kliknięciu wiersza prawym przyciskiem i wybraniu **Wybierz format**. Jeśli pozycja czeka w aktywnej kolejce lub już się pobiera, zatrzymaj najpierw tę pozycję, aby móc wprowadzić zmiany.

Zaznacz co najmniej dwa wiersze polami wyboru lub kliknięciami z Ctrl albo Shift. W panelu bocznym ustaw tylko pola do zmiany i kliknij **Zastosuj zmiany**. Przykładowo, zmiana samego folderu zachowa format każdego nagrania. **Anuluj** czyści zaznaczenie. Jeśli edycja pojedynczych wierszy jest niedostępna, włącz **Ustawienia → Preferencje... → Kolejka → Osobne opcje pobierania dla każdej pozycji**.

![Dwa zaznaczone nagrania, panel wspólnej edycji i szacowany rozmiar wyboru](../images/pl-batch.png)

- **Widok → Grupuj według folderów** pokazuje sumy dla katalogów. Kliknięcie nagłówka zwija grupę, a pole wyboru zaznacza wszystkie jej pozycje, również ukryte. Grupowanie zachowuje kolejność pobierania i eksportu.
- **Widok → Szczegóły i zmiana kolejności** otwiera tabelę, w której możesz przeciągać pozycje. **Opcje kolejki → Dodatkowe kolumny → Format** działa także w zwykłym widoku.
- **Widok → Pokaż ustawienia zaawansowane** odsłania dodatkowe opcje. Znacznik po prawej stronie etykiety w menu wskazuje aktywny wybór. Strzałka prowadzi do podmenu.

## Wybór plików

| Cel | Zapisz jako | Wynik |
| --- | --- | --- |
| Obejrzenie nagrania | **Wideo** | Film z dźwiękiem, jeśli jest dostępny |
| Przygotowanie materiału do transkrypcji | **Dźwięk (WAV)** | Plik WAV, który może zajmować dużo miejsca |
| Zachowanie oryginalnego dźwięku | **Dźwięk (najpierw oryginał)** | Kopia strumienia bez konwersji, a w razie niepowodzenia plik MP3 |
| Zapis skompresowanego dźwięku | **Dźwięk (MP3)** | MP3 o wysokiej, średniej lub niskiej jakości |
| Film i osobny plik audio | **Wideo + oryginalny dźwięk**, **Wideo + WAV** lub **Wideo + MP3** | Film z dźwiękiem i osobny plik z pierwszej ścieżki audio, np. `Lekcja.audio.wav`, w tym samym folderze |
| Zapis dostępnych napisów | **Tylko napisy** | Wybrane pliki napisów, jeśli są dostępne |

Opcja **Wideo + oryginalny dźwięk** również korzysta z konwersji do MP3 w razie problemu z kopiowaniem. Aby ustalić kontener wideo, wybierz **MP4** lub **MKV**. Przy ustawieniu **Automatyczny** może powstać WebM, nawet jeśli podczas sprawdzania pojawił się MP4. Dla kilku nagrań wybierz w panelu bocznym **Kontener wideo → MP4**.

![Okno wyboru formatu z limitem rozdzielczości, kontenerem i jakością MP3](../images/pl-format.png)

**Rozdzielczość** określa górny limit. Przy limicie 2160p nagranie dostępne maksymalnie w 1080p zachowa 1080p. Opcja **Najlepsza dostępna** daje pierwszeństwo najwyższej rozdzielczości bez sztywnego limitu. Opcja **Preferencje** korzysta z ustawienia **Ustawienia → Preferencje... → yt-dlp → Rozdzielczość**. Wartość **brak** pozostawia standardową kolejność wyboru yt-dlp. Przycisk informacji wyjaśnia działanie ustawień. **Wybór strumieni...** oraz własne argumenty formatu mogą zmienić wynik.

### Napisy i filtrowanie języków

Włącz **Zapisz pliki napisów**, aby zapisać je obok nagrania, lub wybierz **Tylko napisy**. Kliknij wiersz prawym przyciskiem i wybierz **Wybierz napisy**. Bez wskazania konkretnej ścieżki program szuka napisów w języku nagrania, najpierw przygotowanych przez autora. Jeśli wcześniej zapisano domyślny wybór, wyczyść go, aby wrócić do automatycznego dopasowania.

**Ustawienia → Filtruj listę napisów...** ogranicza listę w sekcji **Pozostałe napisy**. Zarówno `pl,en`, jak i `pl, en` pokażą dostępne napisy polskie i angielskie. Puste pole oznacza wszystkie języki. Zawsze widać napisy autora, napisy w języku nagrania oraz zaznaczone ścieżki. Filtr wpływa tylko na listę. Program nie tłumaczy materiału ani nie generuje transkrypcji. Gdy brakuje napisów, wybierz inną ścieżkę lub pobierz audio do osobnego programu.

## Pobieranie i sprawdzanie wyników

- **Równolegle** ustala limit od 1 do 10 pobrań, domyślnie 1. Przy większej partii wypróbuj dwa lub trzy. Zmniejszenie limitu nie zatrzyma trwających pobierań. W zakładce **Kolejka** możesz włączyć **Pobieraj w trakcie obróbki**. Limit sprawdzania linków działa osobno.
- Przed startem sprawdź **Pozostało** i **Miejsce na dysku...**. Suma pomija pozycje ukończone i pominięte. Program osobno podaje liczbę plików o nieznanym rozmiarze. Łączenie i konwersja mogą wymagać dodatkowego miejsca.
- Wybierz **Uruchom kolejkę** lub **Opcje kolejki → Uruchom zaznaczone**. Nagłówek pokazuje postęp bieżącej partii i liczbę aktywnych zadań. Drugi wiersz pokazuje zaznaczone aktywne nagranie lub pierwsze z pobieranych.
- **Zatrzymaj kolejkę** wstrzymuje pracę. Po restarcie kliknij **Uruchom kolejkę**, aby kontynuować. Zachowaj częściowo pobrane pliki i tę samą ścieżkę, jeśli chcesz wznowić pobieranie. Zadania z błędem wymagają ręcznego ponowienia. Szczegóły znajdziesz w **Widok → Pokaż dziennik**.

### Jak czytać postęp i rozmiar

Przy dwóch strumieniach **1/2 100%** oznacza koniec pierwszego, zwykle obrazu. **2/2 5%** to pięć procent drugiego strumienia, zwykle dźwięku. Po pobraniu obu program może jeszcze łączyć i przetwarzać pliki. Pojedynczy strumień nie wymaga numeracji. Przy własnych argumentach, zewnętrznym programie pobierającym lub wycinaniu fragmentów możesz zobaczyć tylko zwykły postęp.

Znak `~` oznacza oszacowanie. Po zweryfikowaniu pobrania rozmiar obejmuje wszystkie zarejestrowane pliki, w tym osobne audio i napisy.

Przy zapisie transmisji na żywo [szacunek na podstawie manifestu](https://github.com/yt-dlp/yt-dlp#differences-in-default-behavior) może znacznie odbiegać od wyniku. Podana przepływność bywa dużo wyższa od średniej. Program w pierwszej kolejności używa dokładnych rozmiarów pasujących strumieni. Przy zwykłym pobieraniu wideo koryguje wartość **~** na podstawie długości strumieni i szacunków z kolejnych fragmentów podawanych przez yt-dlp. Łączenie i dodatkowe pliki mogą jeszcze zmienić wynik. Korekta nie wymaga dodatkowego połączenia ze źródłem.

### Pliki na dysku i historia

Kliknij ukończony wiersz prawym przyciskiem i wybierz **Pokaż w Eksploratorze plików**. Aby usunąć wpisy z listy, użyj klawisza Delete, **Usuń ukończone pozycje** albo **Wyczyść kolejkę**. Pozostaw **Usuń pliki z dysku** odznaczone, aby zachować pliki. Przed zaznaczeniem tej opcji sprawdź wszystkie ścieżki, również do osobnego audio i napisów. Program zleca przeniesienie zweryfikowanych plików z lokalnych dysków stałych do Kosza. Po błędzie sprawdź zachowane pozycje.

Po restarcie zweryfikowane pobrania zwykle pozostają na liście ze statusem **ukończono**. Aby zachować historię, pozostaw wyłączone **Ustawienia → Preferencje... → Kolejka → Automatycznie usuwaj ukończone pozycje z kolejki (zachowaj pliki)**. Aktualizacja nie odtwarza wpisów pominiętych przez starszą wersję. Historia z importowanej kopii nie pozwala na otwieranie ani usuwanie plików z dysku.

## Przenoszenie kolejki między wersjami

| Co chcesz przenieść | Jak to zrobić |
| --- | --- |
| Linki dla innego narzędzia | **Opcje kolejki → Eksportuj linki do TXT**. Wybierz niedokończone zadania bez pominiętych, zaznaczone wiersze lub całą kolejkę. TXT zawiera tylko adresy w kolejności z programu. |
| Linki, formaty i foldery | Wyeksportuj prywatną kopię `.ewpq` zgodnie z opisem poniżej. |
| Aktualizacja z zachowaniem narzędzi i historii | Zakończ pobieranie i zamknij GUI oraz CLI. Skopiuj **cały folder programu**. Rozpakuj nowy ZIP App + 7-Zip do kopii i potwierdź zastąpienie plików. Uruchom kopię i sprawdź ścieżki narzędzi, foldery i kolejkę. Do tego czasu zachowaj oryginał. |

Jeśli chcesz przenieść samą kolejkę do innej kopii programu, najpierw [przygotuj nowy folder](#uruchomienie-i-język). Przy obu zamkniętych aplikacjach skopiuj razem `ewp-media-queue.json` i katalog `unfinished_qitems`. Zachowaj układ względnych ścieżek i częściowo pobrane pliki. Jeśli brakuje bieżących ustawień, aplikacja może skopiować lokalny `ytdlp-interface.json`, zachowując oryginał. Nie uruchamiaj dwóch wersji na tej samej kolejce.

### Kopia ustawień każdego nagrania

Aby zapisać osobną kopię kolejki, poczekaj na zakończenie sprawdzania linków i zatrzymaj pobieranie. Wybierz **Opcje kolejki → Eksportuj kopię kolejki...**. Prywatny plik `.ewpq` w formacie JSON mieści do 1000 pozycji (maksymalnie 32 MiB) w kolejności z programu. Zawiera linki, tytuły, formaty, ścieżki docelowe, własne nazwy plików, wybór strumieni, ustawienia napisów i zakresy czasu. Opcjonalne argumenty mogą zawierać dane logowania. Dodawaj je tylko wtedy, gdy są potrzebne. Chroń kopię przed dostępem osób postronnych.

W drugiej instalacji wybierz **Opcje kolejki → Importuj kopię kolejki...**. Otwórz zaufaną kopię i potwierdź liczbę pozycji. Program zachowa istniejące wpisy, pominie powtórzone adresy i dopisze nowe. Ponowne sprawdzenie niedokończonych zadań wymaga połączenia ze źródłem. Program nie zacznie sam pobierać materiałów. Błędne pozycje czekają na ręczne ponowienie. Ukończone wpisy wracają jako historia bez możliwości kasowania plików z dysku. Przed startem sprawdź foldery i ewentualne wyłączone argumenty. Kopia nie przenosi globalnych preferencji programu, cookies, narzędzi ani plików pobranych w całości lub częściowo.

## Pojedynczy adres i cykliczna partia w PowerShellu

Otwórz PowerShell w folderze programu. Polecenia `.\ewp-fetch.exe --help` i `.\ewp-fetch.exe -h` wyświetlają listę opcji, przykłady i kody zakończenia. Zapisz listę jako `queue.txt`. Pierwsze polecenie sprawdza listę bez łączenia się z siecią. Drugie pobiera partię WAV. W trzecim poleceniu zastąp przykładowy link adresem swojego nagrania.

```powershell
.\ewp-fetch.exe --batch-file .\queue.txt --plan
.\ewp-fetch.exe --batch-file .\queue.txt --mode wav --output-dir .\audio --completed-file .\wav-done.txt
.\ewp-fetch.exe "https://example.org/lekcja-1.mp4" --mode original --output-dir .\audio
```

Wybierz jeden tryb na uruchomienie, domyślnie `video`. Pozostałe to `wav`, `mp3` i `original`. Przygotuj osobny plik ukończonych adresów dla każdego formatu i folderu. Kolejne wywołanie z tym samym plikiem pominie zapisane adresy nawet po przeniesieniu plików. Aby pobrać brakujący materiał ponownie, usuń odpowiedni wiersz z listy ukończonych. Nie uruchamiaj dwóch procesów zapisujących tę samą listę.

Program wypisuje jeden obiekt JSON na pozycję. `planned` oznacza plan, `skipped` pominięcie, `completed` gotowy plik ze ścieżką `path`, a `failed` błąd. Kod zakończenia 0 oznacza powodzenie, 1 błąd co najmniej jednej pozycji, a 2 problem z wejściem, konfiguracją lub zapisem. Niepoprawny adres lub duplikat zatrzymuje partię przed pobieraniem. Po błędzie pobierania program przechodzi do kolejnego zadania. Playlisty najpierw rozwiń w GUI i wyeksportuj wybrane filmy.

## Gdy pobieranie się nie uda

**Wymagane logowanie** oznacza, że źródło wymaga logowania. **Odmowa dostępu** może wynikać z braku uprawnień. Przy **Materiał niedostępny** sprawdź adres i dostępność materiału. Przy **Limit zapytań** odczekaj przed ponowieniem. Szczegóły znajdziesz w **Widok → Pokaż dziennik**. W CLI pole `error_kind` podaje kategorię błędu, a oryginalny komunikat trafia na stderr.

## Dlaczego podczas pobierania widać wysyłanie?

Program wysyła żądania metadanych i [fragmentów materiału](https://github.com/yt-dlp/yt-dlp/blob/master/yt_dlp/downloader/fragment.py). TCP wysyła także potwierdzenia odbioru. Przykładowo przy łącznym pobieraniu 20 MB/s, 1460 bajtach danych w segmencie i jednym potwierdzeniu o długości 40 bajtów na dwa segmenty same potwierdzenia dają około 274 kB/s. Podczas testów programu obserwowaliśmy wysyłanie rzędu kilkuset kB/s. To przykład [działania TCP](https://www.rfc-editor.org/rfc/rfc5681.html#section-4.2). Wynik zależy od protokołu, wielkości pakietów, sumarycznej prędkości, VPN i sposobu pomiaru. Licznik karty sieciowej obejmuje też inne programy.

W **Monitorze zasobów** Windows (resmon.exe) otwórz kartę **Sieć**. Porównaj wysyłanie i odbieranie dla yt-dlp.exe, GUI i pozostałych procesów podczas pracy oraz po zakończeniu pobierania, sprawdzania linków i kontroli aktualizacji. Liczniki procesów mogą pomijać część ruchu widocznego na karcie sieciowej. Jeśli wysokie wysyłanie utrzymuje się w spoczynku lub widzisz nieoczekiwane adresy docelowe, warto to sprawdzić. Sama prędkość nie pozwala ustalić źródła ani treści ruchu. Zachowaj dla siebie prywatne adresy i pełne logi.

## Aktualizacje i prywatność

Przejdź do **Ustawienia → Aktualizacje...**. Opcja **Sprawdzaj przy starcie** jest domyślnie włączona. Możesz ją wyłączyć. Gwiazdka przy przycisku ustawień wskazuje dostępną aktualizację yt-dlp. Przycisk **Aktualizuj yt-dlp** instaluje nowszą wersję po kliknięciu **tylko wtedy, gdy program nie sprawdza linków ani nie pobiera materiałów z kolejki**. Przed aktualizacją zakończ zadania CLI. Program konsolowy korzysta z lokalnej kopii `yt-dlp.exe`. Upewnij się, że GUI wskazuje ten sam plik. Samą aplikację Media Queue aktualizuje się ręcznie.

Do [aktualizacji programu](#przenoszenie-kolejki-między-wersjami) użyj tej samej paczki **App + 7-Zip**. Zastąpi ona GUI, CLI, wtyczkę, dokumentację i plik `7z.dll`. Narzędzia do pobierania i przetwarzania multimediów zachowają dotychczasowe wersje. Możesz je zaktualizować osobno. Zawartość paczki opisują pliki `THIRD-PARTY.txt` i `licenses/PROVENANCE-app-7zip.json`.

FFmpeg i Deno aktualizujesz niezależnie od yt-dlp oraz samej aplikacji. Użyj przycisków w ustawieniach **dopiero po zakończeniu sprawdzania linków i pobierania**. Program porównuje rozmiar i sumę SHA-256 pobranego archiwum z danymi opublikowanymi na GitHubie. Jeżeli weryfikacja się nie powiedzie, zachowaj bieżącą wersję i spróbuj później. Program najpierw sprawdza blokady plików, a w razie późniejszego błędu wymiany próbuje przywrócić poprzedni zestaw. Jeśli pojawi się komunikat o nieudanym przywróceniu, zamknij narzędzia i sprawdź kopie w podfolderze `.ewp-update-*/previous` w katalogu narzędzi. Przed kolejną próbą sprawdź wersje FFmpeg i FFprobe.

Zmiana języka nie wpływa na CLI, surowe komunikaty yt-dlp ani dane opisowe ze źródła. Niedokończona inspekcja może ponownie połączyć się ze źródłem. Po otwarciu karty **Aktualizacje** aplikacja może sprawdzić wersje FFmpeg i Deno w GitHubie, nawet gdy wyłączysz sprawdzanie yt-dlp przy starcie. Pole tokenu możesz pozostawić puste. Jeżeli go wpiszesz, aplikacja użyje go wyłącznie w bieżącej sesji do sprawdzania FFmpeg i Deno. Wcześniejsze pliki ustawień i kopie zapasowe mogą nadal zawierać stary token. Program ignoruje dawne pole tokenu i zachowuje oryginalny plik z poprzedniej wersji.

Chroń listy TXT, ustawienia, kolejkę, logi i wyniki JSON. Adresy mogą zapewniać dostęp do materiałów niepublicznych, których możesz nie mieć prawa dalej udostępniać.
