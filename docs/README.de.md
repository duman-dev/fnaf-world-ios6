# FNaF World für iOS 6

[English](../README.md) | [Türkçe](README.tr.md) | [Deutsch](README.de.md)

**Download (unsignierte IPA): [Game Jolt](https://gamejolt.com/games/fnafworldios6/1125065)**

![FNaF World für iOS 6](banner.jpg)

![iOS 6.0+](https://img.shields.io/badge/iOS-6.0%2B-blue) ![ARMv7](https://img.shields.io/badge/arch-ARMv7-orange) ![OpenGL ES 2.0](https://img.shields.io/badge/OpenGL%20ES-2.0-green) ![Lizenz MIT](https://img.shields.io/badge/Code-MIT-lightgrey)

Ein inoffizieller, nativer Port von *FNaF World* für iOS 6, gebaut für den iPod touch der 5. Generation. Die Android-Version ist ein Clickteam-Fusion-2.5-Export und braucht einen Java/Dalvik-Host, libgdx und Clickteams native Runtime; nichts davon gibt es unter iOS 6. Statt zu emulieren, baut dieses Projekt den Teil der Fusion-2.5-Runtime, den das Spiel nutzt (Event-Interpreter, Bewegungen, Kollisionen, Ebenen, Renderer), in C nach und verpackt ihn in eine kleine Objective-C-/OpenGL-ES-2.0-Schale.

Das Ergebnis ist eine IPA mit 47,85 MiB (das Android-APK hat 280,35 MB), die auf einem iPod touch 5 in den meisten Szenen mit 30 fps läuft und in den aufwendigsten auf etwa 20 fps fällt.

Dieses Repository enthält **nur Quellcode, Skripte und Dokumentation**. Das Spiel selbst ist nicht enthalten. Zum Bauen der App brauchst du deine eigene Kopie des Android-APKs. Siehe [Rechtliches](#-rechtliches).

Die Engine wurde für dieses eine Spiel geschrieben. Andere Fusion-Titel laufen vielleicht, aber fehlende Funktionen müssen dann ergänzt werden.

## 📑 Inhalt

1. [Download und Installation](#-download-und-installation)
2. [Leistung](#-leistung)
3. [Architektur](#-architektur)
4. [Paketgröße](#-paketgröße)
5. [Rendering und Speicher](#-rendering-und-speicher)
6. [Steuerung](#-steuerung)
7. [Debug-Menü](#-debug-menü)
8. [Prüfung der Binärdatei](#-prüfung-der-binärdatei)
9. [Aus dem Quellcode bauen](#-aus-dem-quellcode-bauen)
10. [Aufbau des Repositorys](#-aufbau-des-repositorys)
11. [Testumgebung](#-testumgebung)
12. [Status und bekannte Probleme](#-status-und-bekannte-probleme)
13. [Rechtliches](#-rechtliches)
14. [Bilder vom Gerät](#-bilder-vom-gerät)

## 📥 Download und Installation

Die IPA wird über [Game Jolt](https://gamejolt.com/games/fnafworldios6/1125065) verteilt, nicht in diesem Repository. Sie ist **unsigniert**, deshalb ist für die Installation ein Jailbreak nötig:

1. Das Gerät auf iOS 6.x bringen und jailbreaken (zum Beispiel mit [Legacy iOS Kit](https://github.com/LukeZGD/Legacy-iOS-Kit), das ältere Geräte abdeckt).
2. Eine zu deiner iOS-Version passende AppSync-Version installieren. Sie sorgt dafür, dass `installd` unsignierte Apps akzeptiert.
3. Die IPA aufs Gerät kopieren und mit einem Dateimanager, der IPAs öffnet (Filza, iFile), oder mit `ipainstaller` installieren.
4. Alternativ mit dem eigenen Zertifikat neu signieren, sofern dein Signierwerkzeug deine iOS-Version unterstützt.

Die App läuft nur im Querformat. Referenzgerät ist der iPod touch 5. Auf dem iPad wird sie mit schwarzen Balken oben und unten dargestellt (Berührungen auf den Balken werden ignoriert) und ist nur wenig getestet; iPod und iPhone nutzen den ganzen Bildschirm.

## 🚀 Leistung

Gemessen auf einem iPod touch 5 (Dual-Core-A5, 512 MB RAM, iOS 6.1.3) mit dem eingebauten FPS-Zähler (Debug-Menü, "Show FPS"). Das sind Beobachtungen von Hand, kein Benchmark:

| Szenentyp | Typische Bildrate |
|---|---|
| Oberwelt, Menüs, die meisten Kämpfe | 30 fps |
| Aufwendigste Szenen (Siegesbildschirme, viele Partikel) | etwa 20 fps |

Die Spiellogik läuft in festen 33-ms-Schritten (30 Hz), getaktet von einem `CADisplayLink` mit `frameInterval = 2`. Fusions Zähler und Timer gehen bei variablen Zeitschritten kaputt, deshalb laufen bei langsamen Frames Aufholschritte (höchstens zwei pro Frame). Die Spielgeschwindigkeit bleibt daher korrekt, solange die Bildrate über etwa 15 fps liegt; darunter wird das Spiel langsamer, statt Logik zu überspringen.

Was den Unterschied gemacht hat, grob nach Wirkung sortiert:

* **Kleinere Texturen.** Sprites liegen mit 0,6x in RGBA4444 vor. Das senkt Speicher- und Upload-Kosten gegenüber vollem RGBA8888 um etwa den Faktor 5.
* **Kleinerer Backbuffer.** Der Bildschirm wird mit etwa 800 px Breite in einen RGB565-Puffer gerendert statt in die native Auflösung von 1136 x 640.
* **Culling.** Objekte außerhalb des Bildes, völlig transparente Objekte und nicht sichtbare gekachelte Hintergründe werden übersprungen, bevor sie den Batcher erreichen.
* **Batching.** Ein dynamischer Quad-Puffer (1500 Quads) und ein Draw-Call pro Textur-/Blend-Abschnitt.
* **Textur-Streaming.** Ein LRU-Cache mit RAM-Budget, höchstens 10 Dekodierungen pro Frame, eine Aufwärmliste aus skriptgesteuerten Durchläufen und ein kleines Vorladen pro Frame.
* **Audio.** Sound-Player werden wiederverwendet statt neu erzeugt, Sound-Pfade werden zwischengespeichert.

Die Füllrate wurde mit dem Pixelzähler der Desktop-Testumgebung gemessen: etwa 1,7 bis 1,9 Bildschirme Überzeichnung in normalen Szenen und etwa 3,8 im Siegesbildschirm, dem schlimmsten gefundenen Fall. Auf dem Gerät selbst konnte ich nicht profilieren; die obige Reihenfolge ist daher eine begründete Vermutung.

## 🧱 Architektur

Der Android-Build ist ein Clickteam-Fusion-Export: ein Java/Dalvik-Host (`classes.dex`, 6,1 MB) auf libgdx und Clickteams nativen Bibliotheken (`libRuntimeNative`, `libES{1,2,3}Renderer`, für vier ABIs), die eine einzige 219-MB-Datendatei (`application.ccn`) interpretieren. Der Port lässt diesen ganzen Stapel weg.

| Schicht | Umsetzung |
|---|---|
| Spieldaten | `application.ccn` wird beim Build geparst. Die Bilderbank wird entfernt (`tools/strip_ccn.py` erzeugt `game.ccn`, 7,7 MB) und die Bilder werden in ein Sprite-Paket umgepackt |
| Runtime | `engine/fw_*.c`, etwa 5.100 Zeilen C: CCN-Lader, Eventgruppen-Interpreter (Bedingungen, Aktionen, Ausdrücke), Auswahllisten, Bewegungs-Engines, 1-Bit-Kollisionsmasken, INI-Dateien, Ebenen und Hintergründe |
| Host-Schale | `ios/`, etwa 650 Zeilen Objective-C (manuelle Referenzzählung): UIKit-View, `CADisplayLink`-Schleife, Touch-Eingabe, CoreText-Text, `AVAudioPlayer`-Audio |
| Renderer | OpenGL-ES-2.0-Batch-Renderer mit LRU-Textur-Cache (`PakStore`) |
| Werkzeuge | `tools/`, Python: CCN-Chunk-Parser, Bild-Extraktor, Pak-Builder, Kollisionsmasken-Builder, Audio-Konverter |

Die Engine entstand durch Beobachten des Laufzeitverhaltens der Runtime. Es ist kein Clickteam-Quellcode enthalten. Ein Teil der Arbeit bestand darin, Stellen zu finden, an denen das Verhalten subtil von dem abweicht, was die Daten nahelegen. Zum Beispiel:

* Negierte Touch-Bedingungen ("Berührung ist NICHT auf dem Objekt") müssen das Ergebnis umkehren. Wurde die Negation ignoriert, funktionierte der Bildschirm-Stick des Spiels nur in diagonalen Bändern.
* Aktionspunkte an gedrehten Sprites müssen mit dem Sprite mitdrehen.
* Bei Pinball-Bewegungen muss die Richtung durch die Aktion "Richtung setzen" ausdrücklich gesetzt werden, sonst fallen Objekte wie die Chica-Rainbow-Sprünge durch den Boden.
* Durch eine "Schießen"-Aktion versteckt erzeugte Objekte müssen sichtbar gemacht werden, sonst töten sie den Spieler unsichtbar.

## 📦 Paketgröße

| Komponente | Android-APK | iOS-IPA | Wie |
|---|---:|---:|---|
| `application.ccn` (Spieldaten und Bilderbank) | 219.360.521 B | `game.ccn` 7.722.056 B + `assets.pak` 25.685.917 B | Bilderbank entfernt; etwa 7.300 Sprites zugeschnitten, dedupliziert, auf 0,6x skaliert, als vormultipliziertes, gedithertes RGBA4444 mit zlib gespeichert |
| Audio (289 Dateien: wav, ogg, mp3) | 52.398.681 B | 21.491.929 B (257 `.caf`, 33 `.m4a`) | Sounds unter 10 s werden IMA4-ADPCM-`.caf` (22,05 kHz mono); längere AAC-`.m4a` (48 kbps stereo) |
| `classes.dex` | 6.083.196 B | keine | Dalvik-Host nicht nötig |
| `lib/*.so` (libgdx, Clickteam-Runtime, 4 ABIs) | 11.680.172 B | keine | ersetzt durch die native ausführbare Datei mit 195.260 B |
| Schriften | 2.225.268 B | 4 TTFs, unverändert aus deinem APK kopiert | keine |
| **Gesamte Datei** | **280.352.992 B** | **50.174.323 B (47,85 MiB)** | etwa 5,6x kleiner |

## 🎨 Rendering und Speicher

* **Backbuffer.** Etwa 800 px breit, RGB565, vom Compositor auf den Bildschirm skaliert. Auf 16:9-Bildschirmen wird das 5:3-Spiel zum Füllen gestreckt (etwa 7 % Verzerrung); auf dem iPad wird stattdessen mit Balken dargestellt.
* **Textur-Cache.** Sprites bleiben im Paket komprimiert und werden bei Bedarf dekodiert und in GL hochgeladen. Das Budget beträgt 20 % des physischen RAMs, begrenzt auf 24 bis 64 MB. Die am längsten ungenutzten Texturen werden zuerst verdrängt; bei einer Speicherwarnung werden der gesamte Cache und die ruhenden Sound-Player verworfen.
* **Originalkoordinaten.** Die Engine behält die ursprünglichen Bildgrößen, Hotspots (`images.inf`) und 1-Bit-Kollisionsmasken (`masks.bin`), die Spiellogik ist von der 0,6x-Grafik daher unberührt.
* **Fester Schritt.** Siehe [Leistung](#-leistung).

## 🎮 Steuerung

Die ursprüngliche Touch-Steuerung war für einen größeren Bildschirm und ein anderes Event-Layout entworfen. Der Port ändert sie so:

* **Fester Bildschirm-Stick.** Der gesamte linke Streifen des Bildschirms gilt als Stick, der Fingerwinkel wird exakt verwendet (32 Richtungen) und die Laufgeschwindigkeit ist konstant.
* **Größere HUD-Buttons.** Die oberen Buttons (party, chips, bytes, options) sind vergrößert und ihre Trefferflächen vergrößert.
* **Vier Stick-Modi**, im Debug-Menü umschaltbar und zwischen Starts gespeichert:

| Modus | Verhalten |
|---|---|
| Smooth (Standard) | Feste Basis, exakter Fingerwinkel, konstante Geschwindigkeit |
| Classic | Die Stick-Logik des Originalspiels, bewegliche Basis |
| Analog | Die Geschwindigkeit folgt der Zugweite des Daumens (wie im Foxy-Flugzeug-Level) |
| D-Pad | Vier Pfeile; Daumen gleiten lassen wechselt die Richtung, mit Hysterese, damit es an den Grenzen nicht flackert |

## 🔧 Debug-Menü

Fünfmal schnell in die linke obere Ecke des Bildschirms tippen. Das Menü enthält:

* **Zu Bildschirm springen:** Start, Slots, Party, Overworld, Underground 1-4, Shop, Fishing, Clock room, Foxy fighters, Chica rainbow.
* **Gameplay:** No encounters, Force battle, Kill enemies.
* **Show FPS:** ein Bildzähler, gemittelt über eine halbe Sekunde (grün ab 25 fps, gelb ab 15, darunter rot).
* **Cheats, alle standardmäßig aus und zwischen Starts gespeichert:** All characters, Unlimited tokens, All trophies.
* **Joystick mode:** schaltet durch die vier oben genannten Modi.
* **Reparatur-Werkzeuge:** Reset trophies, Reset party 1-8, Wipe this save.

Das Menü zeigt außerdem die aktuelle Frame-Nummer und eine Spielvariable, was in Fehlerberichten hilft.

## 🔍 Prüfung der Binärdatei

Aus dem finalen Build mit der iOS-Cross-Toolchain (`lipo`, `otool`, `size`) und dem `file` des Hosts erfasst. Die App ist eine native ARMv7-Datei mit einem einzigen Slice; sie bindet weder eine Web-View noch eine Skript-Engine ein. Die Ausgaben stehen unverändert in der englischen README: [Binary verification](../README.md#-binary-verification).

Kurz: `Mach-O armv7 executable`, `LC_VERSION_MIN_IPHONEOS 6.0`, `__TEXT` 147.456 B, ausführbare Datei 195.260 B, 0 Verknüpfungen zu WebKit oder JavaScriptCore. Eingebundene Frameworks: UIKit, Foundation, QuartzCore, OpenGLES, CoreText, CoreGraphics, AVFoundation, AudioToolbox und libz.

## 🔨 Aus dem Quellcode bauen

Du brauchst deine eigene Kopie des Android-APKs. Nichts daraus wird hier verteilt.

Voraussetzungen: ein Linux-Rechner mit iOS-Cross-Toolchain (clang und ld für `armv7-apple-ios6.0`, zum Beispiel aus [cctools-port](https://github.com/tpoechtrager/cctools-port) gebaut) und ein iPhoneOS-SDK. Die Standardpfade in `ios/build.sh` sind `~/tools/ios/swift/linux/iphone/bin` und `~/tools/ios/sdks/iPhoneOS9.3.sdk`; mit `TOOLCHAIN` und `SDK` änderbar. Außerdem: Python 3 mit `numpy` und `pillow`, `unzip`, `ffmpeg`, `ffprobe` und `bc`.

```sh
# 1. Dein APK in das iOS-Asset-Set umwandeln (etwa 1,5 Minuten).
#    Erzeugt game.ccn, assets.pak, images.inf, masks.bin, Audio, Schriften, Icons
#    (und das Easter Egg des Titelbildschirms, wenn art/dog_cut.png vorhanden ist).
tools/prepare_assets.sh /path/to/your/game.apk

# 2. Optional: Textur-Aufwärmliste, aufgezeichnet mit der Headless-Testumgebung.
tools/make_hot.sh                 # schreibt build/hot.bin

# 3. Kompilieren und die unsignierte IPA packen.
cd ios && ./build.sh              # schreibt build/FW6-unsigned.ipa
```

Alles, was aus dem APK entsteht, landet in `build/`, `raw/`, `extracted/` und `ios/resources/`; all das wird von git ignoriert.

## 📁 Aufbau des Repositorys

| Pfad | Inhalt |
|---|---|
| `engine/fw_*.c`, `engine/fw*.h` | Die Fusion-Runtime in C: Lader, Events, Bedingungen, Aktionen, Ausdrücke, Bewegungen, Kollisionen, Zeichnen, Joystick, HUD, Debug-Menü, Easter Egg |
| `engine/host_linux.c`, `engine/main_linux.c`, `engine/Makefile` | Desktop-Testumgebung: Software-Renderer und skriptbarer Treiber |
| `engine/dev/` | 159 skriptgesteuerte Treiber zum Reproduzieren und Regressionstesten des Verhaltens |
| `ios/` | UIKit-Schale (`FWGameView`), GLES2-Renderer und Audio (`Host`), Textur-Cache (`PakStore`), `Info.plist`, `build.sh` |
| `tools/` | Asset-Pipeline: CCN-Parser, Bild-Extraktion, Pak-Builder, Masken-Builder, Audio-Konvertierung, Icon-Helfer |
| `art/dog_cut.png` | Originalgrafik für das Easter Egg im Titelbildschirm |
| `docs/` | Banner, Gerätefotos, übersetzte READMEs |

## 🧪 Testumgebung

Die Engine lässt sich auch auf dem Desktop mit einem Software-Renderer bauen, sodass sich das Verhalten ohne Gerät prüfen lässt:

```sh
cd engine
make fwtest && ./fwtest 2 s90 pmenu.ppm   # bei Frame 2 starten, 90 Schritte laufen lassen, Schnappschuss schreiben
make debug                                # -DFW_DEBUG aktiviert die FWENV-Debug-Schalter
make dev/dbg50 && ./dev/dbg50             # einen der skriptgesteuerten Treiber bauen und ausführen
```

Die meisten Fehler dieses Ports wurden so gefunden und behoben: eine Szene mit skriptgesteuerter Eingabe antreiben, Objektpositionen und Event-Traces ausgeben, mit dem Original vergleichen und dann auf dem Gerät bestätigen.

## 📌 Status und bekannte Probleme

Dies ist die erste stabile Version, die Entwicklung geht weiter. Bekannte Lücken:

* Fusion-Frame-Shader-Effekte (der Scanline- und "Bright"-Look in manchen Bereichen) sind nicht umgesetzt.
* Kreisbewegung (im Abspann verwendet) und einige selten genutzte Aktionen sind nicht umgesetzt.
* Die aufwendigsten Szenen laufen mit etwa 20 fps.
* Die iPad-Unterstützung ist nur wenig getestet.

Fehlerberichte sind willkommen. Gib Gerät, iOS-Version, deine Tätigkeit und die im Debug-Menü angezeigte Frame-Nummer an.

## 📜 Rechtliches

* *Five Nights at Freddy's* und *FNaF World*, einschließlich aller Figuren, Grafiken, Musik und Daten, gehören **Scott Cawthon**. Der für die Entwicklung genutzte "Fixed"-Android-Build stammt von Flush. Clickteam Fusion ist ein Produkt von Clickteam.
* Dies ist ein inoffizielles, kostenloses, nichtkommerzielles Fanprojekt zu Zwecken der Bewahrung und Bildung. Es steht in keiner Verbindung zu den genannten Parteien und wird von ihnen nicht unterstützt.
* Dieses Repository enthält eigenen Quellcode, Skripte und Dokumentation sowie eine Originalgrafik für das Easter Egg im Titelbildschirm. Es enthält **weder** das Spiel, noch Spieldaten, Audio, Schriften oder eine ausführbare Datei; die IPA wird hier nicht verteilt.
* Das Banner und die Gerätebilder zeigen das Spiel im Betrieb und enthalten deshalb zwangsläufig seine Grafiken. Sie dienen allein der Dokumentation dieses Projekts.
* Nutze den Port nur mit einer Kopie des Spiels, die du nutzen darfst. Wenn du Rechteinhaber bist und Bedenken hast, eröffne bitte ein Issue.
* Der Quellcode steht unter der [MIT-Lizenz](../LICENSE). Die Lizenz gilt nicht für das Spiel oder etwas daraus Extrahiertes.

Portiert von Duman dev.

## 📸 Bilder vom Gerät

Fotografiert auf einem iPod touch der 5. Generation mit iOS 6.1.3.

<table>
<tr>
<td width="50%"><img src="screenshots/title-screen.jpg" alt="Titelbildschirm"><br>Titelbildschirm</td>
<td width="50%"><img src="screenshots/overworld.jpg" alt="Oberwelt mit dem Bildschirm-Stick"><br>Oberwelt mit dem Bildschirm-Stick</td>
</tr>
<tr>
<td width="50%"><img src="screenshots/battle-victory.jpg" alt="Siegesbildschirm nach dem Kampf"><br>Siegesbildschirm nach dem Kampf</td>
<td width="50%"><img src="screenshots/save-slots.jpg" alt="Speicherplätze"><br>Speicherplätze</td>
</tr>
<tr>
<td width="50%"><img src="screenshots/debug-menu.jpg" alt="Debug-Menü"><br>Debug-Menü (fünf Tipper in die linke obere Ecke)</td>
<td width="50%"></td>
</tr>
</table>
