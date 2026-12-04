# Rimozione dei club secondari dal database delle nuove carriere

> For a fresh installation or an update, use the [complete Gold Edition 3.1 installer](../../downloads/README.md). The material below documents an earlier release.

Il caso mostrato (Mattia Liberali al Milan (R), Inter (R) Two ancora nella ricerca)
non era risolto dalla sola correzione del catalogo: il database iniziale poteva
contenere già quei club. Ora la preparazione rimuove fisicamente le righe dei
club secondari dal database preparato e rimappa insieme affiliazioni, preferenze,
cronologie e ID delle nazionali. Gli ID e i dati dei giocatori non cambiano.

Sono riconosciuti R/R2/R3 e numeri successivi, suffissi numerici o scritti come
Two/Three, combinazioni come (R) Two, parentesi senza spazi, Reserves, Reserva,
Riserve, Primavera e U/Under/Sub delle categorie già supportate. Le squadre B/II
indipendenti rimangono distinte. L'accorpamento richiede il club padre nella
stessa nazione, tramite nome, nome breve o varianti societarie riconosciute.

L'installer esegue il preparatore offline sui database installati e già estratti
nella cartella predefinita dell'utente. Il primo utilizzo di un altro database
prepara e conserva quel folder; gli utilizzi successivi verificano soltanto la
prova di preparazione, senza ripetere la trasformazione. Gli ZIP originali
restano intatti. La prova conserva l'identità della versione sorgente, così le
correzioni non fanno diventare il database una versione Custom e non cambiano
le regole sulle date. Anche gli indici sorgente usati per copiare rose storiche
vengono tradotti tramite la mappa permanente.

Alla creazione della partita, i giocatori provenienti dai club eliminati vengono
assegnati alle Under abilitate del padre in base all'età; senza categorie idonee
si usano le riserve. La normale coda degli intake e le cronologie non possono
riaprire la destinazione secondaria riconosciuta. Il registro dei club storici
non aggiunge nuovamente queste varianti. Il catalogo distribuito è stato
aggiornato anche per otto ulteriori riferimenti, senza cambiare identità o
attributi: `docs/research/2026-12-01-subteam-variant-audit.json`.

Il controllo mirato rimuove Milan (R), Milan (R2), Inter (R) Two e Inter (R3),
conserva Inter B e 70 giocatori, di cui 65 allo stesso padre, verifica tutte le
assegnazioni Under e la rimappatura di cronologie/nazionali. Il secondo passaggio
non modifica i file. Un errore di scrittura dei metadati ripristina le tabelle
precedenti. Le copie `.before-subteams` conservano le tabelle originali.

Chiudere gioco e preparatore prima di aggiornare. **La carriera già creata e
mostrata negli screenshot non viene convertita retroattivamente:** per verificare
la rimozione fisica serve iniziare una nuova carriera dal database preparato.
Il database completo specifico degli screenshot non è disponibile qui; i casi
sono riprodotti in un database controllato e la compilazione Windows è verificata.
