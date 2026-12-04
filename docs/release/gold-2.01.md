# Aggiornamento Gold Edition 2.01

> For a fresh installation or an update, use the [complete Gold Edition 3.1 installer](../../downloads/README.md). The material below documents an earlier release.

[Scarica l'aggiornamento Windows x64](https://github.com/matteolf/cm0102/blob/9ded5cd3faef7c9481f1728d50e3edb91a876f5c/downloads/Gold-Update-2.01-x64-Setup.exe).

Chiudere il gioco, eseguire il setup e selezionare la cartella della Gold Edition 2.0 completa. Avviare poi `Avvia Gold Edition.lnk`. Il setup aggiorna il programma, conserva una copia `.before-2.01` e mantiene dati giocatori, ZIP personali, impostazioni e salvataggi. Non serve reinstallare il pacchetto completo. La versione visibile nel gioco è **2.01**; la versione numerica delle risorse Windows è **2.0.1**.

## Agg. 2.01 Aggiornato profilo e navigazione

- CA e potenziale in fondo alla prima colonna degli attributi, nelle stesse celle e con l'allineamento dei valori originali. I valori sono quelli effettivi del giocatore, senza conversione alla scala 1–20. Funziona con tre/quattro colonne e con raggruppamenti attivati/disattivati.
- Origine dei rigenerati nella scheda Trasferimento: `Regenerated From` / `Rigenerato da`. La riga precede Disponibilità e usa la griglia e il carattere nativi. L'origine segue il record giocatore che entra nel pool, anche quando il gioco lo riutilizza in un diverso slot anagrafico.
- Due interruttori indipendenti, inizialmente disattivati, in **Gold Edition Options → Setup**: `Mostra CA e potenziale` e `Mostra Regenerated From`. Le scelte sono conservate in `settings.txt` con la scrittura atomica esistente. Hanno effetto quando il profilo viene ricostruito.
- Under: corretta la selezione della scheda passando da Ultima Partita alle altre viste. Prossima partita ora ha un'anteprima dedicata con squadre collegate, data completa, competizione, casa/trasferta, stato e accesso ai dettagli o alla partita giocabile. Non presenta più una riga del calendario al posto della scheda partita. L'anteprima usa il carattere 3 del pannello nativo senior; i calendari mantengono il carattere 2 delle liste originali. Corretti il carattere dei comandi calendario e dei titoli/dettagli delle competizioni Under. I pannelli rispettano la posizione superiore ricevuta dalla schermata nativa.
- Nuovo pulsante **Aggiornamenti** nell'ultima riga della pagina iniziale, accanto a **Importa giocatori**, con note nel formato `Agg. 2.01 Aggiornato ...` e navigazione Indietro nativa.

L'origine è registrata anche con la relativa visualizzazione disattivata, così può essere mostrata successivamente. Viene conservata in un suffisso facoltativo del salvataggio, con versione, lunghezza e checksum verificati; un'identità diversa non eredita l'etichetta del vecchio slot. Nei salvataggi precedenti le origini non registrate non sono ricostruite per somiglianza: la riga appare solo quando esiste un'origine certa. I giocatori reali inseriti dall'intake non sono etichettati come rigenerati.

Le informazioni Under non disponibili (meteo, arbitro o dati di una gara senior) non vengono inventate o copiate dalla prima squadra. Il campionato Under mantiene calendario e risultati propri.

## Verifiche

Test mirati con ASan/UBSan: griglie CA/PA e valori 195/200, due opzioni, origine del pool, riga Trasferimento e ricostruzione nativa, serializzazione e checksum del suffisso, intera sezione stagionale del salvataggio, navigazione Under fra Ultima/Prossima partita, calendario e classifica, apertura/note/Indietro della pagina Aggiornamenti. Compilazione MinGW x64 e verifica del contenuto del setup. Non è stata eseguita una sessione interattiva Windows.
