# Gold 2.13 — Catalogo, intake e crescita

> For a fresh installation or an update, use the [complete Gold Edition 3.1 installer](../../downloads/README.md). The material below documents an earlier release.

[Scarica il setup Windows x64](https://github.com/matteolf/cm0102/blob/v2.0.13/downloads/Gold-Update-2.13-Intake-Identities-x64-Setup.exe).

Richiede **2.12** già installata. Chiudi il gioco, installa nella stessa cartella
Gold e avvia **Avvia Gold Edition.lnk**. Il setup include programma, preparatore
e catalogo corretto. Conserva impostazioni, salvataggi e modifiche personali al
catalogo; crea il backup `.before-2.13` del programma precedente.

* Risolte le 3.271 righe del pacchetto di verifica: **3.195 accettate, 76 escluse**
  secondo le decisioni concordate, nessuna chiave persa o riga pendente. Risolti
  anche i 64 conflitti preesistenti del Barcellona, con club principale unico.
* Recuperati nomi, soprannomi validi, nazionalità e club dai dati originali;
  corretti i casi verificati con fonti esterne. Le persone non identificabili e
  le nazionalità non verificabili restano escluse. I veri svincolati non hanno
  contratto. Il club iniziale tiene conto della carriera, preservando una fonte
  precedente valida rispetto al club attuale di uno ZIP successivo.
* Riconosciute varianti con doppie lettere e secondi nomi quando coincidono
  data completa, nazionalità e club. Unificati i casi verificati Marzorati,
  Mohamed Sarr e Lamine Yamal; preservati gli omonimi realmente diversi.
  **Freddy Adu è presente** nel catalogo.
* Frecce nel profilo limitate alle variazioni degli **ultimi 30 giorni di gioco**,
  tramite lettura degli attributi visualizzati senza applicare o annullare
  allenamenti. La cronologia si salva con la partita e comprende i giocatori
  delle squadre gestite anche prima di aprirne il profilo.
* Notizia nella normale posta dell'allenatore dopo un effettivo arrivo intake,
  con nome cliccabile, età e squadra assegnata. Nessuna ripetizione al ricaricamento
  o notizia di arrivo per un inserimento fallito.
* Aggiornamento del catalogo con confronto alla precedente versione distribuita:
  applica le nuove correzioni e conserva le vere modifiche/eliminazioni locali.
  Dopo la sincronizzazione elimina le vecchie generazioni del pacchetto.

**La cronologia parte dall'installazione di questo aggiornamento**: i vecchi
salvataggi non contengono il mese precedente. Non vengono inventati valori
passati né ripristinati automaticamente gli attributi già scesi di Ronaldo
Nazário. La causa del calo nella partita dell'utente non è stata riprodotta;
il nuovo renderer evita operazioni di allenamento sui dati del giocatore.

Verifiche: sei test mirati con ASan/UBSan (identità, recupero mancanti, cronologia,
news, persistenza e schermata aggiornamenti), suite ZIP/CSV con aggiunte,
correzioni, eliminazioni, rollback e aggiornamento del pacchetto con modifiche
locali; ricostruzione del pacchetto dalle parti con SHA-256, build Windows x64,
controllo PE/versione e confronto dei file estratti dal setup. Installazione
interattiva su Windows non eseguita.

Il supporto alle partenze **prima del 2001**, ai ritiri storici e allo staff
storico rimane un intervento separato. Lo ZIP del 1971 non è incluso in 2.13.

[Audit dati](gold-2.13-data-audit.json) · [Dettagli tecnici](../research/2026-11-20-intake-identities.md) ·
[Dimensione e SHA-256](gold-2.13-artifacts.json).
