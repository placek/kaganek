# Kaganek

- `core.c` – rdzeń (C → wasm32, bez libc): tury, ogień, plecak, pole widzenia, światło, interfejs, malowanie pikseli
- `gen.c` – generator jaskiń, włączany do `core.c`; na górze pliku opis kolejnych kroków
- `story.c` – słownik znaków (`SG`), zagadka o czwórce (`makeTale()`, `placeCrew()`, `makePuzzle()`), notatki (`fillStory()`), mapy (`readMap()`), włączany do `core.c`
- `teren.c` – rodzaje skał i gatunki roślin: barwa, znaki i nazwy, włączany do `core.c`
- `news.c` – lista zmian, którą otwiera numer wersji, włączany do `core.c`
- `trophy.c` – arkusz zagadki, rozstrzygnięcie po wyjściu i Trofea, włączany do `core.c`
- `save.c` – zapis wyprawy: różnice wobec stanu z wejścia, ściśnięte do kilkuset–paru tysięcy znaków, włączany do `core.c`
- `VERSION` – numer wersji, który pokazują gra i instrukcja; podnosi się go przy każdej zmianie, która idzie na stronę, i dopisuje na górze `NEWS` w `news.c`, co zauważy gracz (pilnuje tego `ui-test.mjs`)
- `page.html` – powłoka: klawisze, atlasy znaków i kresek szkicu, powiększenie mapy, schematy barw; `build.sh` wkleja do niej wasm i czcionkę i tworzy `index.html`
- `manual/page.html` – instrukcja dla gracza; `build.sh` robi z niej `instrukcja.html` obok gry. Liczby w `@@NAZWA@@` pochodzą z `#define` w `core.c`, więc zmiana stałej zmienia też instrukcję. Barwy bierze ze schematu wybranego w grze (`kaganek.barwy` w pamięci przeglądarki, a gdy strona leży na dysku, z adresu). Obrazy rysuje sama: ma w środku spakowany silnik z funkcjami testowymi i ustawia nim sceny (`SCENES`). Przykład zagadki też jest z gry: `manual-test.mjs` pilnuje, żeby jego kartki brzmiały jak w `story.c` i miały jedno rozwiązanie; schematy i rysowanie znaków są wspólne z `page.html`, a wkleja je `build.sh`
- `iosevka.woff2` – podzbiór Iosevki Medium 34.9.2 (SIL OFL 1.1, zob. `iosevka-LICENSE.txt`). Każdy znak na mapie pochodzi z niej; atlas kreśli sam tylko ramki i poziom oliwy. Dobór znaków idzie za Dwarf Fortress (♠ grzyb, • kamień, ♦ kryształ, ≈ głęboka woda, Ω Artefakt, ┼ przejście, ‼ ogień). Nowy znak musi mieć w Iosevce szerokość jednego pola (inaczej atlas go utnie); trzeba go dopisać do `CHARSET` w `core.c` i dołożyć do podzbioru: `pyftsubset Iosevka-Medium.ttf --text-file=… --flavor=woff2 --layout-features=`; `font-test.mjs` wykryje brakujący
- `*-test.mjs` – testy w Node, `./test.sh` uruchamia je wszystkie naraz; każdy opisuje w pierwszej linii, czego pilnuje. `robust-test.mjs` gra losowo w oknach każdej wielkości i sprawdza, czy oszczędne malowanie daje to samo, co malowanie od zera

Budowanie: `./build.sh` (clang, wasm-ld, python3 — wszystkie z `shell.nix`, raz `direnv allow`).
Testy: `./test.sh`. Pozostałe sposoby użycia projektu wylicza `make help`.

Stan świata zmienia wyłącznie `endTurn()`. `frame(dt)` rusza tylko tym, co kosmetyczne.

## Generator

