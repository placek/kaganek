# Kaganek

- `core.c` – rdzeń (C → wasm32, bez libc): tury, ogień, plecak, pole widzenia, światło, interfejs, malowanie pikseli
- `gen.c` – generator jaskiń, włączany do `core.c`; na górze pliku opis kolejnych kroków
- `story.c` – słownik znaków (`SG`), generator fabuły (`makeTale()`, `HIST`, `DOUBT`), notatki (`fillStory()`), mapy (`readMap()`), włączany do `core.c`
- `page.html` – powłoka: klawisze, atlasy znaków, powiększenie mapy, schematy barw; `build.sh` wkleja do niej wasm i czcionkę i tworzy `index.html`
- `iosevka.woff2` – podzbiór Iosevki (SIL OFL 1.1, zob. `iosevka-LICENSE.txt`)
- `gen-test.mjs`, `walk-test.mjs` – testy generatora w Node: `./test.sh`

Budowanie: `./build.sh` (clang, wasm-ld, python3 — wszystkie z `shell.nix`, raz `direnv allow`).
Testy: `./test.sh`. Pozostałe sposoby użycia projektu wylicza `make help`.

Stan świata zmienia wyłącznie `endTurn()`. `frame(dt)` rusza tylko tym, co kosmetyczne.

## Generator

Jaskinię wyznacza para (ziarno, długość). Długość to przybliżona liczba kroków od wejścia do Artefaktu, z tolerancją 12,5%; zakres 60–2000.
Adres z `#ziarno-długość` (np. `#kaganek-200`) wypełnia ekran początkowy.

Każde wyrzeźbione pole ma właściciela (`own`), a `compat()` pilnuje, by odnogi nie zetknęły się z trasą główną w drugim miejscu.
Stąd jedna droga do Artefaktu; pętle powstają najwyżej wewnątrz ślepej odnogi albo wokół filarów.

Podgląd jaskini jako tekstu: `node gen-test.mjs show <liczba> <długość>` (po `./test.sh`).

### Co generator gwarantuje

- Do Artefaktu dochodzi się bez tajemnych przejść; zamykają one tylko ślepe odnogi. Flakoniki potrzebne na drogę nie leżą za nimi.
- Za obowiązkową przeprawą nie ma już korzeni do spalenia, a przed nią leży krzemień.
- Powrót jest możliwy z pustym plecakiem, bez oliwy i po ciemku: `wayBack()` odrzuca jaskinię, w której trzeba by być pod wodą dłużej niż `AIR_MAX-3` tur z rzędu.
- `return-test.mjs` sprawdza to prawdziwymi ruchami w silniku, także z losowych miejsc w odnogach.

### Fabuła

Znaki nigdy nie kłamią: `fact()` szuka czegoś prawdziwego w okolicy napisu, a `story-test.mjs` sprawdza każde zdanie na mapie. Podgląd tekstów jaskini: `node story-test.mjs <ziarno> <długość>`.
Fabuła jest proceduralna. `makeTale()` losuje z ziarna czwórkę z imionami i płcią (role: znaki, mapy, zapasy, skały), powód wyprawy, prowadzącego, liczbę dni i to, kto zniknął pierwszy (ten leży w jaskini). To jest prawda jaskini (`tale`). Zamiast pierwszego wpisu w dzienniku tuż przy wejściu leży notatka prowadzącego (`ENTRY`) z imionami, powodem i planem. Dalsze notatki opowiadają tę samą historię w kolejności zdarzeń (`HIST`, głębiej = później), a znaczenie znaków tłumaczy ta sama osoba własnym głosem (`SG[].note`/`alt`). Teksty mają znaczniki: `{0}`–`{3}` imię z roli, `{s}` podpis, `[m|f]` i `<k|m|f>` końcówki wg płci.
Dziennik tylko opisuje zdarzenia i to, co gracz widzi (`say()`); nie prowadzi narracji: opowieść niosą wyłącznie notatki, napisy i ciała, a wnioski wyciąga gracz.
Dokładnie jedna notatka w jaskini kłamie: albo jeden z kawałków `HIST` (twierdzi coś innego niż notatka przy wejściu lub ciało), albo kartka przy ciele (`bodyNoteBuild()`). Znaki, wskazówki o tajnych przejściach i mapy nie kłamią. `story-test.mjs` liczy twierdzenia (`t_claim`) względem prawdy (`t_fact`) w 160 jaskiniach i wymaga dokładnie jednego kłamstwa.
Mapy z pierwszej połowy drogi są wierne, z drugiej odbite lub obrócone. Poznane znaki trzyma przeglądarka (`kaganek.slownik`).

## Barwy

Schemat base16 (16 kolorów). Wklej YAML/JSON/Nix na ekranie początkowym przez Ctrl+V, użyj `kaganek.scheme("…")` w konsoli
albo dopisz wiersz do `SCHEMES` w `page.html`. Wszystkie kolory wyprowadza `recolor()` w `core.c`.

## Strojenie

