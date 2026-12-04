# Gold 2.14 — Regole delle partenze nell'anno successivo

> For a fresh installation or an update, use the [complete Gold Edition 3.1 installer](../../downloads/README.md). The material below documents an earlier release.

[Apri il setup Windows x64 su GitHub](https://github.com/matteolf/cm0102/blob/v2.0.14/downloads/Gold-Update-2.14-Start-Season-x64-Setup.exe).

La repository è **privata**: accedi a GitHub con il tuo account autorizzato,
apri la pagina e premi **Download raw file**. I link raw anonimi restituiscono
404 anche quando il file esiste.

Richiede **2.13** già installata. Chiudi il gioco e installa nella stessa cartella
Gold, poi avvia **Avvia Gold Edition.lnk**. Include solo il programma aggiornato;
conserva dati, impostazioni e partite, con backup `.before-2.14` del programma.

Una partenza come `next:06-30` può attraversare il cambio stagione durante la
creazione. Ora il gioco conserva la stagione raggiunta, inizializza le relative
regole e non ripete le inizializzazioni tardive della stagione precedente.
Non ripristina le vecchie finestre trasferimenti o i limiti stranieri e non
riporta indietro il contatore del cambio stagione.

La correzione riguarda la **creazione di nuove partite**. Non ricostruisce
retroattivamente il punto stagione di salvataggi già creati con il difetto.

Test mirati season_part e updates_screen superati con ASan/UBSan; build Windows
x64 e installer NSIS, versione PE e confronto del programma estratto con la build.
Installazione interattiva Windows non eseguita.

[Dettagli tecnici](../research/2026-11-21-following-year-start.md) ·
[Dimensione e SHA-256](gold-2.14-artifacts.json).
