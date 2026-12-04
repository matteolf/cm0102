# Gold 2.09 — Piede preferito e lato della formazione

> For a fresh installation or an update, use the [complete Gold Edition 3.1 installer](../../downloads/README.md). The material below documents an earlier release.

[Scarica il setup Windows x64](https://github.com/matteolf/cm0102/raw/refs/tags/v2.0.9/downloads/Gold-Update-2.09-Foot-Side-x64-Setup.exe).

Richiede **Gold 2.08** già installata. Chiudere il gioco, installare nella stessa
cartella e avviare **Avvia Gold Edition.lnk**. Questo è un aggiornamento separato
con il solo runtime; conserva database locali, impostazioni e salvataggi.
Il programma precedente viene copiato con suffisso `.before-2.09`.

La selezione dell'assistente nella Rosa e in Tattiche, e la schermata
**Migliori undici**, considerano il piede preferito e la corsia effettiva nel
modulo. I DC/CC a sinistra e a destra sono distinti anche se la sigla mostrata
è uguale. Un mancino viene favorito a sinistra e un destro a destra, anche per
terzini e altre posizioni. Gli ambidestri possono occupare entrambi i lati.

Il piede conta insieme a ruolo, qualità e disponibilità: in caso di alternative
molto deboli o mancanti è consentito adattare un giocatore. La penalizzazione
sul lato debole è proporzionale alla differenza fra i piedi, fino al 25% del
punteggio. Il centro puro e il portiere restano neutrali. Il modulo e le
istruzioni scelte dall'allenatore non vengono modificati.

Verifiche: `dynamic_picker` e `updates_screen` passano con ASan/UBSan. Il primo
verifica il vero selettore, compresi lati centrali, fasce, ruoli, ambidestri,
rosa corta e alternativa troppo debole. Compilazione Windows x64 e installer
NSIS; runtime estratto identico alla build, versione 2.0.9, icona e dipendenze
di sistema verificate. Il controllo del nome setup usa l'alias tecnico 2.0.9
per la versione visualizzata 2.09. Installazione interattiva Windows non eseguita.

[Dettagli tecnici](../research/2026-11-19-assistant-foot-side.md) ·
[Dimensione e SHA-256](gold-2.09-artifacts.json).
