# Gold 2.16 — database storici e data 1900–2026

> For a fresh installation or an update, use the [complete Gold Edition 3.1 installer](../../downloads/README.md). The material below documents an earlier release.

[Scarica il setup Windows x64](https://github.com/matteolf/cm0102/raw/refs/tags/v2.0.16/downloads/Gold-Update-2.16-Historical-Databases-x64-Setup.exe).

Richiede **Gold 2.15**. Chiudi il gioco, installa nella stessa cartella e avvia
**Avvia Gold Edition.lnk**. Nelle impostazioni deve comparire **2.16**.
Ogni aggiornamento mantiene il proprio installer: questo non sostituisce
l'installazione dei file distribuiti con 2.15.

## Modifiche

- Scelta unica di giorno, mese e anno **1900–2026**, con pulsanti anno ±1 e ±10.
  Rimossa la riga iniziale stagione/cambio regole; preferenze esistenti conservate.
- Database 1965/66, **1970/71**, 1984/85, 1993/94 e 1998/99 integrati con
  giocatori e staff, mantenendo i formati delle competizioni Gold.
- Date reali e profili giocatore/allenatore controllati all'epoca scelta;
  rimossa la soglia 1980. Gestione di ritiri documentati e omonimi.
- **185.808** identità supplementari nel catalogo modificabile del programma.
  Recupero dei mancanti limitato nel tempo, evitando il caricamento massivo
  dei futuri giocatori alla creazione delle partite precedenti al 2001.
- La scelta 2026 con fonte 2025 conserva le date anagrafiche reali.

Il setup aggiorna programma, preparatore, logo Gold, cinque database e bundle
storico già elaborato. Non serve importare nuovamente ZIP o CSV. Correzioni ed
eliminazioni locali sono conservate. La sincronizzazione distingue il bundle
moderno da quello storico; il programma riprova gli aggiornamenti rinviati.
Vengono eliminate soltanto le generazioni obsolete dopo avere verificato
quella corrente. Nessun salvataggio o percorso personale viene spostato.
Il programma precedente è conservato in `.before-2.16`.

## Copertura effettiva

Prima del 1965 la fonte disponibile è quella 1965: il programma filtra le
persone fuori epoca e usa gli ingressi documentati. **Non contiene rose
complete ricostruite per il 1900.** Formati e struttura dei campionati restano
Gold. In assenza dei primi vincitori continentali, le coppe native usano due
club dei continenti corretti conservando lo stesso formato.

Il 1970 recupera lo staff dalla fonte 1965, perché il suo archivio non contiene
profili tecnici. Le identità senza dati verificabili restano escluse negli
audit; 1.931 candidati Legends rimangono sospesi. L'ultima apparizione in un
database limita nuove ammissioni, ma non è spacciata per ritiro documentato.
I giocatori già presenti nei salvataggi non vengono ritirati forzatamente e
le carriere esistenti non ricevono nuove assegnazioni retroattive di club.
[Conteggi, fonti e dettagli](../../packaging/historical-worlds/README.md).

## Verifiche

Undici test mirati superati con ASan/UBSan: data, database, identità, recupero
mancanti, creazione storica limitata, snapshot nuovi giocatori, preparatore,
schermata aggiornamenti due percorsi di ricaricamento database e assegnazione delle partecipanti in assenza di albi d’oro.

Audit di tutti i cinque archivi: zero chiavi native mancanti, hash verificati,
tabelle competizioni 11/12/16 identiche alla base Gold. Fusione reale del
catalogo storico con 2.15 eseguita con ASan/UBSan: **581.061 giocatori pronti**
nel catalogo risultante, conservando le decisioni locali. Il conteggio sul PC
può differire in base alle correzioni personali.

Creazioni native reali nel 1970 e 1984 fino alla prima notizia, con intake
attivo. Creazione reale nel 1900 fino alla prima notizia (circa 35 secondi nella prova). Build Windows x64, controllo
PE/versione/DLL/icone e confronto hash dei file estratti dall'installer.
L'installazione interattiva su Windows e una simulazione pluriennale di tutte
le nazioni non sono state eseguite. Nessun salvataggio o log privato è incluso.
