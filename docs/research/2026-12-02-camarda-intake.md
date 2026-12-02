# Collegamento del club per Camarda nel 2022

Il catalogo distribuito contiene Francesco Camarda, nato il 10 marzo 2008,
con destinazione AC Milan. Una riproduzione controllata al 20 luglio 2022,
con il club del database chiamato Milan, falliva: `initial club unavailable`,
zero giocatori attivi. Non era un problema di età o di assenza dal catalogo.

L'indice dei club ora conserva i nomi esatti e aggiunge alias canonici univoci
nella stessa nazione, usando la normalizzazione già impiegata nel catalogo.
Il percorso iniziale, il recupero dei mancanti e le destinazioni delle cronologie
usano la stessa risoluzione. Un alias ambiguo non seleziona un club arbitrario.
La capienza della mappa considera anche le chiavi aggiuntive.

Il controllo `camarda_2022_club_alias` ora inserisce Camarda attivo a 14 anni
al Milan. Passa anche il controllo precedente di inizializzazione, attributi,
compleanni e persistenza delle identità. Compilazione Windows eseguita.
La carriera specifica dell'utente non è disponibile: questa riproduzione
conferma un difetto concreto, non prova che sia l'unica causa della segnalazione.

Il recupero dopo il caricamento costruisce ora gli stessi alias canonici.
Il controllo mirato recupera Camarda a 14 anni in una carriera caricata e
un secondo caricamento non ne crea un duplicato. Il catalogo deve essere
installato; il recupero avviene sulla schermata principale, fuori dal caricamento.
