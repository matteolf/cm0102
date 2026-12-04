# Gold 2.08 — Assistente in Tattiche

> For a fresh installation or an update, use the [complete Gold Edition 3.1 installer](../../downloads/README.md). The material below documents an earlier release.

[Scarica l'aggiornamento Windows x64](https://github.com/matteolf/cm0102/raw/refs/tags/v2.0.8-tactics/downloads/Gold-Update-2.08-Tactics-Assistant-x64-Setup.exe).

Installare prima **2.07 preview 11**, chiudere il gioco e installare questo file nella stessa cartella. Avviare **Avvia Gold Edition.lnk**. Questo aggiornamento separato distribuisce soltanto l'eseguibile del gioco; non reinstalla database, preparatore o modifiche ai dati. Conserva impostazioni e salvataggi. Il programma precedente viene copiato con suffisso `.before-2.08`.

Nella pagina **Tattiche** della propria squadra, fuori dalla partita, compare **Assistente** accanto a Visualizza. Offre le stesse funzioni della Rosa: scelta della squadra migliore, più in forma o Under 21; svuota/annulla; viste e squadre del club. Le assegnazioni di preparatori e osservatori restano nel menu della Rosa. La selezione usa il modulo attualmente mostrato, anche prima di confermare le modifiche. Non cambia le istruzioni tattiche o le decisioni dell'assistente. Gli schermi durante una partita, storici e in sola lettura mantengono i controlli originali.

Verifiche mirate: `under_menu` e `updates_screen` passano con ASan/UBSan. Coprono modulo corrente, capitano, svuota/annulla, navigazione e contesti non modificabili. Verificati apertura del menu e selezione sul runtime diagnostico nativo. Build Windows x64 e installer NSIS prodotti; estratto dal setup, il runtime coincide byte per byte con la build. Risorse versione 2.0.8, icona e dipendenze di sistema verificate. Il controllo generico usa un alias 2.0.8 per il nome del setup: il nome pubblico segue la versione visualizzata 2.08. Non è stata eseguita un'installazione interattiva su Windows.

[Dettagli delle chiamate native](../research/2026-11-18-tactics-assistant.md) · [Dimensione e SHA-256](gold-2.08-artifacts.json).
