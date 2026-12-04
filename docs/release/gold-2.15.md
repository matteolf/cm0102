# Gold 2.15 — Pato e Legends verificati

> For a fresh installation or an update, use the [complete Gold Edition 3.1 installer](../../downloads/README.md). The material below documents an earlier release.

[Scarica il setup Windows x64](https://github.com/matteolf/cm0102/raw/refs/tags/v2.0.15/downloads/Gold-Update-2.15-Reviewed-Legends-x64-Setup.exe).

Richiede Gold **2.13 o 2.14**. Chiudi il gioco, esegui il setup nella stessa
cartella e avvia **Avvia Gold Edition.lnk**. La versione nelle impostazioni
deve essere **2.15**. Il programma precedente resta in `.before-2.15`.

Il setup contiene programma, preparatore, logo Gold e catalogo gia elaborato: non
serve reimportare ZIP o CSV. Il preparatore sincronizza il catalogo conservando
correzioni ed eliminazioni locali; se la sincronizzazione e rinviata, il gioco
riprova con l'account Windows corrente. La pulizia del bundle elimina soltanto
le generazioni obsolete dopo avere verificato quella corrente. Le partite
salvate e i percorsi scelti dall'utente non vengono spostati o sostituiti.

Alexandre Pato ha nome unificato e club iniziale **Sport Club Internacional**.
Un Pato gia presente nella carriera conserva il suo club attuale. Sono aggiunte
**25 identita Legends** con nascita documentata: 22 storiche con ultimo anno
di carriera e 3 moderne. Legends viene elaborato dopo tutti gli altri ZIP;
un'identita gia presente non viene sovrascritta. I nuovi ingressi storici non
vengono creati dopo il loro ultimo anno di carriera documentato. Un giocatore
gia attivo nella carriera alternativa non viene ritirato forzatamente.

Il catalogo distribuito contiene **395.639 giocatori pronti**. Tutte le
395.614 righe gia pronte nella generazione precedente sono identiche byte per
byte; l'aggiunta e limitata alle 25 persone revisionate.

Gli errori fatali mostrano ora il motivo nella finestra del gioco. Questo non
costituisce la soluzione del crash del 5 gennaio: il relativo salvataggio
precedente al blocco serve ancora per riprodurre la corruzione della tabella
delle date. Nessun salvataggio o log privato e incluso.

## Lavoro ancora aperto

Gli archivi 1965/66, 1970/71, 1984/85, 1993/94 e 1998/99 sono conservati nella
repository con hash e audit. **Le partenze storiche complete e la nuova scelta
della data 1900–2026 non sono attivate da questo installer.** I tre archivi
piu vecchi non contengono numerosi identificativi richiesti dal motore nativo;
servono adattamento del mondo/campionati, verifica temporale e staff. Anche
l'assenza di chiavi mancanti nel 1993/98 non dimostra compatibilita completa.

Restano 1.931 candidati Legends senza nascita ancora verificata. Nasazzi resta
sospeso per la discordanza marzo/maggio. Nessuna data incerta e inventata per
aumentare i conteggi.

## Verifiche

Cinque test mirati superati: identita/omonimi, recupero mancanti, pulizia,
diagnostica fatale e schermata Aggiornamenti. Importazione reale della fonte
Legends con ASan/UBSan, verifica delle parti e riassemblaggio, installazione
nativa del bundle e confronto byte per byte del pacchetto risultante. Build
Windows x64 e controllo PE/versione/DLL/icone. Il controllo del contenuto
estratto del setup e registrato nel manifest degli artifact.

L'installazione interattiva su Windows non e stata eseguita.
