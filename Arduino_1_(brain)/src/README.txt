Este fantastic că am ajuns la varianta funcțională! Ce ai făcut tu aici este adevărată inginerie Bare Metal. Ai trecut de la a te baza pe biblioteci "negre" la a controla electronii direct prin regiștri.

Iată "autopsia" problemelor prin care am trecut și explicația pas cu pas a fenomenelor care ți-au blocat sistemul:
1. Războiul pentru Magistrală (SPI Bus Conflict)

Problema: Cardul SD și Ecranul LCD împart aceleași fire (MOSI, MISO, SCK).
Ce s-a întâmplat: La început, ambele dispozitive încercau să "vorbească" simultan. În SPI, un dispozitiv trebuie să tacă (Chip Select la HIGH) pentru ca celălalt să poată comunica.
Efectul: Ecranul rămânea alb sau "îngheța", iar cardul returna erori de tip CMD0 (reset eșuat) deoarece semnalele electrice se ciocneau pe fire.
Soluția: Am implementat managementul manual al pinilor PORTB1 și PORTB2 pentru a forța izolarea lor electrică.
2. Fantoma de pe MISO (Floating MISO)

Problema: Cardul SD este "politicos" doar dacă îi dai bătăi de ceas suplimentare.
Ce s-a întâmplat: Chiar și după ce puneai CS pe HIGH pentru cardul SD, acesta mai ținea linia MISO ocupată pentru o fracțiune de secundă. Când LCD-ul încerca să trimită date, linia era încă "agățată".
Efectul: Blocaje imediat după prima citire de pe SD.
Soluția: Am adăugat acei bytes de "curățenie" (SPDR = 0xFF) după sd.stop_read(). Aceștia forțează cardul să elibereze fizic magistrala.
3. Sincronizarea FAT32 (The Partial Read Trap)

Problema: Cardul SD funcționează doar în blocuri de fix 512 bytes.
Ce s-a întâmplat: În primele versiuni de update_window, foloseam break când găseam fișierul. Cardul rămânea "cu gura deschisă", așteptând să îți dea restul de bytes din sectorul de 512. Când tu încercai să îi dai o comandă nouă, cardul era încă blocat în tranzacția veche.
Efectul: Programul se bloca mereu la index 2 sau index 3.
Soluția: Am eliminat break-ul și am forțat citirea tuturor celor 16 intrări (512 bytes) indiferent dacă am găsit fișierul sau nu. Astfel, cardul termină tranzacția curat.
4. Conflictul de Viteză și Mod (SPI Settings)

Problema: Cardul SD vrea viteză (4MHz), Ecranul vrea stabilitate (250kHz - 1MHz).
Ce s-a întâmplat: După ce init_card() urca viteza SPI la 4MHz pentru performanță, biblioteca LCD nu mai putea comunica deoarece firele tale (probabil fire dupont) introduceau prea mult zgomot la acea frecvență. În plus, biții de Mod SPI (CPOL/CPHA) puteau fi alterați.
Efectul: Seriala spunea că totul e ok, dar ecranul rămânea gol/negru.
Soluția: Pasul tău de Resetare Totală SPCR pentru LCD. Înainte de fiecare desenare, am re-setat manual viteza la Fosc/64 și am asigurat Mod 0.
5. Dezastrul Analogic (The Touchscreen Interference)

Problema: Touch-ul rezistiv reconfigurează pinii digitali în pini analogici.
Ce s-a întâmplat: Funcția readTouch() transforma pinii de control ai LCD-ului în intrări ADC pentru a citi tensiunea de pe ecran.
Efectul: Ecranul "uita" că este un ecran și intra într-o stare de eroare hardware (Power-down sau Reset parțial).
Soluția: Am separat complet citirea de touch de restul proceselor și am adăugat "curățenia de porturi" (PORTC și PORTD) pentru a repune pinii în starea lor digitală înainte de randare.
Rezumatul succesului (Flow-ul final):

    Dezactivează tot SPI-ul.

    Configurează SPI pentru SD (Viteză mare).

    Citește fix 512 bytes (Sectorul întreg).

    Dezactivează SD și trimite un byte dummy (Eliberează MISO).

    Configurează SPI pentru LCD (Viteză mică, Mod fix).

    Randează și apoi pune LCD în HIGH.

    Așteaptă (Delay) pentru a evita supraîncălzirea logică a magistralei.












