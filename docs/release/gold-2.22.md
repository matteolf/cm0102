# Gold 2.22 — giocatori, identità, carriere e abilità

> For a fresh installation or an update, use the [complete Gold Edition 3.1 installer](../../downloads/README.md). The material below documents an earlier release.

[Scarica il setup Windows x64](https://github.com/matteolf/cm0102/raw/refs/tags/v2.0.22/downloads/Gold-Update-2.22-Players-Careers-x64-Setup.exe).

Richiede **Gold 2.21**. Chiudi il gioco e installa nella stessa cartella.
Il programma precedente resta in `.before-2.22`. Al termine «Avvia Gold Edition»
è selezionato. Le modifiche precedenti restano incluse nel programma.

- 263 nuove identità documentate, pacchetto cumulativo di 3.100 profili.
  Le persone già presenti non sono duplicate. Elenco e fonti in
  `packaging/missing-players-2.22`; gli attributi sono stime editoriali.
- Consolidate le tre varianti di Francesco Antonioli sulla nascita 14/09/1969,
  conservando il migliore profilo e le decisioni locali esplicite.
- Le carriere concluse non vengono estese da ZIP successivi: 1.115 osservazioni
  biografiche compilate; Prati termina nel 1981 e non compare da giocatore nel 1989.
  Vale per nuove partite e nuove ammissioni, non per forzare ritiri in vecchi save.
- Corrette le tabelle native della distribuzione CA dopo l'aumento dei giocatori.
  La scansione intake può recuperare una CA impossibile (negativa, zero o >200)
  dalla fonte, dopo verifica dell'identità. Conserva gli altri attributi, PA,
  contratti e tutte le CA valide sviluppate nel gioco. Il recupero da fonte non
  può ricostruire con esattezza una CA valida precedente ormai perduta.
- Sincronizzazione con riepilogo dei duplicati consolidati, pulizia delle vecchie
  generazioni dopo il successo, nessuna cancellazione dei CSV o dei salvataggi.

Per una rosa iniziale pulita crea una nuova partita dopo l'installazione.
I duplicati già attivi in un vecchio salvataggio non vengono cancellati: potrebbero
avere contratti, statistiche e riferimenti che devono essere conservati.

Sei test automatici mirati passati con ASan/UBSan. Build Windows x64 del gioco,
preparatore e installer; hash e inventario in `gold-2.22-artifacts.json`.
Non è una prova di una stagione completa giocata interattivamente su Windows.
La corruzione delle schermate non è stata riprodotta integralmente: è corretto
un difetto dimostrabile delle tabelle native e testato il recupero delle CA impossibili.
