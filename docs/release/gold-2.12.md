# Gold 2.12 — Descrizione ruoli originale

> For a fresh installation or an update, use the [complete Gold Edition 3.1 installer](../../downloads/README.md). The material below documents an earlier release.

[Scarica il setup Windows x64](https://github.com/matteolf/cm0102/raw/refs/tags/v2.0.12/downloads/Gold-Update-2.12-Role-Description-x64-Setup.exe).

Richiede **2.11** già installata. Chiudere il gioco e installare nella stessa
cartella Gold, poi avviare **Avvia Gold Edition.lnk**. Aggiornamento separato
con il solo runtime; conserva impostazioni, dati e partite. Backup del programma
precedente con suffisso `.before-2.12`.

Dopo la modifica di un ruolo il profilo mantiene i **nomi estesi originali**,
nella lingua del gioco, al posto delle sequenze MS/MC/MD/AS/AC/AD. Rispetta
anche il raggruppamento nativo: Robben resta Centrocampista offensivo/Attaccante,
senza aggiungere la voce Centrocampista che prima non veniva mostrata. Se i
ruoli rimasti hanno lati diversi, le descrizioni sono separate e leggibili.
Le tabelle che normalmente usano sigle continuano a usare il formato breve.

Le esclusioni già salvate restano valide: non serve ripristinare ruoli o
ricominciare la partita. Gli attributi originali non vengono modificati.

Verifiche mirate role_editor e updates_screen superate con ASan/UBSan.
Riprodotto il caso Robben nel runtime nativo e controllato il profilo dopo la
rimozione di un lato; verificati lingua/formato, raggruppamento, limiti del
buffer e dati giocatore invariati. Build Windows x64 e installer NSIS;
versione 2.0.12, icona/import di sistema e runtime estratto identico alla build
controllati. Il checker usa un alias tecnico 2.0.12 del nome pubblico 2.12.
Installazione interattiva su Windows non eseguita.

[Dettagli tecnici](../research/2026-11-19-role-description.md) ·
[Dimensione e SHA-256](gold-2.12-artifacts.json).