Jaskinię wyznacza para (ziarno, długość). Długość to przybliżona liczba kroków od wejścia do Artefaktu, z tolerancją 12,5%; zakres 60–2000.
To samo ziarno daje tę samą jaskinię i tę samą zagadkę, bez względu na wcześniejsze wyprawy i wersję kompilatora: dlatego `build.sh` nie używa `-ffast-math`, a poprzednika (`placeBody()`) kładzie się dopiero po fabule.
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
Fabuła jest zagadką. `makeTale()` losuje z ziarna czwórkę z imionami i płcią; każdy nosi co innego (rylec, kompas, flakoniki, młotek). Jedna osoba zawróciła (nigdy geolog ani ten z kompasem), trzy leżą w jaskini, każda przy czym innym (wypalone ognisko, kryształ, woda), i ktoś z czwórki zawalił przejście. Przy ciałach nie ma imion (`bodyDesc()`): widać przedmiot i miejsce. Notatka przy wejściu podaje tylko powód wyprawy i jedno zdanie o cesze Artefaktu.
Jedną opowieść trzymają razem dwa powody: po co tu zeszli (`tale.why`) i dlaczego ktoś zawalił przejście (`tale.aim`). Wracają w zapiskach (`K_TALE`, `taleText()`), które od wejścia w głąb układają się w zejście, spór i koniec; o zawale mówią tylko kartki leżące za nim (`past_`). Zapiski pisze ta osoba, która zawróciła, a notatki o znakach ta z rylcem, stąd końcówki rodzaju. W jednej jaskini żadna treść się nie powtarza.
Imiona łączą z przedmiotami i miejscami kartki, po jednym zdaniu zagadki na kartce (`Q_*`), wplecionym w zwykły zapisek (`SAY`), leżące tam, dokąd da się dojść bez tajnych przejść. Dokładnie jedna kłamie. Przed zawałem na trasie głównej leży złamany stempel (`O_SPLINT`), a ślad na nim (`splintDesc()`) wskazuje przedmiot sprawcy i nigdy nie kłamie. `makePuzzle()` dobiera 5–9 zdań tak, że razem ze śladem pasuje jedno przypisanie imion i jeden sprawca zawału; bez śladu albo bez którejkolwiek z prawdziwych kartek pasuje ich więcej (`spare()`). Dowód, że to wystarcza, jest w `DOWOD.md`, a `proof-test.mjs` sprawdza go dla każdego układu fabuły. `story-test.mjs` rozwiązuje każdą zagadkę sam, z mapy, śladu i treści kartek, w 240 jaskiniach.
Kłamstwo ma motyw. Kłamca (`tale.liar`) to sam sprawca albo ktoś, kto go kryje, a fałszywe zdanie zawsze sprawcę osłania (`shields()`): zaprzecza, wskazuje kogo innego, przypisuje komu innemu przedmiot ze stempla albo daje alibi. Kłamliwa kartka leży za zawałem, bo przedtem nie było po co kłamać. Tam też leży jedna prawdziwa kartka bez imion o tym, kto ma powód milczeć (`K_BOND`); pisze ją ktoś trzeci. Po przeczytaniu kartki o ludziach dziennik opisuje ślad na papierze (`HAND`), po którym poznaje się autora. `mayWrite()` pilnuje, żeby na prawdziwych kartkach nikt nie pisał o sobie jak o obcym, sprawca nie pisał o zawale, a zmarły nie opisywał kogoś, kto umarł po nim. Kartki za zawałem pisze tylko ktoś, kto tam dotarł (`inside()`): leży tam albo stamtąd zawrócił; sprawca leży po tamtej stronie, jeśli tylko jest tam miejsce. Kłamca pisze też prawdziwe kartki, ale nigdy takie, które razem obalałyby jego kłamstwo (`together()`). Zagadkę da się rozwiązać i bez śladów: motyw i pismo tylko potwierdzają wynik.
Odpowiedzi wpisuje się w arkuszu (`Z`; w dotyku: przycisk pod rozwiniętym dziennikiem), wybierając spośród imion, które padły w przeczytanych kartkach. `K` znaczy wybraną w plecaku albo ostatnio przeczytaną kartkę jako kłamliwą. Po wyjściu na światło dziennik mówi, ile odpowiedzi było trafnych i czy kłamca się zgadza.
Dziennik tylko opisuje zdarzenia i to, co gracz widzi (`say()`); nie prowadzi narracji: opowieść niosą wyłącznie notatki, napisy i ciała, a wnioski wyciąga gracz. O rzeczy pod stopami milczy: pokazuje ją stały wiersz „Pod stopami” (`feetLine()`), a `told` pilnuje tylko, żeby marsz zatrzymał się przy niej raz, a potem dopiero wtedy, gdy widać ją lepiej. Notatki o znakach, o tajnych przejściach i pozostałe zapiski nie wymieniają imion.
Zawały (`&`) leżą też od początku: przewężenie na trasie głównej i kilka przed odnogami (`gen.c`). Odgarnia się je rękami.
Trofea: każdy wyniesiony Artefakt dostaje wygląd wyliczony z ziarna i długości (`artName()`) i trafia na listę razem z tym, które odpowiedzi w zagadce były trafne (`kaganek.trofea`; układ bitów wyniku opisuje początek `trophy.c`). `marks()` pokazuje to pytanie po pytaniu, ale nie zdradza samych odpowiedzi. Trofea sprzed wersji 1.9 znają tylko ogólny wynik i taki opis zostaje przy nich. Lista tylko rośnie: przed zapisem `trophies()` w `page.html` łączy ją z tym, co już leży w przeglądarce, a powtórzona wyprawa zostawia lepszy wynik. Druga karta tego ekranu pokazuje poznane znaki.
Strony świata: `north` mówi, gdzie na ekranie jest północ; losuje ją ziarno, osobno dla każdej jaskini. Napisy i kartki podają prawdziwe strony świata (`worldDir()`), a znaki ☆ ☼ ◓ ◒ tylko je nazywają. Kompas (`needle`) leży zawsze przy jednym z ciał, nigdy przy najgłębszym. Niesiony, w świetle i nie głębiej niż pod dwiema warstwami, pokazuje strzałkę w rogu mapy (`northMark()`).
Mapy z pierwszej połowy drogi są wierne, z drugiej odbite lub obrócone. Poznane znaki trzyma przeglądarka (`kaganek.slownik`, w C `lexAll`) i też ich nie usuwa. „Pamięć znaków” na ekranie startowym decyduje, czy wyprawa zaczyna się z nimi (`lex`), czy od zera.

