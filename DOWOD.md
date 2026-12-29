# Dowód poprawności zagadki

Generator najpierw układa fabułę, a potem wybiera zdania, z których gracz ma ją odtworzyć. Prawdziwe zdania mogą jednak pasować też do innej historii.
Ten plik mówi, co trzeba sprawdzić, żeby mieć pewność, że pasuje tylko jedna. Generator (`makePuzzle()` w `story.c`) sprawdza to w każdej jaskini,
a `proof-test.mjs` powtarza sprawdzenie własnym kodem.

## Założenia

Gracz zna je z instrukcji i z tego, co widzi w jaskini:

1. Jest czworo ludzi i cztery przedmioty: rylec, kompas, flakoniki, młotek. Każdy nosi dokładnie jeden, każdy inny.
2. Jedna osoba zawróciła, trzy leżą w trzech różnych miejscach. Przy każdym ciele widać przedmiot, więc wiadomo też, czego brakuje: to nosi osoba, która zawróciła.
3. Dokładnie jedna osoba zawaliła przejście. Jeśli przed zawałem leży złamany stempel, ślad na nim mówi, jaki przedmiot nosiła.
4. Dokładnie jedna kartka o ludziach kłamie. Ciała i stempel nie kłamią nigdy.

## Pojęcia

**Historia** to para (P, f): P mówi, kto nosi który przedmiot, a f, kto zawalił przejście. Przypisań jest 4! = 24, więc historii jest 24 · 4 = 96.
Ze śladem na stemplu zostają te, w których f nosi wskazany przedmiot. Dla każdego P jest to jedna osoba, więc historii jest 24.

**Fałsz(h)** to liczba kartek, które w historii h byłyby fałszywe. Historia **pasuje**, gdy Fałsz(h) = 1, bo tyle mówi założenie 4.
**Prawda** to historia ułożona przez generator. **Rozwiązanie** to historia, która pasuje.

## Twierdzenia

**T1. Prawda zawsze pasuje.** Generator bierze jedno zdanie fałszywe w Prawdzie i same zdania w niej prawdziwe. Stąd Fałsz(Prawda) = 1. ∎

**T2. Rozwiązanie jest jedno wtedy i tylko wtedy, gdy każda inna historia ma Fałsz(h) = 0 albo Fałsz(h) ≥ 2.**
Prawda pasuje z T1. Inna historia nie pasuje dokładnie wtedy, gdy Fałsz(h) ≠ 1, czyli wynosi 0 albo co najmniej 2. ∎

Wniosek: jedno rozwiązanie wskazuje też jedną kłamliwą kartkę, bo w Prawdzie fałszywa jest tylko ona.

**T3. Gdy rozwiązanie jest jedno, prawdziwa kartka c jest potrzebna wtedy i tylko wtedy, gdy ma świadka: historię h ≠ Prawda, w której Fałsz(h) = 2 i c jest jedną z tych dwóch kartek.**
Usuńmy c. Prawda pasuje nadal, bo c nie była w niej fałszywa. W innej historii Fałsz(h) maleje o 1, jeśli c była w niej fałszywa, a inaczej się nie zmienia.
Z T2 było tam 0 albo co najmniej 2, więc 1 wychodzi tylko z 2 i tylko wtedy, gdy c była jedną z dwóch fałszywych. Świadek jest więc drugim rozwiązaniem, a bez świadka rozwiązanie nadal jest jedno. ∎

**T4. Ślad na stemplu jest potrzebny wtedy i tylko wtedy, gdy wśród wszystkich 96 historii pasuje więcej niż jedna.** Wprost z definicji. ∎

**T5. Kłamca nie przeczy sam sobie.** Istnieje historia zgodna ze stemplem, w której wszystkie kartki z jego śladem, razem z kłamstwem, są prawdziwe.
To warunek dla generatora, a nie wniosek z pozostałych: samymi kartkami kłamcy nie da się wykazać, że kłamie. `together()` sprawdza go przed każdym przypisaniem kartki kłamcy;
kartka, której nie mógł napisać nikt inny, zostaje bez śladu.

## Dlaczego sprawdzenie jest dowodem

Historii jest skończenie wiele, najwyżej 96, i generator przegląda wszystkie (`count()`). Dla danej jaskini warunki T2–T5 są więc rozstrzygnięte, a nie oszacowane z próby.

Generator nie ma wyjścia awaryjnego: losuje, aż znajdzie zagadkę spełniającą T2, T3 i T4. Musi więc zawsze istnieć co znaleźć. Warunki zależą tylko od tego, kto zawrócił (2 możliwości),
kto zawalił (4), kto kłamie (4), kto gdzie leży (6) i czy jest ślad (2). To 2 · 4 · 4 · 6 · 2 = 384 układy. `proof-test.mjs` znajduje i sprawdza zagadki w każdym z nich.

## Co sprawdza test

- Część A: wszystkie 384 układy fabuły, po kilka zagadek w każdym: T1–T4 i liczba prób.
- Część B: kilkaset gotowych jaskiń: T1–T5 na kartkach, które naprawdę w nich leżą, i to, że żadna kartka zagadki nie przepadła.

## Czego dowód nie obejmuje

- **Słów.** Dowód dotyczy zdań zapisanych w kodzie (`Q_*`). To, że tekst kartki mówi to samo, ocenia człowiek; `story-test.mjs` pilnuje tylko imion, przedmiotów i miejsc.
- **Motywu.** Kartka o tym, kto ma co ukrywać, i ślady na papierze są zgodne z fabułą, ale do rozwiązania nie są potrzebne.
- **Trudności.** Rozwiązanie istnieje i jest jedno, ale to nie znaczy, że droga do niego jest przyjemna.
- **Losu kartek.** Kartka może spłonąć, zanim gracz ją przeczyta. Wtedy, zgodnie z T3, rozwiązanie przestaje być jedno.
