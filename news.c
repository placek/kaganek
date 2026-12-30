// KAGANEK — co nowego: lista zmian, którą otwiera numer wersji (włączane do core.c).
// Wpis dostaje każda wersja, w której gracz zauważy różnicę: krótko, co zmieniło się w grze, bez szczegółów z kodu. Najnowsza na górze; pilnuje tego ui-test.mjs.
static const struct {const char*v,*t[5];} NEWS[]={
  {"1.15",{"Instrukcja jest napisana prościej, a w rozdziale o zagadce jest przykład rozwiązany krok po kroku."}},
  {"1.14",{"Instrukcja ma te same barwy, co gra: schemat wybrany na ekranie początkowym, także wklejony własny. Obrazy rysuje na miejscu sama gra."}},
  {"1.13",{"Kłamliwa kartka ma autora i powód: ktoś osłania sprawcę zawału. Zawsze jest też kartka, która zdradza, kto ma co ukrywać.","Na kartkach o ludziach widać ślad po tym, co nosił ich autor: rylec, kompas, oliwę albo młotek. Kłamca uważa, żeby jego kartki sobie nie przeczyły.","Zagadki nie mają już zbędnych kartek. Każda jest potrzebna, żeby wskazać jedno rozwiązanie."}},
  {"1.12",{"Ściany są z różnych skał, a porosty, pnącza i korzenie mają swoje gatunki. Najedź na nie albo przytrzymaj palec, żeby poznać nazwę.","Barwy zmieniają się ze światłem: to, co widać przy lampce, przy grzybie albo krysztale wygląda inaczej.","Numer wersji otwiera tę listę."}},
  {"1.11",{"Notatki brzmią jak zapiski ludzi i w każdej jaskini składają się w jedną opowieść. Zawał ma swój powód.","Na telefonie przeczytana kartka mieści się pod plecakiem w całości."}},
  {"1.10",{"Interfejs ciemnieje, jaśnieje i zmienia barwę razem ze światłem w jaskini.","Zawał stropu trzęsie całym ekranem."}},
  {"1.9",{"Wszystkie przyciski mają obramówkę.","Trofea pokazują, które odpowiedzi w zagadce były trafne."}},
  {"1.8",{"Nowe znaki na mapie, w duchu Dwarf Fortress.","Odnośnik do kodu gry na ekranie początkowym."}},
  {"1.7",{"Każdy Artefakt ma jedną cechę, która utrudnia albo ułatwia powrót. Zapowiada ją kartka przy wejściu."}},
  {"1.6",{"Poprawki na styku ognia, wody, gazu i pamięci mapy.","Znany kamień nie grozi już potknięciem."}},
  {"1.5",{"Mapa w pamięci to teraz szkic kredą, a znalezione mapy są rysowane inną ręką.","Po wyprawie szkic pokazuje całą jaskinię."}},
  {"1.4",{"Lampkę można skupić w snop, a tafle miki odbijają światło.","W ślepych odnogach zalega gaz: ostrzega siny płomień.","Suche porosty, pnącza i drewniane stemple. Ślad na złamanym stemplu należy do zagadki."}},
  {"1.3",{"Kartki i mapy leżące obok ognia też się spalają."}},
  {"1.2",{"Kompas. Każda jaskinia ma północ gdzie indziej, a napisy i kartki mówią o prawdziwych stronach świata."}},
  {"1.1",{"To, na czym stoisz, jest opisane raz, w stałym miejscu ekranu."}},
  {"1.0",{"Wyprawa zapisuje się sama i można ją przekazać linkiem.","Trofea i poznane znaki zostają na zawsze."}}};
#define NNEWS ((int)(sizeof NEWS/sizeof*NEWS))
static void newsKey(int a){ if(a==11||a==12||a==16||a==59||a==20) newsOpen=0; else if(a==0||a==50) newsPage--; else if(a==2||a==4||a==51) newsPage++; newsPage=ci(newsPage,0,NNEWS-1); }
static void newsScreen(void){
  int w=ci(cols-2,34,64),x=(cols-w)/2,h=ci(rows-2,12,30),y=ci((rows-h)/2,0,99),end=y+h-5,line=y+3; window(x,y,w,h); text(x+2,y+1,"Co nowego",P[YELLOW]); clip1=end;
  for(int i=newsPage;i<NNEWS&&line+1<end;i++){ int n=text(x+2,line,"wersja ",P[ORANGE]); text(n,line++,NEWS[i].v,P[ORANGE]); for(int k=0;k<5&&NEWS[i].t[k];k++){ setc(x+2,line,0x2013,P[B4]); line+=wrap(x+4,line,w-6,NEWS[i].t[k],P[B5],1,999); } line++; }
  clip1=1<<20; button(x+2,y+h-4,12,3,"wróć",11,1); button(x+w-13,y+h-4,5,3,"▲",0,0); button(x+w-7,y+h-4,5,3,"▼",2,0); }