### Skały i rośliny

Rodzaj skały (`lith`) i gatunek rośliny (`plant`) wylicza `layTerrain()` ze skrótu ziarna i położenia, już po generatorze i poza jego losowaniem. Dlatego nowy gatunek albo barwa nie zmienia jaskiń ani zapisów, a w regułach gry nie znaczy nic. Skały leżą skośnymi, pofalowanymi warstwami, cztery rodzaje na jaskinię. Jedna kępa to jeden gatunek, a porosty wapieniolubne nie rosną na skałach kwaśnych i odwrotnie. Tajne przejście ma skałę swojej warstwy, więc z daleka nie różni się od ściany.

Barwa na ekranie to barwa rzeczy razy barwa światła, kanał po kanale (`lit_()`), z wykładnikiem 1,5 na świetle: w prawdziwym widmie płomienia czy grzyba braki są głębsze, niż pokazują trzy kanały. Tam, gdzie słabo widać, skały i gatunki zlewają się w jedno i tracą nazwy. `teren-test.mjs` sprawdza to wszystko, a także to, że żaden znak skały ani rośliny nie jest zarazem znakiem rzeczy lub napisu.

### Mapa jako szkic

Pole, na które nie pada światło, a które gracz już widział (`mem`), rysuje się jako szkic: obrys przejść, kreskowana skała i znaki rozpoznanych rzeczy (`drawnSign()`), jedną barwą i na pustym tle. `strokes()` w `core.c` dobiera kształt osobno dla każdej ćwiartki pola, z sąsiadów, które gracz widział; obrys biegnie przez środki krawędzi między dnem a skałą, a tam, gdzie sąsiad jest nieznany, urywa się. Szkic zna pole takie, jakie gracz widział ostatnio: gdy zmienia się ono poza jego wzrokiem, `unseen()` odkłada poprzedni stan do `wasT` i `wasG`. Same kreski, po cztery odmiany każdego kształtu, rysuje `strokes()` w `page.html` przy każdej zmianie powiększenia; na polu nakłada je `draw()`.
Znaleziona mapa (`sketch[]`) ma drugą rękę: cienki, niebieskawy ołówek bez kreskowania. Jej obrys zależy tylko od rysunku, więc nie zdradza, co naprawdę jest w tym miejscu. Po wyprawie (`phase>1`) światła gasną i szkic obejmuje całą jaskinię ze wszystkim, co w niej jest, także z tym, czego gracz nie znalazł: tajnymi przejściami, gazem (°), spękanym stropem, rzeczami w pnączach i pod wodą. Pominięte są tylko ogniki. Pola, których gracz nie widział, mają słabszą kreskę (`chalk()`), a `look()` opisuje każde.
Na skraju światła kreda blednie płynnie, żeby nie migała razem z płomieniem. `sketch-test.mjs` sprawdza, że obrys nie ma dziur i nie pokazuje w czasie wyprawy nic ponad to, co gracz widział, a po niej niczego nie pomija.

