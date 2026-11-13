# Aggiornamento 09 — correzioni CSV senza blocco sulle colonne originali

Il reimport 08 poteva interrompere l'intero CSV quando una riga non aveva cambiamenti nei campi proposti ma differiva nelle colonne original_*. Non salvava alcuna correzione, anche se altre righe erano valide.

Il reimport ora confronta ogni coppia di celle con il catalogo. Una proposta modificata ha precedenza; quando la proposta è invariata ma la cella original_* è stata modificata, la correzione viene usata come proposta. Le date ISO/italiane equivalenti non sono considerate modifiche. Le righe risultanti passano tutte le normali validazioni: una correzione ancora non valida resta pendente e non blocca le altre. Non occorre action né database.csv. Chiavi e provenienza restano protette.

Il setup 09 aggiorna gioco e preparatore, mantenendo tutte le correzioni 08. Chiudere entrambi e installare nella Gold Edition esistente; i programmi precedenti sono copiati con suffisso .before-update-09. I pacchetti giocatori installati e i file dei salvataggi non vengono sostituiti. Il log dell'engine intake resta build 08: questa modifica riguarda soltanto il reimportatore CSV condiviso.

Si può selezionare direttamente il CSV modificato o la copia già conservata in PlayerImports/CSVBackup. Il file del tentativo fallito non va ricreato.

Verifiche: suite nativa ZIP/CSV ASan/UBSan, comprese modifiche solo in original_*, precedenza della proposta, data localizzata e riga invalida insieme a correzione valida. Build MinGW x64, installer NSIS e controllo risorse PE/versione/icona/dipendenze. Nessuna sessione interattiva Windows in questo ambiente Linux.
