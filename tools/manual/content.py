from lib import install_text

CONTENT = {
"title": "PHASED", "file": "Phased", "repo": "Phased",
"accent": "#2fbf72", "accent2": "#ff7a2f",
"en": {
 "subtitle": "Stereo phaser",
 "kind": "Audio effect for macOS (Apple Silicon)  \xb7  VST3, Audio Unit, CLAP and Standalone",
 "by": "by Dani Koenig",
 "intro": ("Phased is a stereo phaser for strings and pads, in the spirit of the simple one-knob phaser pedals of the 1970s. "
           "One big RATE knob, a COLOR switch and a footswitch, plus what the old pedals did not have: stereo, a string ensemble, "
           "a ping pong echo in your tempo and a big reverb."),
 "note": "Chain: Ensemble, Phaser (four stages per side, oversampled), Echo, Reverb, Mix. Latency: 64 samples. Mono or stereo in, stereo out.",
 "blocks": [],
 "quick_title": "Quick start",
 "quick": [
   ("1. Insert", "Put Phased after a string or pad sound."),
   ("2. Preset", "Click the button below the title and choose <b>Classic Strings</b>."),
   ("3. Listen", "Turn MIX from 0 to 100 % to compare the dry and the processed sound."),
   ("4. Adjust", "RATE sets the speed of the sweep, ECHO and REVERB the size of the room."),
 ],
 "sections": [
  ("#2fbf72", "PHASER", [
    ("RATE", "Speed of the sweep, 0.05 to 8 Hz. Default 0.40 Hz. Double-click = default."),
    ("COLOR", "More feedback and a wider, deeper sweep that runs a little slower. The strong, resonant phaser sound. On by default."),
    ("WIDTH", "Offset between the sweep on the left and on the right. 0 % is the same on both sides, 100 % is opposite. The two red LEDs show the two sweeps."),
    ("Footswitch", "Effect on / off."),
  ]),
  ("#ff7a2f", "SPACE", [
    ("ENSEMBLE", "A three voice string chorus in front of the phaser. It moves plain synth pads towards the sound of a string machine."),
    ("ECHO", "Level and number of repeats of the ping pong echo."),
    ("ECHO SYNC", "On: the echo follows the tempo of your DAW, dotted eighth (3/16) left and quarter note right. Off: 430 and 645 ms. With WIDTH at 0 % both sides use the left time."),
    ("REVERB", "A big hall. The knob sets the level and the length of the tail, up to 14 seconds."),
    ("MIX", "Dry / wet."),
  ]),
 ],
 "extras": [
  {"title": "Presets",
   "text": "Click the button below the title.",
   "rows": [
     ("Init", "Phaser with echo and reverb, ensemble off."),
     ("Classic Strings", "Ensemble, phaser, echo and a long tail."),
     ("Wide Pad", "Slow sweep at full width."),
     ("Deep Space", "Very slow sweep, lots of echo and reverb."),
     ("Dry Phaser", "Only the phaser, without echo and reverb."),
   ]},
  {"title": "Levels and themes",
   "text": "Phased keeps the loudness close to the input. The colour of the knobs shows the output level: blue is quiet, green is fine, yellow is above -6 dBFS, red is close to 0 dBFS. There is no limiter. Click the header (the PHASED title) to choose one of four themes: Init, Light Gray, Dark and Colorblind."},
 ],
 "recipes": [
   ("Cosmic strings", "String pad, preset Classic Strings, then raise REVERB to about 80 %."),
   ("On a send", "MIX at 100 % on a return track and send several pads to it."),
   ("Subtle movement", "COLOR off, RATE low, ECHO and REVERB low."),
 ],
 "tips": [
   "The echo and reverb tails keep ringing after the input stops.",
   "All controls can be automated. You can resize the window, it keeps its shape.",
 ],
 "install": install_text("en", "Phased", "Phased", "Phased"),
},
"de": {
 "subtitle": "Stereo-Phaser",
 "kind": "Audio-Effekt f\xfcr macOS (Apple Silicon)  \xb7  VST3, Audio Unit, CLAP und Standalone",
 "by": "by Dani Koenig",
 "intro": ("Phased ist ein Stereo-Phaser f\xfcr Strings und Pads, im Geist der einfachen Phaser-Pedale der 1970er mit einem Knopf. "
           "Ein grosser RATE-Regler, ein COLOR-Schalter und ein Fussschalter, dazu das, was die alten Pedale nicht hatten: Stereo, ein String-Ensemble, "
           "ein Ping-Pong-Echo in deinem Tempo und ein grosser Hall."),
 "note": "Signalweg: Ensemble, Phaser (vier Stufen pro Seite, mit Oversampling), Echo, Reverb, Mix. Latenz: 64 Samples. Mono oder Stereo rein, Stereo raus.",
 "blocks": [],
 "quick_title": "Schnellstart",
 "quick": [
   ("1. Einsetzen", "Phased nach einem String- oder Pad-Sound einsetzen."),
   ("2. Preset", "Auf den Knopf unter dem Titel klicken und <b>Classic Strings</b> w\xe4hlen."),
   ("3. H\xf6ren", "MIX von 0 auf 100 % drehen, um trocken und bearbeitet zu vergleichen."),
   ("4. Anpassen", "RATE stellt das Tempo des Sweeps ein, ECHO und REVERB die Gr\xf6sse des Raums."),
 ],
 "sections": [
  ("#2fbf72", "PHASER", [
    ("RATE", "Tempo des Sweeps, 0.05 bis 8 Hz. Standard 0.40 Hz. Doppelklick = Standard."),
    ("COLOR", "Mehr Feedback und ein breiterer, tieferer Sweep, der etwas langsamer l\xe4uft. Der kr\xe4ftige, resonante Phaser-Klang. Standard an."),
    ("WIDTH", "Versatz zwischen dem Sweep links und rechts. 0 % ist auf beiden Seiten gleich, 100 % gegenl\xe4ufig. Die zwei roten LEDs zeigen die beiden Sweeps."),
    ("Fussschalter", "Effekt an / aus."),
  ]),
  ("#ff7a2f", "RAUM", [
    ("ENSEMBLE", "Ein dreistimmiger String-Chorus vor dem Phaser. Er bringt normale Synth-Pads in Richtung String-Maschine."),
    ("ECHO", "Pegel und Anzahl der Wiederholungen des Ping-Pong-Echos."),
    ("ECHO SYNC", "An: das Echo folgt dem Tempo der DAW, punktierte Achtel (3/16) links und Viertel rechts. Aus: 430 und 645 ms. Bei WIDTH 0 % gilt f\xfcr beide Seiten die linke Zeit."),
    ("REVERB", "Ein grosser Hall. Der Regler stellt Pegel und L\xe4nge der Fahne ein, bis 14 Sekunden."),
    ("MIX", "Dry / Wet."),
  ]),
 ],
 "extras": [
  {"title": "Presets",
   "text": "Auf den Knopf unter dem Titel klicken.",
   "rows": [
     ("Init", "Phaser mit Echo und Hall, Ensemble aus."),
     ("Classic Strings", "Ensemble, Phaser, Echo und eine lange Fahne."),
     ("Wide Pad", "Langsamer Sweep in voller Breite."),
     ("Deep Space", "Sehr langsamer Sweep, viel Echo und Hall."),
     ("Dry Phaser", "Nur der Phaser, ohne Echo und Hall."),
   ]},
  {"title": "Pegel und Themes",
   "text": "Phased h\xe4lt die Lautheit nahe am Eingang. Die Farbe der Regler zeigt den Ausgangspegel: blau ist leise, gr\xfcn passt, gelb ist \xfcber -6 dBFS, rot kurz vor 0 dBFS. Es gibt keinen Limiter. Ein Klick auf die Kopfzeile (den Titel PHASED) w\xe4hlt eines von vier Themes: Init, Light Gray, Dark und Colorblind."},
 ],
 "recipes": [
   ("Kosmische Strings", "String-Pad, Preset Classic Strings, dann REVERB auf etwa 80 %."),
   ("Auf einem Send", "MIX auf 100 % auf einer Return-Spur und mehrere Pads hineinschicken."),
   ("Dezente Bewegung", "COLOR aus, RATE tief, ECHO und REVERB tief."),
 ],
 "tips": [
   "Echo und Hall klingen nach, wenn der Eingang verstummt.",
   "Alle Regler lassen sich automatisieren. Das Fenster ist skalierbar und beh\xe4lt seine Form.",
 ],
 "install": install_text("de", "Phased", "Phased", "Phased"),
},
}