## Zapis i przekazywanie

Trwająca wyprawa zapisuje się sama (`kaganek.wyprawa`) i znika z zapisu, gdy się kończy. Link `#wyprawa=wersja~kod` niesie ten sam zapis z krótszym dziennikiem; otwarty trafia do osobnego miejsca (`kaganek.przekazana`), więc nie kasuje własnej wyprawy odbiorcy.
`save.c` nie zapisuje całej jaskini, tylko ziarno, długość i to, co się od wejścia zmieniło. Skrót stanu z wejścia mówi, czy gra potrafi odtworzyć tę jaskinię. Zmiana generatora, fabuły albo listy pól w `PART` i `GRID` unieważnia więc zaczęte wyprawy i rozdane linki (gra mówi to wprost); zmiana samego interfejsu nie.
Nowa zmienna, która zmienia się w trakcie wyprawy, musi trafić do `PART` albo `GRID`. `save-test.mjs` odczytuje zapis w drugim egzemplarzu gry, wykonuje w obu te same ruchy i porównuje stan.
Odczyt nie rusza ustawień, poprzednika, znaków ani trofeów urządzenia.

## Barwy

Schemat base16 (16 kolorów). Wklej YAML/JSON/Nix na ekranie początkowym przez Ctrl+V, użyj `kaganek.scheme("…")` w konsoli
albo dopisz wiersz do `SCHEMES` w `page.html`. Wszystkie kolory wyprowadza `recolor()` w `core.c`.

## Strojenie

Paliwo, zasięgi, rozmiar plecaka, progi widoczności: stałe na początku `core.c`. Kształty klocków: `SH`, przedmioty: `K`.
Częstości w jaskini: `build()` w `gen.c`. Dopiski przy nieodczytanych napisach: `TXT` (trzy poziomy głębokości i komnaty).

Ogień i woda: `BURN_MAX` (tury w ogniu na całą wyprawę; w długiej jaskini o jedną więcej na każde `BURN_LEN` kroków do Artefaktu, `burnMax()`), `AIR_MAX` (tury z rzędu pod wodą). Tajemne przejścia (`DOOR`) zamykają tylko ślepe odnogi.

Ryzyka: lampka iskrzy na rozlanym oleju (22% na turę), pnączach (9%), porostach (5%) i przy stemplu (3%); przy skręconym knocie 30% tego, nigdy zero (`endTurn()`). Kamień, którego gracz nie rozpoznał w świetle (`known`), przy wejściu na niego w ciemności daje 10% zgonu (rozbita głowa lub skręcony kark, fazy 7 i 8), a 30% potknięcia (`step()`). „?” (`odd`) pojawia się tylko na polu, na którym coś naprawdę jest. Dzikie sale (`wild()`): nierówna gwiazda z sześciu harmonicznych plus 1–2 zatoki. `risk-test.mjs` pilnuje tych liczb; boty w `walk-test` i `return-test` chodzą z zapaloną lampką i czekają, aż dopalą się ogniska od własnej lampki.
Plecak: rzecz wkłada się od góry i spada prosto, dopóki coś jej nie zatrzyma (`dropY()`). Podniesiona trafia najpierw do ręki: obracanie i przesuwanie nie zabiera czasu, a `Esc` zostawia ją na ziemi. Zabranie rzeczy ze środka sprawia, że reszta osiada (`settle()`). Warstwa to rząd nad rzeczą, w którym cokolwiek leży (`cover()`), niekoniecznie dokładnie nad nią. Od `BURY` (3) warstw rzeczy nie da się użyć, upuścić, spalić ani przełożyć, a grzyb i odłamek przestają świecić na zewnątrz. Przy trzech warstwach jej nazwa jest domysłem, przy czterech zostaje sam kształt (`bagName()`). Przysypany Artefakt nadal się liczy. Pilnuje tego `bag-test.mjs`.
Kilof i odłamek: geolog leży w każdej jaskini (`placeCrew()`). Jego kilof to litera T na 14 z 20 pól plecaka (4 na 5), więc nie mieści się razem z Artefaktem. Użyty (`R`) przy krysztale pęka i zostawia odłamek, który świeci bez końca, ale blisko (`SHARD_R`). Grzybów jest za to mniej.
Ogniki (`guideTurn()`): przy zapalonej lampce uciekają. Po ciemku najbliższy (do `GUIDE_R` pól) podpływa, a potem prowadzi do Artefaktu albo nad najbliższą głęboką wodę i czeka, gdy gracz zostaje w tyle. `extras-test.mjs` sprawdza te trzy rzeczy.