Paliwo, zasięgi, rozmiar plecaka, progi widoczności: stałe na początku `core.c`. Kształty klocków: `SH`, przedmioty: `K`.
Częstości w jaskini: `build()` w `gen.c`. Dopiski przy nieodczytanych napisach: `TXT` (trzy poziomy głębokości i komnaty).

Ogień i woda: `BURN_MAX` (tury w ogniu na całą wyprawę), `AIR_MAX` (tury z rzędu pod wodą). Tajemne przejścia (`DOOR`) zamykają tylko ślepe odnogi.

Ryzyka: lampka iskrzy na rozlanym oleju (22% na turę), wysokiej trawie (9%) i trawie (5%); przy skręconym knocie 30% tego, nigdy zero (`endTurn()`). Kamień, którego gracz nie rozpoznał w świetle (`known`), przy wejściu na niego w ciemności daje 10% zgonu (rozbita głowa lub skręcony kark, fazy 7 i 8), a 30% potknięcia (`step()`). „?” (`odd`) pojawia się tylko na polu, na którym coś naprawdę jest. Dzikie sale (`wild()`): nierówna gwiazda z sześciu harmonicznych plus 1–2 zatoki. `risk-test.mjs` pilnuje tych liczb; boty w `walk-test` i `return-test` chodzą z zapaloną lampką i czekają, aż dopalą się ogniska od własnej lampki.
Kilof i odłamek: geolog leży w każdej jaskini (`placeGeo()`). Jego kilof zajmuje 14 z 20 pól plecaka, więc nie mieści się razem z Artefaktem. Użyty (`R`) przy krysztale pęka i zostawia odłamek, który świeci bez końca, ale blisko (`SHARD_R`). Grzybów jest za to mniej.
Kłamstwo można wskazać: `K` znaczy ostatnio przeczytaną kartkę (w dotyku: przycisk pod rozwiniętym dziennikiem). Po wyjściu dziennik mówi, czy trafnie.
Ogniki (`guideTurn()`): przy zapalonej lampce uciekają. Po ciemku najbliższy (do `GUIDE_R` pól) podpływa, a potem prowadzi do Artefaktu albo nad najbliższą głęboką wodę i czeka, gdy gracz zostaje w tyle. `extras-test.mjs` sprawdza te trzy rzeczy.
Knot (`C`): połowa zasięgu, 2/3 zużycia. Strop: `roofTurn()` w `core.c`, rozmieszczenie `roof()` w `gen.c`. Poprzednik: `placeBody()`, treść kartek tamże.
Artefakt niesiony w plecaku wpływa na: kierunek płomienia lampki, blask grzybów (`shy()`), ruch ogników (`wispTurn()`), kolejność znaków (`artShift`), swój opis (`sealLook()`).

## Sterowanie dotykiem (`touch.c`)

Układ włącza się, gdy głównym wskaźnikiem jest palec (`pointer: coarse`): pionowy albo poziomy, zależnie od proporcji ekranu. Komputer korzysta ze starego układu.

- Przesunięcie po mapie to krok, przytrzymanie palca po przesunięciu to dalszy marsz.
- Stuknięcie w znane pole to marsz tura po turze; staje przy każdym nowym wpisie i przy każdej nowej rzeczy. Stuknięcie w siebie to czekanie.
- Przytrzymanie opisuje pole pod palcem. Dwa palce powiększają mapę i ją przesuwają.
- Woda gasząca lampkę, głębia, ogień, spękany strop i wyjście bez Artefaktu wymagają drugiego, osobnego gestu. Marsz sam tam nie wchodzi.
- Duży przycisk pokazuje to, co da się zrobić w tym miejscu (`actions()`).
- Plecak: przeciąganie klocków, stuknięcie zaznaczonego obraca. Koszt w turach jak na komputerze.
- Strzałki na ekranie włącza ustawienie „Ruch” na ekranie startowym.

Test: `touch-test.mjs`, a `TOUCH=1 node walk-test.mjs` przechodzi jaskinie układem dotykowym.

## Wydawanie

Strona to jeden samowystarczalny plik: wasm i czcionka siedzą w `index.html`, nic nie jest dociągane z sieci.
Działa więc pod dowolnym adresem — w podkatalogu (`/kaganek/`) i z dysku też.

`.github/workflows/pages.yml` na każdy push do `main` wchodzi do powłoki z `shell.nix`, buduje jaskinię ze źródeł,
przepuszcza ją przez `make check` i publikuje katalog `dist/` na GitHub Pages. Push z nieprzechodzącymi testami
niczego nie wydaje. Raz, ręcznie w przeglądarce: Settings → Pages → Source = „GitHub Actions”.

`index.html` w repozytorium jest wygodą (otwierasz z dysku, wysyłasz komuś plikiem); na Pages trafia ten zbudowany w CI.
Podgląd wydania lokalnie: `make site` (do `dist/`) albo `make run`.

## Odłożone pomysły

- Dym: mokre korzenie i trawa przy wodzie nie płoną, tylko dymią i na kilka tur zasłaniają widok.
