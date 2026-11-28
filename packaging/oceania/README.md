# Oceania — dati per la selezione delle leghe

La prima ricognizione confronta gli undici membri OFC con il database Gold
2.6. Sono tutti presenti come nazioni. Kiribati e Tuvalu sono associati
OFC e restano separati dai membri effettivi. L’installer integra il registro
`clubs.tsv` con quello dei club Gold. I file JSON documentano i partecipanti
e i formati delle competizioni.

- La fase nazionale maschile 2026 della Nuova Zelanda ha undici partecipanti.
  Cinque corrispondono a club della base Gold. Il registro di lavoro
  contiene i quattro club indipendenti mancanti. Le due riserve devono
  essere collegate ai club principali prima di creare i record di gioco.
- Le regole pubblicate per il 2027 prevedono dodici squadre, andata e
  ritorno e una fase finale. Le quote regionali, le riserve ammesse e
  il posto del playoff sono in formato leggibile dallo sviluppo.
- L'edizione 2026 della OFC Men’s Champions League e la fase di qualificazione
  documentano una rappresentante per tutte le undici federazioni. L'audit
  confronta questi club con Gold a parità di nazione e mostra le corrispondenze
  e i club aggiunti al registro.
- La OFC Pro League è una competizione sovranazionale. Le leghe
  nazionali e i collegamenti verso le coppe richiedono regole proprie.

Controllo del database di partenza:

```sh
python tools/historical/audit_oceania.py /percorso/Gold/game/Data
```

Il selettore nativo usa 35 voci: 27 nazioni e otto voci per le altre
competizioni. Il motore ricompilato ha spazio per tredici voci aggiuntive.
Per attivare la Nuova Zelanda occorre collegare la nuova voce alla creazione
e al salvataggio dei campionati. La prova di rilascio deve selezionare
insieme Nuova Zelanda e una lega esistente, avanzare fino alla stagione
successiva e ricaricare la carriera.

[Associazioni OFC](https://www.oceaniafootball.com/member-associations/) ·
[Formato neozelandese 2026](https://www.nzfootball.co.nz/newsarticle/170010?newsfeedId=1275538) ·
[Formato neozelandese 2027](https://www.nzfootball.co.nz/newsarticle/168426?newsfeedId=569425) ·
[OFC Pro League](https://www.oceaniafootball.com/ofc-pro-league/)
