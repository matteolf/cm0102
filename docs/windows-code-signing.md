# Firma Windows

La pipeline `Sign Windows game and installer` firma prima il gioco, lo include
nell'installer e firma anche l'installer. Verifica entrambe le firme Authenticode
e i timestamp e calcola gli hash solo alla fine. Non pubblica automaticamente.
È predisposta, ma nessun certificato è stato emesso e nessun binario è ancora
firmato: l'attivazione richiede l'account e l'identità dell'editore.

## Attivazione da parte del proprietario

1. Configurare un account [Microsoft Artifact Signing](https://learn.microsoft.com/en-us/azure/artifact-signing/quickstart), completare la verifica dell'identità e creare un profilo **Public Trust**, non Public Trust Test. Verificare disponibilità e costi per il proprio paese e tipo di editore prima di attivare il servizio.
2. Creare un'applicazione Microsoft Entra e assegnarle il ruolo **Artifact Signing Certificate Profile Signer** sul profilo da usare. Configurare una credenziale federata GitHub OIDC con subject `repo:matteolf/cm0102:environment:windows-signing`, issuer `https://token.actions.githubusercontent.com` e audience `api://AzureADTokenExchange`. Non occorrono password o chiavi private nella repository.
3. In GitHub, Settings → Environments, creare `windows-signing`, limitarlo a `main` e aggiungere queste variabili: `AZURE_CLIENT_ID`, `AZURE_TENANT_ID`, `AZURE_SUBSCRIPTION_ID`, `SIGNING_ENDPOINT`, `SIGNING_ACCOUNT`, `SIGNING_PROFILE`. L'endpoint deve corrispondere alla regione dell'account. Sono identificativi, non chiavi di firma.
4. Dopo il merge, avviare manualmente **Experimental roster Windows setup** su `main`. Copiare il numero del run riuscito.
5. Avviare **Sign Windows game and installer** su `main` indicando quel numero. Scaricare l'artefatto `signed-windows-update`, con gioco, installer, commit sorgente e SHA-256.

La procedura accetta solo un build manuale riuscito su main di questa repository.
La chiave rimane nel servizio Microsoft; la pipeline usa OIDC. Un build PR non
riceve accesso alla firma. Il workflow si ferma se configurazione, firma o
timestamp mancano. Non generare certificati autofirmati e non chiedere agli
utenti di disattivare SmartScreen.

La firma riconosciuta identifica l'editore, ma non garantisce la scomparsa
immediata di ogni avviso SmartScreen per file appena distribuiti. Un hash o
un'attestazione GitHub non sostituiscono Authenticode.

Riferimenti: [integrazioni Microsoft](https://learn.microsoft.com/en-us/azure/artifact-signing/how-to-signing-integrations), [azione ufficiale e OIDC](https://github.com/Azure/artifact-signing-action/blob/main/docs/OIDC.md).