### Światło

Oczy (`eyes()`): po `ADAPT_T` turach bez płomienia widać szaro pola w zasięgu `NIGHT_R`, więc nieznany kamień przestaje grozić potknięciem. Nagły blask płomienia (od `BRIGHT`) oślepia wtedy na `BLIND_T` tur: niczego nie da się rozpoznać ani przeczytać, a kamień znów jest groźny. Zimne światło oczom nie przeszkadza.
Zasłona lampki (`X`): płomień pali się dalej i zużywa połowę oliwy, ale nie świeci, nie iskrzy i nie płoszy ogników. Zasłonięcie i odsłonięcie trwa turę, tak jak skręcenie knota (`C`) i złożenie snopu (`V`): inaczej można by za darmo zerkać pełnym światłem.
Papier przy ogniu (`paperTurn()`): leżąca kartka albo mapa spala się od ognia na swoim polu i na czterech sąsiednich, także od ogniska i pochodni; w wodzie nie. Obejrzana mapa zabiera swój rysunek. `risk-test.mjs` sprawdza oba przypadki.
Palenie kartek (`P`; w dotyku przycisk „Spal” w plecaku): kartka daje światło na `NOTE_TURNS` tur, mapa na `MAP_TURNS`. Ogień trzeba wziąć z lampki, z ognia obok albo z krzemienia. Od płonącej kartki odpala się lampkę i podpałkę (`F`). Treść przepada, a z mapą także jej zarys (`burnMap()`).
Zimne światło (`coldK`, `CL`): grzyby, kryształy, odłamek i ogniki. Tylko w nim widać część napisów (`ins[].cold`, `lit()`); przy płomieniu gasną. Wskazują najbliższe tajne przejście i to, co za nim leży (`coldDoor()`), i jak wszystkie znaki nie kłamią.
Odblaskowe kamyki (`I_GLINT`): widać je z każdej odległości w linii wzroku, jeśli tylko na gracza pada jakieś światło. Same nie świecą. Nadają się na znaczniki drogi powrotnej.
Snop (`V`, `beam`): lampka osłonięta z trzech stron świeci w stronę ostatniego kroku (`face`), w stożku `cone()`, do `BEAM_R`. Krok w ścianę obraca snop bez tury. Ogniki płoszy tylko to światło, które na nie pada (`scared()`).
Tafle miki (`mica`): prawdziwe lustra. `mirrors()` zbiera lica, na które gracz ma widok, i dopisuje do pola widzenia to, co się w nich odbija (`bounce()`, do `MIRROR_R` pól), a `reflect()` prowadzi dalej światło gracza pod tym samym kątem. Inne światła tafla tylko rozprasza, łapiąc je z `MICA_FAR` pól.
`light-test.mjs` sprawdza wszystkie te reguły.

### Strop, stemple i gaz

