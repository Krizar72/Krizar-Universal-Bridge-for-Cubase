# Krizar Universal Bridge for Cubase

**VST3 per Steinberg Cubase · macOS · Apple silicon · 0.1.0 beta**

[Scarica la beta per macOS](https://github.com/Krizar72/Krizar-Universal-Bridge-for-Cubase/releases/tag/v0.1.0-beta) · [English](../README.md) · [Compilazione](Build.md) · [Sostieni il progetto](../SUPPORT.md)

Usa gli effetti e gli strumenti VST3 per Mac Intel con **Cubase in modalità nativa su Apple silicon**. Ogni istanza del bridge avvia un processo Intel separato con Rosetta per il VST3 che scegli. La compatibilità dipende dal singolo plug-in e dalla sua licenza. Lavora su una copia del progetto e conserva una traccia esportata.

## Verifiche della beta

DirtyFilterPlus, HoRNet3XOver e uno strumento di prova hanno superato le verifiche in un host VST3 JUCE separato su macOS 26.7.4. La verifica diretta in Cubase è ancora da effettuare.

## Installazione

Occorrono macOS 13.5 o successivo, [Rosetta disponibile](https://support.apple.com/it-it/102527) e il VST3 originale per Mac Intel a 64 bit, già installato e autorizzato. Apple ha annunciato limitazioni a Rosetta dopo macOS 27.

- Chiudi Cubase.
- Estrai il pacchetto che termina con **macOS.zip** oppure [compila i sorgenti](Build.md).
- Apri la cartella che contiene i due file VST3.
- Fai doppio clic su **Install.command**.
- Riapri Cubase in modalità nativa.
- Se necessario, ripeti la scansione da **Studio → Gestore dei plug-in VST**.
- Cerca **Krizar Bridge**.

L’installazione si ferma se trova una copia esistente. Per aggiornarla o rimuoverla, chiudi Cubase e sposta i due Krizar Bridge fuori da `~/Library/Audio/Plug-Ins/VST3`. Lascia installati i plug-in originali.

Le firme sono locali e manca la notarizzazione Apple. macOS può bloccare i file scaricati. In quel caso usa la compilazione locale mantenendo attive le protezioni del Mac.

## Primo utilizzo

- Per un effetto, inserisci **Krizar Bridge FX** negli insert audio.
- Per uno strumento, crea una traccia Instrument con **Krizar Bridge Instrument**.
- Ferma la riproduzione.
- Premi **Scan**.
- Scegli il VST3 Intel. **U** indica la cartella utente, **S** quella di sistema. La lista comprende sia strumenti sia effetti.
- Premi **Load**. Il caricamento riparte dalle impostazioni iniziali del plug-in.
- Premi **Open editor** per aprire il pannello originale in una finestra separata.
- Per scrivere l’automazione usa i controlli del bridge da **Control 01** a **Control 64**. Seguono l’ordine dei parametri del plug-in.
- Salva il progetto e verifica il richiamo prima di usarlo in produzione.

## Limiti

Un VST3 Intel per istanza, con ingresso e uscita principali mono o stereo. Il bridge sceglie la prima classe compatibile nel pacchetto. Sono esclusi VST2, AU, Windows, 32 bit, sidechain e uscite multiple. I plug-in universali o nativi restano fuori dall’elenco.

L’ingresso MIDI accetta fino a 512 messaggi brevi per blocco interno di 2.048 campioni. SysEx e uscita MIDI sono esclusi. L’automazione viene aggiornata a blocchi. Le modifiche nella finestra originale potrebbero non essere registrate come automazione.

Lo scambio audio sincrono può causare interruzioni. Se il processo Intel si ferma, FX lascia passare il suono originale e Instrument resta muto. Abbassa il volume prima di ricaricare. Il salvataggio accetta fino a 8 MiB per istanza e dipende dal plug-in. In caso di errore può rimanere lo stato precedente. La latenza viene letta al caricamento. Usa solo plug-in e progetti affidabili.

Il software è gratuito sotto [licenza AGPLv3](../LICENSE). I [contributi PayPal](../SUPPORT.md) sono facoltativi.
