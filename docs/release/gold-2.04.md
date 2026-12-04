# Gold Edition 2.04

> For a fresh installation or an update, use the [complete Gold Edition 3.1 installer](../../downloads/README.md). The material below documents an earlier release.

[Scarica aggiornamento Windows x64](https://github.com/matteolf/cm0102/raw/refs/tags/v2.0.4/downloads/Gold-Update-2.04-x64-Setup.exe).

Chiudi il gioco, avvia il setup e seleziona la cartella Gold Edition 2.0 già installata. Comprende 2.01–2.03. Salvataggi, database e impostazioni personali sono conservati. Il programma precedente viene copiato in `.before-2.04`; i backup degli aggiornamenti 2.01–2.03 vengono eliminati.

## Ricerca Nascoste

Confronto diretto con il codice originale 3.9.68: `0x81347d–0x8134a5`, `0x814047–0x8142f0` e gestione clic `0x81831f–0x818390`.

- Nove colonne con spazio centrale e due gruppi disposti per righe, invece delle otto colonne senza spazio centrale.
- Etichette e valori con font nativo 2, pulsanti +/- con font 1; allineamento a sinistra delle etichette e centrato dei valori.
- Palette originale per pulsanti verdi, schede grigie, valori neutri e soglie attive. Pulsanti agli estremi disabilitati.
- Clic su numero o nome: ciclo originale degli attributi 1 → 10 → 15 → 20 → 1. Per CA/PA scala fino a 200 a passi di dieci, poi torna a 1. +/- continuano a cambiare di un punto. OK applica, Annulla conserva i filtri precedenti.
- Restano l’interruttore separato nelle impostazioni e i filtri reali giocatori/staff.

## Pannelli Under

Confronto con `0x45f902–0x45fa83` (calendario club), `0x483a90` (righe), `0x491380`/`0x491a59–0x491c64` (classifica) e `0x45d7ab–0x45db25` (dettaglio partita).

- Titoli con rettangolo nativo alto 35, font 3, centratura e colore originale; corpo a 40 punti sotto il titolo.
- Classifica: eliminati i riquadri grigi vuoti davanti alle colonne statistiche; numeri centrati, altezza coerente con il font e gruppi brevi compatti.
- Calendario: lettere casa/trasferta centrate e proporzioni delle sei colonne della competizione derivate dal codice originale.
- Prossima/ultima partita: titolo unico e griglia nativa a due colonne 3:5, con collegamenti alle squadre e righe della stessa altezza delle altre liste.

## Verifiche

Tre test mirati ASan/UBSan superati: ricerca Nascoste (geometria, font, palette e clic, limiti e Annulla/OK), pannelli Under (colonne, allineamento, titoli, collegamenti e gestione partite), pagina Aggiornamenti. Build Windows x64 e controllo dei file estratti dal setup.

Non è stato eseguito un confronto pixel o una sessione interattiva Windows: le correzioni dei parametri sono confrontate con il codice originale e verificate automaticamente, ma l’identità visiva su ogni risoluzione non è ancora misurata.