Knot (`C`): połowa zasięgu, 2/3 zużycia. Strop: `roofTurn()` w `core.c`, rozmieszczenie `roof()` w `gen.c`.
Stemple (`PROP`): strefa spękanego stropu, w której stoi choć jeden, nie rusza się pod krokiem (`held`, `loose()`). Spalony stempel uruchamia zawał; głazy da się odgarnąć, więc droga nigdy nie zamyka się na stałe.
Gaz (`gas`): kieszenie w ślepych odnogach (`pocket()` w `gen.c`), zawsze z dala od trasy głównej i kartek; w każdej leży flakonik i jeszcze jedna rzecz, a flakoniki na drogę liczy się bez nich. Gazu nic nie rysuje. Płomień sinieje `GAS_NEAR` pola od niego (`smell()`), po ciemku czuć go dopiero w środku. Pełny płomień podpala go od razu, krótki knot z szansą `GAS_WICK` na turę, zasłonięta lampka i zimne światło nigdy (`endTurn()`). Każdy ogień obok też go podpala, a `F` robi to z brzegu. Tak samo, bez względu na knot, działa iskra z krzemienia (`spark`). Kieszeń wypala się cała naraz (`flare()`), ale rzeczom w wodzie ogień nic nie robi. Marsz i przytrzymany klawisz same w gaz nie wejdą (`uneasy()`).
`risk-test.mjs` sprawdza stemple i gaz.
 Poprzednik: `placeBody()`.
### Artefakt

Artefakt niesiony w plecaku wpływa na: kierunek płomienia lampki, blask grzybów (`shy()`), ruch ogników (`wispTurn()`), kolejność znaków (`artShift`), swój opis (`sealLook()`).
Oprócz tego ma jedną cechę (`trait`). `pickTrait()` bierze ją ze skrótu ziarna, poza strumieniem losowym generatora, więc nie zmienia ona jaskini. Zapowiada ją zdanie w notatce przy wejściu (`HINT`), a trofeum pamięta ją w bitach od ósmego.

- `TR_HEAVY`: pod wodą tchu ubywa dwa razy szybciej, spękany strop wali się turę wcześniej, a flakonik albo grzyb tuż pod Artefaktem zostaje zmiażdżony (`crushed()`, `crush()`). Tę cechę dostają tylko jaskinie, z których da się z nią wrócić (`heavyOk`, `wayBack()` z mniejszym limitem).
- `TR_MAG`: każde podniesienie z ziemi obraca mapę losowo o ćwierć, pół albo trzy ćwierci obrotu (`spin`). Obraca się tylko widok: `VX()`, `VY()`, `WX()`, `WY()` przeliczają pola, a `go()` klawisze. Plansza, notatki i strony świata zostają. W plecaku Artefakt wprawia igłę w krążenie, a z `PULL_R` pól przyciąga ją do siebie. Podpis „północ” zmienia się wtedy na „igła” (`pulled()`).
- `TR_WARM`: podpala gaz także bez płomienia i narusza spękany strop z `HEAT_R` pól. Zapasu tur starcza na przejście odcinka. Porostów nie zapala.
- `TR_GLOW`: świeci zimno na `GLOW_R` pól, w plecaku i na ziemi.
- `TR_ODD`: ma kształt długiego L albo krzyża (`shOf()`).

Ciepło i blask tłumi przysypanie: trzy rzędy nad Artefaktem (`sealOut()`, `BURY`). Prostokąt 2×3 trzeba do tego położyć na płask i postawić na nim coś długiego. `trait-test.mjs` sprawdza każdą cechę, a `return-test.mjs` powrót z nią.

## Interfejs

Są trzy układy: szeroki ekran (`ui()` w `core.c`) oraz pionowy i poziomy (`touch.c`), dla telefonu i dla wąskiego okna na komputerze. Rządzą nimi te same zasady:

