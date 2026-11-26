# TAK Test

Testni plugin (gumb za glasnost + merilnik). Preveri, ali se plugin naloži v Studio One 4 na macOS El Capitan.

GitHub ob vsaki spremembi sam zgradi dve verziji:

- **TAK Test J8** – zgrajen z JUCE 8.0.14
- **TAK Test J7** – zgrajen z JUCE 7.0.12

Vsaka je v formatih VST3 in AU, za Intel in Apple Silicon, za macOS 10.11 ali novejši.

## Prenos

Odpri zavihek **Releases** → **TAK Test (zadnja gradnja)** in prenesi `TAK-Test-J8.zip` in `TAK-Test-J7.zip`.

## Namestitev (Mac)

1. Odpakiraj obe zip datoteki.
2. V Finderju izberi **Go → Go to Folder…** in vpiši `~/Library/Audio/Plug-Ins/VST3`. Vanjo povleci obe datoteki `.vst3`.
3. Ponovi za `~/Library/Audio/Plug-Ins/Components` in vanjo povleci obe datoteki `.component`.
4. Ponovno zaženi Studio One. Plugin najdeš med efekti pod imenom **TAK Kolektiv**.

## Kaj preveriti

- Ali se odpre: J8 VST3, J8 AU, J7 VST3, J7 AU?
- Ali gumb spreminja glasnost in ali se merilnik premika?
- Kaj piše v spodnji vrstici plugina (JUCE verzija, format, Intel/Apple Silicon, macOS)?
