# Basso

Bassosyntikka, joka **ei suostu tekemään mitään muuta kuin bassoja**. Valitse tyyppi, saat heti soittovalmiin basson.
Liian korkea nuotti taittuu oktaaveittain alas. Windows VST3 ja erillinen ohjelma. Tekijä Attic Workshop.

![Basso](docs/kuvat/basso.png)

> **0.1.2:** kevyemmät suotimet ja säröt uudemmasta kirjastosta. Ääni on ennallaan: 45 koetta on bitilleen samoja. Ei kokeiltu DAWissa.

## Käyttö

1. **Tyyppi** ylhäältä: seitsemän erilaista tapaa tehdä basso.
2. **Ehdokkaat**: neljä valmista bassoa joka tyypille, kaikki yhtä kovaa.
3. **ANNA TOINEN** tekee uuden basson samasta tyypistä sekoittamalla ehdokkaita. **PALAA** tuo edellisen takaisin.
4. 20 nuppia. Neljä ensimmäistä ovat makroja, joiden merkitys vaihtuu tyypin mukaan ja lukee nupin alla.

Tyypin **oikea hiirennappi** vaihtaa vain oskillaattorin ja säilyttää nupit.
**Aaltomuotoikkuna** näyttää kaksi jaksoa. Klikkaus vaihtaa lopputuloksen ja oskillaattorin välillä.

| Tyyppi | Muoto | Liike | Luonne | Rosoisuus |
|---|---|---|---|---|
| **Klassinen** | saha - pulssi | viritysero | synkka | murina |
| **FM** | FM-määrä | vaimeneminen | suhde | takaisinkytkentä |
| **Taittaja** | taitto | verho taittaa | epäsymmetria | toinen taitto |
| **Vaihesärö** | resonanssi | pyyhkäisy | ikkuna | rasahdus |
| **Kieli** | näppäilykohta | sointi | löysyys | räminä |
| **Vokaali** | vokaali | suun liike | kurkun koko | karjunta |
| **Reese** | saha - pulssi | huojunta (Hz) | oktaavi | puristus |

## Hyvä tietää

- **Sub** on puhdas sini, joka ohittaa suotimen, lian ja leveyden. Muu ääni väistyy sen tieltä.
- **Napsu** pehmentää aluketta vasemmalle ja napakoittaa oikealle. Jokainen isku alkaa samasta vaiheesta (paitsi Reese).
- **Takaisin** kierrättää ulostulon suotimeen.
- **Reesen** huojunta on yhtä nopeaa joka nuotilla.
- **Leveys** katoaa monona kokonaan. **Väistö** seuraa isännän tempoa eikä muutu bassoa vaihtaessa.

## Rakentaminen

```
git clone --recursive https://github.com/s2000591/basso
cmake -B build -A x64
cmake --build build --config Release
```

- `tests/MoottoriTest.cpp`: moottorin testit ja demot ilman JUCEa. `MoottoriTest tasot` mittaa ehdokkaiden tasot tiedostoon `Source/Tasot.inc`
- `tests/PluginTest.cpp`: koko liitännäinen ja kuvakaappaukset (`-DBA_BUILD_TESTS=ON`)
- `Source/Mallit.h`: oskillaattorit, ei riippuvuuksia JUCEen, joten ne voi siirtää [kirjastoon](https://github.com/s2000591/kirjasto)

Suotimet tulevat kirjastosta. Fontit: IBM Plex Mono ja VT323 (SIL Open Font License, `Resources/`).
