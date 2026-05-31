<!--Neagoe Daria Maria-->

# fractal-turtle-graphics

- [fractal-turtle-graphics](#fractal-turtle-graphics)
    - [Undo și Redo](#undo-si-redo)
    - [Grafeme fractale](#grafeme-fractale)
    - [Turtle graphics](#turtle-graphics)
    - [Font](#font)
    - [Gravură](#gravură)

## Undo si Redo

Pentru a realiza Undo și Redo am folosit o structură `history`, în care am stocat informații despre fiecare comandă undoable: *lsystem*, *ppm*, *turtle*, *font*. De asemenea, am folosit *tip* pentru a retine cărei comenzi îi corespunde fiecare stare.

Pentru a ști unde mă aflu în momentul în care vreau să aplic undo/redo am folosit variabilele *top* și *last*.

Subprogramul *commandundo* restaurează starea anterioară a comenzilor, și anume: lsystem, imagine, turtle și font dacă există. Dacă nu, afisează mesajul corespunzator.

Suprogramul *commandredo* reface starea urmatoare, dacă a existat o comandă anulată și afisează mesajele.


## Grafeme fractale

*Pentru această problemă am folosit o structură :*

- `lsystem` - reține datele necesare pentru a lucra cu un lsystem.

Variabilele load/loaded sunt pentru a ști dacă datele sunt încăracte.

Subprogramul *removenewline* șterge ultimul caracter, new line-ul dintr-un șir.

Subprogramul *freels* eliberează memoria structurii ls și le seteaza la 0, respectiv NULL.

Subprogramul *load* eliberează memoria structurii pentru a putea pune noile informații dintr-un fișier *.lsys*, deschide fișierul, citeste și pune în structură datele. La final loaded este 1, închide fișierul și returnează 1.

Subprogramul *derive* face derivarea o singură dată, ia fiecare caracter, daca exista reguli îl înlocuieste, iar dacă nu îl copiază. La final, returnează rezultatul într-un șir nou.

Subprogramul *nrderive* apelează *derive* de cate ori este nevoie, iar la fiecare pas generează un nou șir și îl eliberează pe cel vechi. La final, returnează sirul final.

Subprogramul *copy* creeaza o nouă variabilă de tip lsystem, în care pune toate informațiile din structura curentă, pentru a putea realiza operatiile de undo/redo.

Subprogramul *commandlsystem* procesează comanda lsystem, încarcand fisierul .lsys, afisează mesajul corespunzator. Deoarece comanda este undoable, se eliberează memoria si se salvează starile.

Subprogramul *commandderive* procesează comanda derive, verificand dacă este un lsystem încarcat, apoi într-un nou sir realizează derivarea și o afisează.

In main, daca se citeste mesajul LSYSTEM sau DERIVE, se apelează suprogramul, și o marcheaza ca comandă validă.


## Turtle graphics

*Pentru această problemă am folosit 2 structuri:*

- `ppm` - pentru încărcarea unei imagini PPM: dimensiunile și culoarea.

- `turtle` - pentru a reține informațiile primite la citirea comenzii: coordonatele, unghiul, pasul, orientarea și culoarea.

Subprogramul *freeppm* eliberează memoria structurii img și o initializează cu 0, respectiv NULL daca este cazul, daca nu iese din subprogram.

Subprogramul *loadppm* deschide fisierul în care se află imaginea, citeste informațiile și le pune în structură. La final, load este 1 și returnează 1.

Subprogramul *draw_pixel* desenează un pixel cu culoarea dată(R, G, B) la coordonatele x si y.

Subprogramul *draw_line* foloseste algoritmul Bresenham pentru a desena o linie: calculează directia, desenează fiecare pixel și corectează eroarea.

Subprogramul *sir* interpretează fiecare caracter din sirul lsystem și realizează instrucțiunile pentru acestea:

    - F - desenează linia

    - + - rotește la dreapta

    - - - rotește la stânga

    - [ - salvează starea

    - ] - revine la starea salvată


Subprogramul *saveppm* salvează imaginea actuală în formatul ppm și scrie informațiile.

Subprogramul *copyppm* copiază structura ppm-img într-o alta variabilă de tip ppm pentru a putea apela operatiile undo/redo.

Subprogramul *commandload* procesează comanda LOAD: încarcă imaginea, afiseaza mesajul și pune toate informațiile în *hist* pentru că comanda este undoable.

Subprogramul *commandturtle* procesează comanda TURTLE citeste și stochează toate informațiile comenzii, realizează derivarea, parcurge șirul și îl interpretează desenându-l. Fiind o comandă undoable, se salvează starea actuală în hist.

In main, daca se citeste mesajul LOAD sau TURTLE, se apelează suprogramul, și o marchează ca comanda validă.


## Font

*Pentru această problemă am folosit 2 structuri:*

- `chr` - pentru a retine informațile unui singur caracter dintr-un BDF

- `font` - pentru fisierul din comanda font: nume, numar de caractere, caracterele.

Subprogramul *freefont* eliberează memoria structurii font și o initializează cu 0, respectiv NULL.

Subprogramul *loadbitmap* retine bitmapul unui caracter din fisierul BDF.

Subprogramul *loadbdf* deschide fișierul și citeste din el:
    
    - numele fontului
    
    -numarul de caractere

    -informațiile pentru fiecare caracter(structura chr)

La final fontul este încărcat(loaded = 1) și se returnează valoarea 1.

Subprogramul *copyfont* copiază toate datele structurii pentru comanda font într-o nouă variabilă de tip font, fiind o comandă undoable.

In main, dacă se citeste mesajul FONT sau TYPE, se apelează suprogramul, și o marcheaza ca comandă validă.


## Gravură

Subprogramul *findchr* caută caracterul cu codul ASCII în font. Acesta returnează un pointer la structura caracterului(chr).

Subprogramul *hex* transformă caracterul hexazecimal în numarul corespunzător.

Subprogramul *drawglyph* desenează un caracter în imagine: parcurge bitmap-ul. Ia fiecare pereche de 4 biți, iar pentru fiecare 1 colorează pixelul.

Subprogramul *typetext* desenează un șir de caractere în imagine, luand fiecare caracter și aplicându-i functiile.

Subprogramul *bitstream* transformă toți octeții imaginii în biți.

Subprogramul *iserror* ia fiecare poziție și verifică dacă există un șir corespunzător erorilor, codificând:

    - 0010 - returnează 0

    - 1101 - returnează 1

Altfel, returnează -1.

Subprogramul *biterror* aplică eroarea pe bit:

    - dacă bitul e 1, îl setează

    - dacă bitul e 0, îl șterge

Subprogramul *bitcheck* procesează comanda bitcheck, găseste secventele cu erori, pixelul și afisează mesajul corespunzător.

In main, dacă se citeste mesajul BITCHECK, se apelează suprogramul, și o marchează ca comandă validă.