- Świeży krok (klawisz, gest, stuknięcie obok, przycisk) zawsze się wykonuje, także w ogień, pod wodę i do wyjścia. Nie ma ostrzeżeń, które go połykają, ani próśb o powtórzenie.
- Groźne sąsiednie pola opisuje `danger()`, a pokazuje stale wiersz ze strzałkami (`dangerLine()`). Tylko marsz i przytrzymany klawisz lub palec (`swipe(d,0)`) same stają przed takim polem.
- Głazy i kamień w szczelinie ustępują zwykłym krokiem (`clearWay()`): jedno naciśnięcie, tyle tur, ile trzeba. Przerywa je nowy wpis w dzienniku.
- To, co da się zrobić na miejscu, zbiera jedna lista (`actions()`): ręce `E`, ogień `F`, oliwa `O`. Każda czynność ma stałe miejsce na ekranie i nazwę tego, co zrobi.
- W plecaku zawsze coś jest wybrane, a przyciski obok mówią, co z tym zrobić (`verb()`). Nazwa czynności nie zdradza rzeczy, której nie widać. Przygaszony przycisk po naciśnięciu wyjaśnia, czemu nie działa.
- Po włożeniu, użyciu i upuszczeniu plecak zostaje otwarty; zamyka go przycisk albo krok.
- Stuknięcie albo kliknięcie dalej to marsz (`tap()`, `walk()`): najbliżej, jak się da. Staje przy każdym nowym wpisie i przy każdej nowej rzeczy. Stuknięcie w siebie podnosi to, co leży pod nogami, albo czeka turę.
- Tła są jednolite, bez gradientów: `panel()`, `button()`, `key()`.
- Interfejs stoi w świetle jaskini (`mood()` w `core.c`): jasność i barwę paneli wyznacza to, co pada na gracza. Po ciemku ekran przygasa i szarzeje, przy ogniu znaki i ramki się żarzą, a nagły blask zalewa wszystko razem z mapą i mija sam, gdy oko przywyknie. Krzemień błyska dwa razy, nigdy częściej. Cały ekran ma jedno światło, więc nie ma w nim gradientów, a po przywyknięciu tekst da się czytać w każdym świetle. Ekran początkowy i koniec wyprawy mają zwykłe barwy.
- Zawał trzęsie całym obrazem (`shake`, `quake()` w `page.html`), bliski mocniej niż daleki (`SHAKE_FAR`). Gdy w systemie włączone jest ograniczenie ruchu, nic się nie trzęsie, a blask jest ledwie zaznaczony. Oba efekty niczego nie zmieniają w regułach gry i nie blokują ruchu; pilnuje ich `mood-test.mjs`.
- Każdy przycisk ma prostą obramówkę: cienką linię w jednym kolorze. Zgłasza ją `frame_()`, a `frames()` kreśli wszystkie na końcu, więc sąsiednie przyciski mają wspólną linię, a spod okna nic nie wystaje. Lista rzeczy w plecaku i link do kodu to nie przyciski i ramek nie mają.
- Gra nie pokazuje liczb ani statystyk: tur, procentów, zajętości plecaka, wyników w punktach. Stan widać albo jest nazwany słowami. Oliwa to płyn w naczyniu (`oilJar()`), a powtórzony wpis w dzienniku pisze się od nowa zamiast dostać licznik. Cyfry zostają tylko jako klawisze rzeczy w plecaku na szerokim ekranie i w polach ekranu początkowego (ziarno, długość).

Gesty na telefonie: przesunięcie to krok, przytrzymanie opisuje pole, dwa palce powiększają i przesuwają mapę. Strzałki na ekranie włącza ustawienie „Ruch”.

Testy: `ui-test.mjs` sprawdza te zasady we wszystkich układach, `touch-test.mjs` marsz, a `TOUCH=1 node walk-test.mjs` przechodzi jaskinie układem dotykowym.

## Wydawanie

Gra to jeden samowystarczalny plik: wasm i czcionka siedzą w `index.html`, nic nie jest dociągane z sieci. Obok leży `instrukcja.html`, też samowystarczalna; gra otwiera ją klawiszem `F1`, z ekranu początkowego i z pomocy. Wysyłając grę plikiem, dołącz oba.
Działa więc pod dowolnym adresem — w podkatalogu (`/kaganek/`) i z dysku też.

`.github/workflows/pages.yml` na każdy push do `main` wchodzi do powłoki z `shell.nix`, buduje jaskinię ze źródeł,
przepuszcza ją przez `make check` i publikuje katalog `dist/` na GitHub Pages. Push z nieprzechodzącymi testami
niczego nie wydaje. Raz, ręcznie w przeglądarce: Settings → Pages → Source = „GitHub Actions”.

`index.html` w repozytorium jest wygodą (otwierasz z dysku, wysyłasz komuś plikiem); na Pages trafia ten zbudowany w CI.
Podgląd wydania lokalnie: `make site` (do `dist/`) albo `make run`.

## Odłożone pomysły

- Dym: mokre korzenie i porosty przy wodzie nie płoną, tylko dymią i na kilka tur zasłaniają widok.
