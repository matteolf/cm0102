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

- **Eccellenza Toscana** comprende 32 iscrizioni in due gironi. Il
  comunicato regionale riporta gli incontri della decima giornata per
  tutti i club dei due gruppi. Lo stesso comunicato documenta le 48
  iscrizioni nei tre gironi della **Promozione Toscana**. [LND Toscana, comunicato ufficiale n. 30](https://toscana.lnd.it/wp-content/uploads/2026/11/CU-CRT-30-DEL-12-11-2026.pdf)

## Provincia di Pistoia, 2026/27

- **Terza Categoria Pistoia** ha 16 squadre nel girone A. Larcianese U21,
  Montagna Pistoiese B e Montalbano Cecina B hanno schede proprie collegate
  alle rispettive prime squadre. Il calendario federale indica il nome
  della società per entrambe le formazioni. [LND Pistoia, calendario](https://toscana.lnd.it/wp-content/uploads/2026/09/terza-categoria-pistoia-2026-27.pdf)
- Sono inclusi gli organici completi di **Prima Categoria Toscana A e B**
  e **Seconda Categoria Toscana B e C**, con le avversarie delle squadre
  pistoiesi. Le formazioni pistoiesi di Eccellenza, Promozione e Serie D
  sono nei cataloghi già presenti. [Prima Categoria](https://toscana.lnd.it/wp-content/uploads/2026/09/1C-2026-2027-1.pdf) · [Seconda Categoria](https://toscana.lnd.it/wp-content/uploads/2026/09/2C-2026-2027.pdf)
- La **Terza Categoria Prato A** comprende Sporting Casini, San Piero
  Calcio, Montale Pol. 90 Antares e la seconda squadra degli Olmi.
  Anche Chiesanuova 1975 e Jolo Calcio partecipano con le seconde squadre.
  [LND Prato, comunicato ufficiale n. 25](https://toscana.lnd.it/wp-content/uploads/2026/11/CU-PO-25-DEL-18-11-2026.pdf)
- La **Terza Categoria Lucca A** comprende la Liga Cutiglianese di
  Ponte Sestaione. [LND Lucca, comunicato ufficiale n. 21](https://toscana.lnd.it/wp-content/uploads/2026/11/CU-LU-21-DEL-11-11-2026.pdf)
- Il catalogo giovanile registra le iscrizioni pubblicate dalla delegazione
  dai **Primi Calci alla Juniores U19**. Le sigle di squadra B, C o D
  rimandano alla scheda della società. L'importazione crea le società
  mancanti e conserva le divisioni senior esistenti. [LND Pistoia, calendari](https://toscana.lnd.it/delegazioni/pistoia/#calendari)
- La **Coppa provinciale, Trofeo Pezzimenti** ha un catalogo con il
  tabellone iniziale e le date ufficiali. L'integrazione nel motore della
  coppa e dei campionati giovanili resta da fare. [LND Pistoia, tabellone](https://toscana.lnd.it/wp-content/uploads/2026/07/GRIGLIA-COPPA-2026-2027-1.pdf)

La piramide di riferimento parte da Serie A, Serie B e Serie C e prosegue
con Serie D, Eccellenza, Promozione, Prima, Seconda e Terza Categoria. I
gironi regionali e provinciali vanno censiti per edizione e delegazione,
poiché iscrizioni, organici e regole di passaggio possono variare.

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

`--catalog` si può ripetere per preparare più gironi in un passaggio.
Per Pistoia usare, in ordine, i cataloghi Serie D, Eccellenza, Promozione,
Prima e Seconda Categoria, Terza Pistoia, Prato e Lucca e giovanili Pistoia. Il calcolo
del calendario nel gioco usa il formato generico di andata e ritorno.
Per avviare una carriera con questi gironi, inserire la cartella preparata
in `Databases` nella cartella utente di Gold, selezionarla come database
personalizzato e abilitare l'Italia.

Le cartelle di destinazione devono essere nuove. Ogni passaggio scrive
`lower-leagues-report.json`. Il motore usa i record di girone del
database preparato quando l'Italia è selezionata. Crea le competizioni
nella stessa carriera, usa un calendario generico di andata e ritorno e
ricostruisce i gironi al caricamento della partita. I cataloghi senior
coprono 24 gironi fra Serie D, Eccellenza, Promozione, Prima e Seconda
Categoria Toscana e Terza Categoria di Firenze, Pistoia, Prato e Lucca. La dimensione
effettiva di ogni girone dipende dalle identità
risolte nell'importazione. Gli scambi di club fra le nuove categorie e la
Serie C richiedono ancora un collegamento al cambio di stagione.

## Seconde squadre italiane

Il caricamento di una nuova carriera assegna le seconde squadre ai gironi
senior della stagione iniziale. Usa il record riserve o della seconda squadra
se esiste e crea una scheda collegata se manca. Le edizioni successive al
2026/27 usano l'ultima composizione documentata come base per la partenza.
La scelta del database di prova della Serie D consente di conservare il
record del girone B. Gold usa la Serie D aggregata quando quel record manca.

- Juventus Under 23 debutta nel 2018/19 e assume il nome Juventus Next Gen
  nel 2022/23. [Juventus](https://www.juventus.com/it/news/articoli/da-under-23-a-next-gen-la-nuova-identita-della-juventus)
- Atalanta U23 debutta nel 2023/24, Milan Futuro nel 2024/25 e Inter U23 nel
  2025/26. Milan Futuro gioca in Serie C B al debutto e in Serie D B nelle
  due annate documentate successive. [Lega Pro 2023](https://www.lega-pro.com/com/2324-1DIV.pdf) · [FIGC](https://www.figc.it/media/243672/ncf-27-giugno-2024.pdf) · [Lega Pro 2025](https://www.lega-pro.com/com/2526-43L.pdf) · [AC Milan](https://www.acmilan.com/it/news/articoli/extra/2025-08-08/milan-futuro-il-calendario-della-serie-d-2025-26)

La transizione storica già presente in Gold conserva Serie C1 e C2 fino al
2013/14 e passa alla divisione unica in tre gironi dal 2014/15. Il nome
Lega Pro è usato fino al 2016/17. Le nuove seconde squadre entrano dopo questa
transizione. [Riforma FIGC](https://www.figc.it/it/federazione/news/approvata-la-riforma-dei-campionati-di-lega-pro-60-squadre-dal-2014-15-gsyu5dl5) · [Regole della Serie C in Gold](../../../docs/research/2026-10-20-ita-serie-c.md)

Con le regole variabili attive, le nuove carriere conservano il record della
riserva prima del debutto. Al cambio di stagione quella scheda entra nel
girone di Serie C dell'esordio. Le stagioni successive seguono i risultati
della carriera. La Juventus Under 23 assume il nome Next Gen al cambio verso
il 2022/23. Un salvataggio creato prima dell'aggiornamento può usare i record
che contiene già. Per aggiungere seconde squadre assenti da quel salvataggio
serve iniziare una nuova carriera.

L'aggiornamento Windows x64 si installa sulla Gold Edition 3.0 e salva una
copia dell'eseguibile precedente nella cartella del gioco.
