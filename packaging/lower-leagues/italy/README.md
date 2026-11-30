# Calcio italiano dilettantistico

I cataloghi registrano le iscrizioni ufficiali 2026/27. La stagione nel
catalogo identifica l'edizione della fonte.

- **Serie D** comprende 162 partecipanti in nove gironi. La LND documenta
  nove promozioni dirette e quattro retrocessioni per girone, incluse
  quelle decise dai play-out. [LND, composizione dei gironi](https://lnd.it/seried/attivita-interregionale/i-gironi-del-campionato-2026-2027/)
- **Terza Categoria, delegazione di Firenze** comprende 48 iscrizioni in
  tre gironi. I club sono ricavati dalla prima giornata di ogni girone.
  [LND Toscana, calendario provinciale](https://toscana.lnd.it/wp-content/uploads/2026/07/CALENDARIO-3-CATEGORIA-2026-2027.pdf)
- Le fonti provinciali includono anche il calendario Juniores Under 19.
  Un'iscrizione giovanile documenta la presenza della società a quel
  livello. L'iscrizione senior richiede riscontro nel relativo campionato.
  [LND Toscana, comunicato ufficiale n. 11](https://toscana.lnd.it/wp-content/uploads/2026/09/CU-FI-11-DEL-11-09-2026.pdf)

## Preparazione del database di prova

`tools/historical/prepare_italian_lower_leagues.py` parte da una copia del
database Gold. Per ciascun partecipante cerca il nome ufficiale e gli alias
espliciti. Il rapporto riporta l'ID, la corrispondenza o il motivo per cui
una voce richiede verifica. Gli omonimi, le rifondazioni da verificare e le
seconde squadre come Milan Futuro restano in sospeso. Le nuove schede non
richiedono l'inserimento di giocatori.

```sh
python3 tools/historical/prepare_italian_lower_leagues.py Data work/serie-d
python3 tools/historical/prepare_italian_lower_leagues.py \
  --catalog packaging/lower-leagues/italy/terza-firenze-2026.json \
  work/serie-d work/dilettanti-italia
```

Le cartelle di destinazione devono essere nuove. Ogni passaggio scrive
`lower-leagues-report.json`. I dati di prova preparano i record di girone
per il lavoro nel motore. La giocabilità richiede il collegamento alla
selezione dell'Italia, la creazione delle competizioni con i relativi
calendari, il salvataggio e il passaggio di stagione con scambi di club
fra diversi gironi e categorie.
