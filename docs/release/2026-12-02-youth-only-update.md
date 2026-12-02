# Società solo giovanili: aggiornamento Windows

Ponte 2000 è classificata solo giovanile, su indicazione dell’utente. Chiesina
Uzzanese resta dilettantistica con prima squadra. Il registro incluso nel setup
aggiunge i club mancanti nelle nuove carriere e riusa i nomi equivalenti già presenti.
La classificazione distingue i quattro tipi richiesti, ma non include ancora
un editor per riclassificare liberamente tutte le società.

Le categorie del profilo giovanile sono separate dalle Under dei professionisti:
Juniores U19 (impostazione provinciale), Allievi U17/U16, Giovanissimi U15/U14,
Esordienti U13/U12, Pulcini U11/U10, Primi Calci U9/U8, Piccoli Amici U7/U6.
Le coorti seguono la stagione sportiva. Le fonti FIGC datate sono nel JSON
`packaging/club-organizations/figc-2026-27.json`: questa edizione non certifica
le regole storiche di ogni anno. Nelle opzioni Gold, scheda Starter Kit, "Juniores societa giovanili" permette
Provinciali (quattro fuoriquota fino a stagione-20), Regionali senza fuoriquota
o Regionali con deroga (tre fino a stagione-19, da scegliere solo con deroga
del comitato competente). La scelta viene salvata in settings.txt, vale per
tutte le societa solo giovanili ed e letta anche nelle carriere gia avviate;
non e un regolamento distinto salvato per ciascun club. Lo svincolo resta al
cambio di stagione; i limiti di schieramento cambiano subito.
Le attività di base hanno rosa e allenamento: il motore per partite a ranghi
ridotti non è implementato. I tornei delle nuove categorie richiedono altre
società compatibili; non vengono inventate avversarie professionistiche.

Solo per il profilo giovanile: contratti annuali luglio-giugno, primo tesseramento
in corso d’anno fino al giugno corrente, rinnovi dal 1 giugno per il luglio
successivo. Al cambio di stagione gli ormai fuori categoria sono affidati alla
coda originale degli svincoli. Under professionistiche e altri club conservano
la gestione originale.

Ogni 16 giugno vengono creati otto bambini già di cinque anni, assegnati a U6
per la stagione successiva. Nomi e cognomi sono combinazioni indipendenti di
nomi esistenti della stessa nazionalità, evitando identità complete già presenti.
CA iniziale 1-10, PA casuale 1-200 (almeno CA), attributi mancanti inizializzati
dal motore originale. L’evento scrive solo nella carriera; non modifica il catalogo.
Il salvataggio contiene anno e numero creato, con checksum e compatibilità di
lettura delle carriere precedenti. Nessuna generazione retroattiva di annate saltate.
Le nuove carriere riservano 4096 identità in più per le generazioni future;
la capienza finita dei vecchi salvataggi non viene ricollocata.

Verifica: ciclo annuale simulato con il vero codice intake, giugno/rinnovi,
svincolo fuori età, PA/nomi, serializzazione completa delle estensioni della
carriera e ricompilazione Windows. Non effettuata una partita interattiva Windows.
La richiesta generale sulle qualificazioni europee della prima estate richiede
ancora dati storici completi: questo aggiornamento non la dichiara risolta.
