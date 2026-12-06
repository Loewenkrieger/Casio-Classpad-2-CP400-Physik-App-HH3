# Physik LK Native

Native Beta `2.0.0-beta.12` fuer Hollyhock 3 mit einer schwarz-weiss-grauen Oberflaeche,
Formelassistenten und wissenschaftlichen Skizzen.
Native C++20-App mit dem HH3-SDK und der Werkzeugbasis von Mathe Vektor.
Die App startet direkt als `physik.hh3`; PythonExtra wird nicht benoetigt.

Das [Beta.12-Paket](https://github.com/Loewenkrieger/Casio-Classpad-2-CP400-Physik-App-HH3/releases/tag/v2.0.0-beta.12)
ist eine Vorabversion. Der Geraetetest fuer Beta.12 steht aus. Die bisherige Python-Version
bleibt separat als v1.0.0 verfuegbar.

## Verfügbar

- Hauptmenü, Touch-/Tastenbedienung, Scrollen und Beenden zum Launcher.
- Theorie und Formelsuche nach Themen mit den Oberthemen der Unterrichtsordner.
  591 Wissenskapitel, darunter 23 zusaetzliche Theorieartikel und zwei Zusatzformelkarten
  zu Wellen, Quanten- und Atomphysik. Beide Formelsuchen enthalten 445 Formel-/Ergaenzungskarten.
- Zusaetzlich **Formeln A-Z**: direkt 184 alphabetisch sortierte, themenuebergreifende Groessen
  und die zugehoerigen Formeln und Ergaenzungsartikel.
- **Formelassistent**: Eine Zielgroesse suchen oder nur vorhandene Angaben markieren
  und sehen, was damit berechenbar ist. Formeln, Zwischenschritte, fehlende Angaben
  und notwendige Modellannahmen bleiben einzeln nachlesbar.
- 80 Abbildungen: alle 39 bisherigen Bilder plus 41 eigene wissenschaftliche Skizzen.
- Rückkehr aus der Bildansicht zur bisherigen Textposition.
- Native Leser für alle bestehenden Verzeichnisse, Kapitel und Medien.

- Die bisherigen 17 Rechnerkategorien mit 163 festen Formeln und vier Planck-Messreihen:
  je zwei Punkte oder 3-10 Punkte fuer `f / U_G` und `lambda / E_kin`.
- Touch-Zahlentastatur, wissenschaftliche Schreibweise und Einheitenwahl.
- Zusaetzlich **Kinematik: beschleunigt** mit sieben nativen Rechenmasken und
  mehreren Ergebnissen je Rechnung. Diese 174 Funktionen bleiben erhalten;
  zusammen mit den 275 weiteren Masken sind es 449 Funktionen in 53 Kategorien.
- Neu: harmonische Wellengleichung,Schwebung sowie Lage und Auswertung von Doppelspaltminima.
- Neue Rechner fuer Fall/Wurf, Bremsen, Begegnungen, Energie, Stoesse und Kreisbewegung;
  Felder, Teilchenbahnen, RC/RL und Transformator; exakte Wellenoptik;
  Diagramme, Messreihen, Wechselstrom, Daempfung und drei numerische Modelle.
- Ergebnisdiagramme mit Cursor, Wertetabelle und einstellbaren Achsen.

Der bisherige Inhalt von `wissen.txt` bleibt als bytegleicher Anfangsbereich erhalten.
Die neue Paketdatei enthaelt dahinter einen getrennt gekennzeichneten und geprueften
Ergaenzungsbereich. Die bisherigen 39 Medieninhalte bleiben unveraendert; `bilder.dat`
enthaelt zusaetzliche Skizzen und deshalb neue Positionen und eine neue Paketkennung.
Die bisherigen Formeln werden beim Bauen in festen C++-Code uebersetzt;
auf dem ClassPad gibt es weder Python-Ausfuehrung noch `eval()`.
Die Beschreibungen und Eingabekataloge der 275 weiteren Masken werden ebenfalls
byteindiziert aus `wissen.txt` geladen, jeweils nur fuer die aktive Kategorie.
Die Unterrichtsnavigation liegt in einem eigenen geprueften Datenbereich;
es wird immer nur die gerade geoeffnete Menueebene geladen.
Formelregeln und Rechner-Hinweise liegen ebenfalls byteindiziert in `wissen.txt`.
Die Datei ist ein erzeugtes Datenpaket mit Texten, Indizes und einem kompakten
binaeren Regelbereich. Nicht im Texteditor veraendern; Anpassungen gehoeren in
die Entwicklungsquellen unter `sources`, danach wird das Paket neu gebaut.
Beziehungen werden nicht aus Erklaertexten erraten; Modelle und Rechenrichtungen
sind ausdruecklich festgelegt. Ungleichungen ergeben keine scheinbar eindeutigen Werte.
Die festen Berechnungen und ihre Eingabepruefungen bleiben nativer C++-Code.
Die erzeugte
`equations.inc`, die Python-Referenz und deren eingefrorene Datensaetze bleiben unveraendert.

## Auf dem ClassPad testen

1. [`physik_hh3_native_v2_0_0_beta_12_public.zip`](https://github.com/Loewenkrieger/Casio-Classpad-2-CP400-Physik-App-HH3/releases/download/v2.0.0-beta.12/physik_hh3_native_v2_0_0_beta_12_public.zip) entpacken.
2. `physik.hh3`, `wissen.txt` und `bilder.dat` gemeinsam ins Hauptverzeichnis
   des Taschenrechners neben `run.bin` kopieren. PythonExtra ist nicht nötig.
3. Im HH3-Launcher **Physik LK Native** öffnen.
4. Unter **Theorie > 11 Quantenphysik** im Unterthema zu Materiewellen
   **De Broglie und Modellgrenzen** oeffnen, etwas scrollen und EXE druecken.
5. Elektronenbeugungsröhre und Beugungsringe mit links/rechts durchblättern.
6. Mit Zurück/Clear zum Artikel zurückkehren; die Textposition soll erhalten bleiben.
7. Unter **11 Quantenphysik** im Artikel **Doppelspalt mit Quantenobjekten** die
   Punkt-/Streifenabbildung und unter **12 Grundlagen Atomphysik** im Artikel
   **Emission, Absorption und Serien** das Linienspektrum pruefen.
   Bilder sollen vollstaendig und farblich korrekt sein.
8. Mehrfach zwischen Ansichten wechseln, danach über Beenden zum Launcher zurückkehren.

Das ZIP enthaelt genau `physik.hh3`, `wissen.txt` und `bilder.dat`.
Alle drei Dateien gehoeren gemeinsam in denselben Ordner. Auch beim Update
alle drei zusammen ersetzen: Aeltere Wissensdateien enthalten die neue Navigation nicht.
`cinput.py`, `gint.py`
und PythonExtra sind nicht erforderlich.

## Formelassistent

Beim Einstieg stehen zwei Arbeitsweisen zur Auswahl:
**Zielgroesse suchen** und **Was kann ich berechnen?**.

### Allgemeine Groessen

61 zusaetzliche Sammeleintraege wie **f - Frequenz, alle Arten** stehen alphabetisch
zwischen den bisherigen konkreten Groessen. Alle 622 Groessen wurden geprueft;
eindeutig eigene Bedeutungen bleiben getrennt, beispielsweise Strom und Lichtintensitaet,
Ladung und Guete sowie Frequenz und Frequenzbreite. Die konkreten Eintraege bleiben erhalten.

- **Gesucht:** Eine allgemeine Groesse durchsucht alle zugehoerigen Zielarten.
  Die Uebersicht nennt den konkreten Zusammenhang und zeigt auch fehlende Angaben.
- **Gegeben:** Ein allgemeiner Haken steht fuer eine bekannte Groesse mit offener
  Zuordnung. Er bedeutet nicht, dass alle Arten gleichzeitig bekannt sind.
- Wege mit offener Zuordnung erscheinen unter **Unter Voraussetzungen**.
  **Zuordnen als** bestaetigt die im Weg verwendete Art und ersetzt den allgemeinen
  Haken durch diesen konkreten Eintrag. Andere Angaben bleiben erhalten.
- Allgemeine und konkrete Haken derselben Familie schliessen sich aus. Mehrere
  verschiedene konkrete Angaben derselben Familie sind weiterhin moeglich.

Beispiel: **Frequenz, alle Arten** kann als Photonenfrequenz zur Photonenergie
oder als Schwingungsfrequenz zur Periodendauer fuehren. Eine einzige solche Angabe
liefert aber nicht zugleich beide unabhaengigen Signalfrequenzen fuer eine Schwebung.
Jeder Weg behaelt dieselbe Zuordnung fuer dieselbe allgemeine Angabe bei.

### Was kann ich berechnen?

1. Vorhandene Groessen mit EXE oder Touch ankreuzen. Eine Zielgroesse ist nicht noetig.
2. **Ergebnisse anzeigen** oder unten **Ergebnisse** oeffnen.
3. Zusaetzlich erreichbare Groessen stehen mit Symbol und Bedeutung in einer Liste:
   direkt berechenbar, ueber Zwischenschritte oder unter Voraussetzungen.
4. Eine Groesse oeffnet die bekannten Loesungswege, Formelkarten und Rechnerverweise.
   Unbestaetigte Voraussetzungen muessen zum jeweiligen Modell passen.

Beispiel: **U - Elektrische Spannung** und **I - Stromstaerke** im Gleichstromkreis
liefern unter anderem **R - Ohmscher Widerstand** und **P - Elektrische Leistung**.
Gegebene Groessen, reine Naturkonstanten und Ziele mit fehlenden Angaben werden
nicht als neue Ergebnisse angeboten. Die Uebersicht entsteht in einer gemeinsamen
Vorwaertsauswertung; ausfuehrliche Wege werden erst beim Oeffnen einer Groesse gesucht.
Bei begrenztem Suchumfang erscheint ein Hinweis.

Zurueck erhaelt Auswahl und Listenposition. **Angaben** fuehrt direkt zur Auswahl;
nach Aenderungen werden die Ergebnisse neu ermittelt. Das gilt auch fuer bestaetigte
Modellannahmen. Die Angaben bleiben beim Wechsel zwischen beiden Arbeitsweisen
innerhalb derselben Assistentensitzung erhalten.

### Zielgroesse suchen

1. **Gesucht:** Im Formelassistenten die Zielgroesse direkt aus der Liste waehlen.
   Symbol, Bedeutung und Zusammenhang stehen zusammen; keine Buchstaben-Untermenues.
2. **Gegeben:** Vorhandene Angaben mit EXE oder Touch ankreuzen. Zuerst erscheinen
   passende Groessen; **Alle Groessen zeigen** erweitert die Liste. Bereits markierte
   Angaben bleiben erhalten. Ihre Anzahl steht oberhalb der Liste.
3. **Loesungswege:** Unten **Wege** antippen oder oben **Weiter: Loesungswege anzeigen**
   mit EXE oeffnen. Bis zu fuenf Wege erscheinen: direkt, ueber Zwischenschritte,
   unter Voraussetzungen oder mit fehlenden Angaben. Kurze Wege stehen zuerst.
4. Im Weg **Voraussetzungen pruefen** oeffnen und nur zutreffende Annahmen bestaetigen.
   Es erscheinen nur die fuer diesen Weg benoetigten Annahmen. Beim Zurueckgehen
   werden die Ergebnisse neu berechnet; widerspruechliche Varianten schliessen sich aus.
5. Ein Weg zeigt nummerierte Gleichungen sowie gegebene, hergeleitete und fehlende
   Groessen. Einzelne Schritte oeffnen die Formelkarte und einen passenden Rechner.
   Fehlende Groessen lassen sich mit derselben Auswahl als neues Ziel untersuchen.

Beispiel: Ziel **R - Ohmscher Widerstand** im Gleichstrom-Zusammenhang,
vorhanden **U - Elektrische Spannung** und **I - Stromstaerke**:
`R=U/I` ist direkt verwendbar. Die bisherige Auswahl bleibt beim Zurueckgehen erhalten.
**Angaben** fuehrt direkt zur Auswahl zurueck. Nach Aenderungen liefert **Wege**
frisch berechnete Ergebnisse; die Auswahl bleibt erhalten.

Der Assistent nimmt keine Zahlenwerte entgegen und rechnet keine ganzen Wege automatisch durch.
Rechenmasken werden separat ausgefuellt. Naturkonstanten stehen zur Verfuegung;
Materialwerte, Anfangswerte und Modellannahmen werden nicht stillschweigend ergaenzt.
Nenner, Wurzelargumente, Quantenzahlen und weitere Wertebereiche muessen vor einer
Zahlenrechnung geprueft werden; die festen Rechner haben eigene Eingabepruefungen.
Bei begrenztem Suchumfang wird darauf hingewiesen; es wird keine Vollstaendigkeit aller
denkbaren algebraischen Umstellungen behauptet. Fits, Messreihen und Simulationen bleiben eigene Verfahren.

**Weitere Beziehungen** zeigt Definitionen, Ungleichungen und Verfahren mit Erklaerungen
und zugehoeriger Formelkarte. 105 Voraussetzungen stehen zur Verfuegung; die Kapazitaet
betraegt 128. Unterschiedliche Modelle wie erste Fizeau-Verdunkelung und erstes
Wiedererscheinen bleiben getrennt und koennen nicht zugleich bestaetigt werden.

Der Formelabgleich fuer die zusaetzlichen Theoriekarten steht nach dem Build unter
`build/BETA9_FORMELABGLEICH.md`.

## Rechner bedienen

Werte einzeln eingeben und **Weiter** oder EXE druecken. Links/hoch fuehrt zum
vorherigen Feld. **Rechnen** berechnet das Ergebnis.

**Einheit** beziehungsweise die Taste `U` oeffnet eine direkt waehlbare Liste.
Touch oder Pfeiltasten und EXE bestaetigen die Einheit; Zurueck/Abbruch veraendert nichts.
Der Zahlenwert bleibt stehen: `500` mit `nm` bedeutet `500 nm`, nicht `500 m`.
Unter dem Feld zeigt **SI:** die Umrechnung, beispielsweise `5e-7 m`.
Auch **pm** steht in allen Laengen-/Wellenlaengenfeldern bereit: `1 pm = 1e-12 m`.
Bei Energien stehen J, kJ, mJ, uJ, nJ, eV, keV und MeV zur Auswahl.
Beim Photoeffekt ist `E_kin,max` die maximale kinetische Elektronenenergie.

Alle Rechner verwenden denselben Katalog mit 37 Einheitenfamilien und 138 Optionen.
Jedes Feld behaelt seine Einheit beim Weiter-/Zurueckgehen. Bei Anzahlen und
einheitenlosen Angaben gibt es keine unpassende Auswahl. Fehlermeldungen haben Vorrang
vor der SI-Vorschau; unvollstaendige Eingaben wie `1E-` zeigen noch keine Vorschau.
Ergebnisse behalten ihre bisherigen Einheiten und zusaetzlichen Umrechnungen.
Diagrammachsen bleiben in den am Diagramm angezeigten Einheiten; **Auto** bleibt unveraendert.
`E` erlaubt Eingaben wie `6.626E-34`, **DEL** loescht. Nach einem Ergebnis ersetzt
die erste neue Ziffer den bisherigen Feldinhalt.

Bei Planck-Messreihen sind THz, nm und eV vorbelegt. Die vier bisherigen Ablaeufe
bleiben erreichbar; die neuen Auswertungen ergaenzen Grenzwellenlaenge, Diagramm,
Residuen und statistische Standardfehler. Die hinterlegten Konstanten bleiben unveraendert.

## Neue Funktionen finden

Die zusaetzlichen Kategorien stehen unter **Physik-Rechner** hinter den bisherigen
Eintraegen. Mit rechts/links wird seitenweise, mit hoch/runter zeilenweise geblaettert;
die Liste laesst sich auch mit Touch verschieben. Eine vollstaendige Liste mit
Menuebezeichnungen steht im Entwicklungsverzeichnis `build/native-catalog.json`.

## Theorie und Formeln finden

- **Theorie > Oberthema > Unterthema > Artikel**
- **Formeln nach Themen > Oberthema > Unterthema > Formel**
- **Formeln A-Z > Groesse > Formel**, ohne Buchstaben-Untermenues.

Die Oberthemen folgen der Unterrichtsreihenfolge von **00 Kinematik** bis
**12 Grundlagen Atomphysik**. Hinzu kommen **Abiturvorbereitung** und **Sonstiges**.
Groessen tragen Symbol und Bedeutung, beispielsweise **U - Spannung**.
Fachuebergreifende Artikel sind an mehreren passenden Stellen verlinkt, aber nur
einmal gespeichert. Neue und bisherige Inhalte stehen gemeinsam in den Fachgruppen;
es gibt keine getrennten `Neu:`-Listen mehr. Zurueck stellt Auswahl und Listenposition
wieder her, auch nach einem Artikel oder einer Abbildung.
Annahmen und Vorzeichenkonventionen stehen bei den Ergebnissen.

**Formeln A-Z** zeigt die Groessen unabhaengig von Unterrichtsthemen.
Sortiert wird nach dem Formelzeichen ohne Vorrang fuer Gross- oder Kleinbuchstaben.
Symbol und ausgeschriebene Bedeutung bleiben sichtbar: beispielsweise
`a - Beschleunigung`, `A - Flaeche` und `A_s - Schwingungsamplitude`.
Gleichnamige Zeichen mit verschiedenen Bedeutungen bleiben getrennt.
Griechische Zeichen folgen ihrer Schreibweise: `Delta` unter D, `omega` unter O.
Es erscheinen nur Buchstaben mit Eintraegen. Mehrfachverweise aus verschiedenen
Unterrichtsthemen werden innerhalb einer Groesse zusammengefasst.

Zusammengehoerige Rechnungen liefern mehrere Groessen mit Einheiten. Nicht zulaessige
Zustaende, unerreichbare Ziele und mehrdeutige Faelle werden kenntlich gemacht.
Reibungszahlen, Materialwerte und `g` sind Modellparameter, keine automatisch
ermittelten Messwerte. Fachliche Begruendungen und Versuchsbeobachtungen bleiben
Teil der Schulaufgabe.

## Diagramme und Messreihen

- Im Ergebnis **Diagramm** oder EXE oeffnet die Grafik; **Tabelle** zeigt die Werte.
- Links/rechts bewegt den Cursor. Hoch/runter oder **Ansicht** waehlt weitere Grafiken.
- Ein Tippen in die Zeichenflaeche waehlt den naechsten Datenpunkt in x-Richtung.
- **Achsen** aendert Minima/Maxima in den angezeigten Einheiten. Minimum muss kleiner
  als Maximum sein; Abbruch erhaelt die vorige Ansicht und die Recheneingaben.
- Achsengrenzen bleiben fuer jede Grafik erhalten. **Auto** beziehungsweise `S`
  setzt die aktuelle Grafik auf automatische Skalierung zurueck.
- EXE wechselt zwischen Grafik und Tabelle. Zurueck fuehrt zum Ergebnis und dann
  wieder zu den unveraenderten Eingaben.

Allgemeine Messreihen umfassen 2-40 Punkte, Planck-Reihen weiterhin hoechstens zehn.
Messwerte werden manuell eingegeben; fotografierte Diagramme werden nicht erkannt.
Physikalische Vorlagen besitzen feste Achsengroessen und passende Einheiten.
Allgemeine Zahlenfits sind dimensionslose Auswertungen.
Fuer Ableitung und Integration muessen x-Werte streng aufsteigen. Flaechen sind
vorzeichenbehaftete Trapeznaeherungen; Steigungen sind Differenzenquotienten.

Fits sind ungewichtet. Statistische 1-sigma-Fehler ab drei Punkten beruhen auf
Residuen und Modellannahmen; sie sind keine vollstaendige experimentelle Unsicherheit.
Zwei Punkte liefern keinen Streuungsfehler. Nicht zulaessige Logarithmen und gleiche
x-Werte werden abgewiesen. Millikan-Vorlagen erlauben alle 32 Originalmessungen.

## Feste Simulationen

Enthalten sind die drei Modelle aus den Abituraufgaben Sachsen 2013 C1 (RL),
2014 C2 (Federwagen mit Reibung) und 2016 C1 (Fallkegel mit Luftwiderstand).
Parameter, Anfangswerte und Schrittweite sind einstellbar. Zusaetzliche Masken
passen die jeweils vorgesehene Groesse innerhalb eines eingegebenen Intervalls an.

RK4 und ein Kontrolllauf mit halber Schrittweite pruefen die numerische Aufloesung.
Maximal 50.000 Integrationsschritte insgesamt und hoechstens 400 Punkte je Kurve
begrenzen Rechenaufwand und Speicher. Wichtige Ereignisse werden innerhalb eines
Schritts lokalisiert; ein Wagen faehrt nach Stillstand nicht kuenstlich rueckwaerts.
Die 19 MoeBIUS-Projekte sind Referenzen, keine ausfuehrbaren Dateien dieser App.

Die elektrische Stromresonanz, die mechanische Auslenkungsresonanz und der
Scheitelwert einer Sinusschwingung sind verschiedene Groessen und werden getrennt benannt.

## Pruefstatus

Die native Basis wurde mit alpha.2 am Geraet bestaetigt: Dateien werden gefunden, Bilder laden schnell
und vollstaendig, die Navigation funktioniert gut. Es liegen keine gemessenen
Zeitwerte und keine vollstaendige Hardwarepruefung aller Funktionen vor.

Die vollstaendigen Menues und Rechnerfunktionen kamen mit alpha.3 hinzu.
**Eine vollstaendige Hardwarepruefung dieser Beta steht noch aus.**
Geeignete Stichproben:

1. **Physik-Rechner > Grundgroessen > T aus f**: `2 Hz` ergibt `0.5 s`.
2. **Quanten: Photonen > Photonenergie aus lambda**: `500 nm` ergibt etwa `2.47968 eV`.
3. Einheiten, Rueckkehr zu Eingaben sowie Fehlermeldung bei `f = 0` testen.
4. Planck-Messreihe `f / U_G`, zwei Punkte: `600 THz / 0.481400618 V` und
   `700 THz / 0.894967388 V` ergeben etwa `6.62607e-34 Js` und `2 eV`.
5. Beide Formelsuchen oeffnen und abschliessend ueber **Beenden** zum Launcher wechseln.

PC-Tests sind keine Hardwarefreigabe.

## Paket 1A testen

Unter **Physik-Rechner > Kinematik: beschleunigt** stehen am Ende der
Kategorienliste sieben Masken. Zeitangaben gelten seit Beginn der betrachteten
Phase; `x0` ist der Anfangsort auf einer gewaehlten positiven Achse. Negative
Geschwindigkeiten und Beschleunigungen sind erlaubt. Die Beschleunigung bleibt konstant.

| Maske | Eingabereihenfolge | Ausgabe |
| --- | --- | --- |
| Verlauf | x0, v0, a, t | x, Delta_x, v, Weglaenge |
| Zeit bis Ort | x0, v0, a, x | Alle zukuenftigen Zeiten mit Geschwindigkeit |
| Zeit bis Geschwindigkeit | v0, a, v | Zeit und Ortsaenderung |
| a aus Geschwindigkeiten | v0, v, t | a und Ortsaenderung |
| a aus Orten | x0, v0, t, x | a und Endgeschwindigkeit |
| v0 aus Orten | x0, a, t, x | Anfangs- und Endgeschwindigkeit |
| a aus Strecke | v0, v, Delta_x | a und Bewegungsdauer |

Laengen bieten m/km/cm/mm, Zeiten s/min/h/ms, Geschwindigkeiten m/s und km/h.
Ergebnisse erscheinen in SI-Einheiten. Einheitenwechsel aendert die Bedeutung,
nicht den eingegebenen Zahlenwert. Ortsaenderung ist vorzeichenbehaftet;
Weglaenge beruecksichtigt auch einen Richtungswechsel. Das allgemeine Modell
kann nach einem Stillstand umkehren; es ist noch kein Anhalteweg-Assistent.
Nahe Zeitloesungen werden mit erhoehter Anzeigepraezision unterschieden.
Reicht die Zahlenaufloesung fuer eine zuverlaessige Rechnung oder Anzeige
nicht aus, erscheint eine Meldung statt einer scheinbar eindeutigen Loesung.

Geraetestichproben (noch offen):

- Bob Nr. 14: Verlauf `0; 0; 1.8; 5` ergibt `x=22.5 m`, `v=9 m/s`, Weg `22.5 m`.
- Zeit bis Ort `0; 10; -2; 16`: `2 s` und `8 s`, Geschwindigkeiten `6` und `-6 m/s`.
- Gleiche Eingabe mit Zielort `26 m`: Fehlermeldung; danach auf `25 m` korrigieren.
- Gelbphase: a aus Strecke mit `54 km/h; 72 km/h; 25 m` ergibt `3.5 m/s^2`.
  Danach Zeit bis Ort `0; 15; 3.5; 37` ergibt `2 s` und `22 m/s`.
- Schnellzug I: a aus Strecke `120 km/h; 0; 4 km` ergibt `-0.138889 m/s^2`, `240 s`.
- Zum vorherigen Feld wechseln, DEL/Minus/E und Touch-Tasten pruefen,
  Ergebnisse scrollen, neu berechnen und ueber Beenden zum Launcher zurueckkehren.

Bob ist ein Originalfall aus `AB_Ueberholvorgang_GK`, PDF-Seite 4, Nr. 14a/b;
die zugehoerigen Inversen sind abgeleitete Rueckrechentests. Transrapid I,
Gelbphase und Schnellzug I stammen aus `UeA_geradlinige Bewegung`, PDF-Seite 2.
Bei Transrapid I werden Diagrammwerte weiterhin manuell abgelesen.
Fall-/Wurfmasken, Reaktionswege, Begegnungen und Diagramme sind seit beta.3 in
eigenen Kategorien zusaetzlich zu diesem unveraenderten 1A-Katalog enthalten.

Die Datenpfade werden aus dem vom Launcher übergebenen Programmpfad abgeleitet.
Ohne Startpfad wird das Hauptverzeichnis `\fls0\` verwendet.
Falls die Dateischnittstelle die ältere SDK-Pfadschreibweise benötigt,
wird diese nach einem pfadbezogenen Öffnungsfehler berücksichtigt. Eine fehlende
Dateigrößenabfrage verhindert das Lesen nicht; Paketkennung und begrenzte
Lesezugriffe bleiben geprüft. Bei Fehlern erscheinen Pfad, Schritt und Fehlercode.

## Lokal bauen

Im Verzeichnis `native`:

```powershell
.\build.ps1 -Python <Pfad-zum-vorhandenen-Python>
```

Das Windows-Buildscript setzt einen Projektpfad auf E:, Python 3 mit Pillow,
die WSL-Distribution `kali-linux` mit C++-Host-Compiler und Docker sowie das
im Script festgelegte HH3-SDK-Image voraus. Das SDK-Image muss bereits lokal vorliegen.
Docker lädt keine Images herunter und hat beim Build keinen Netzwerkzugriff.
Temporäre Compilerdateien und Python-Ausgaben bleiben im Verzeichnis `native/build`.

`sources/units.json` definiert die Einheitenlisten und Faktoren. Die Faktoren beziehen
sich auf die bisherige Bezugs-Einheit des Eingabefelds, normalerweise SI. Aeltere
Grad-Masken bleiben intern gradbasiert; ihre SI-Vorschau zeigt Radiant. Die vorhandenen
Formelimplementierungen bleiben unveraendert. Der Einheitenabgleich nach dem Build
steht unter `dist/beta12-public/EINHEITENABGLEICH.json`.
Aeltere lokale Vergleichsarchive sind optional; die zugehoerigen Archivvergleiche
werden ohne diese Dateien als uebersprungen gemeldet.

Die Host-Tests vergleichen alle alten Datensaetze, 514 Kapitel, 39 Medien und die Rasterpixel
gegen die unveraenderte Python-Version. Zusaetzlich pruefen sie alle 566 Kapitel
ueber die neue Unterrichtsnavigation und
167 bisherige sowie sieben neue Rechnerformulare, Einheiten und alle vier Fit-Ablaeufe. Numerische Tests
vergleichen saemtliche festen Formeln mit der bisherigen Python-App und
unabhaengigen Quanten-Beispielwerten. AddressSanitizer, UndefinedBehaviorSanitizer
und LeakSanitizer pruefen auf Speicherfehler.
Die Kinematik hat unabhaengige Original-, Umkehr- und Grenzfalltests in
`tests/test_kinematics.cpp`; der Bericht steht in `dist/kinematics-tests.log`.
Native Binaerpruefungen kontrollieren Startcode,
Bildschirm-Sicherung und den zulässigen Programmspeicherbereich.
Ein separater SDK-Dateitest prüft kurze Lesezugriffe, fehlgeschlagene und falsch
gemeldete Positionierung, Ein-/Ausgabefehler und geschlossene Dateihandles.
Dieselben neuen Modul- und Oberflaechentests laufen ein zweites Mal mit den
datenbasierten Katalogen des Geraetebuilds. Ein eigener Vergleich prueft alle
270 Workflowdatensaetze bytegenau gegen den unabhaengigen Hostexport,
einschliesslich Namen, Formeln, Parametern, Einheiten, Vorgaben und Listenbegrenzungen.
Paketkennungen und Pruefsummen erkennen fehlende, gekuerzte oder veraenderte Kataloge.
Testberichte, Quellcode-Prüfsumme und Binärdaten stehen unter `dist`.

`sources/navigation.json` ist die zentrale Zuordnung fuer Oberthemen, Unterthemen,
Groessen und stabile Artikelkennungen. Der Build erzeugt daraus gepruefte,
byteindizierte Menues. Python- und C++-Tests kontrollieren Vollstaendigkeit,
Mehrfachverweise, beschaedigte Daten sowie Touch-/Tasten- und Ruecknavigation.
Der Hauptmenuepunkt **Formeln nach Groessen** entfaellt; Formeln bleiben ueber
**Formeln nach Themen** und **Formeln A-Z** erreichbar. Alle bisherigen Verweise,
Texte, Rechner und Abbildungen bleiben erhalten; die neuen Karten kommen hinzu.
Der alte Wissensanfang und `bilder.dat` bleiben bytegleich. Die 32 bisherigen
Ergaenzungstexte und 254 nativen Rechnerbeschreibungen werden gegen die gesicherte
Beta.6 geprueft. Die eingefrorenen Referenzen aus Beta.3 bis Beta.5 bleiben erhalten.
Assistententests pruefen direkte und lange Wege, fehlende Angaben, Kreisbezug,
widerspruechliche Modelle, Auswahlzustand und Formel-/Rechnerverweise. Ausgelagerte
Hinweistexte werden bytegenau mit ihren bisherigen C++-Texten verglichen.

## Quellen und Lizenzen

- Start-/Bildschirmkonzept, Schrift und ELF-Prüfung aus Mathe Vektor, Loewenkrieger.
- C++-Quellen unter GPL-3.0-or-later, siehe `LICENSE`.
- Hollyhock-3-SDK: Commit `1e483e395391d50d9bd2d21cee4beecc7589fb1c`,
  siehe `vendor/hollyhock-3/LICENSE`.
- DejaVu-Schrift: siehe `licenses/FONT-LICENSE.txt`.
