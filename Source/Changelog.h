// ScreenSaver v0.6.1 · Build 23 · 2026-12-20 · Pre-Alpha (Phase 2)
// Changelog im Programm (Regelwerk: eine Liste im Programm, neueste Version zuerst; Typen neu, besser, fix, intern)
#pragma once
#include "Common.h"

struct ClItem { const wchar_t* type; const wchar_t* text; };
struct ClVersion { const wchar_t* version; const wchar_t* date; std::vector<ClItem> items; };

static const std::vector<ClVersion>& AppChangelog()
{
    static const std::vector<ClVersion> v =
    {
        { L"0.6.1", L"2026-12-20", {
            { L"intern", L"Aufgeräumt: ungenutzte Funktionen, alte Übernahme vom Namen BildschirmschonerLED und nicht mehr gebrauchte Logos entfernt" } } },
        { L"0.6.0", L"2026-12-05", {
            { L"neu",    L"Auf Ton reagieren: Wellen zeigen die echten Frequenzen der Musik, die am PC läuft" },
            { L"neu",    L"Farbverlauf wandert im Takt der Lautstärke, beim Bassschlag leuchten die LEDs kurz auf" },
            { L"neu",    L"Schalter „Auf Ton reagieren“ unter Optionen (Standard ein). Kein Mikrofon, nichts wird aufgenommen" },
            { L"besser", L"Datenschutzerklärung mit Abschnitt zur Reaktion auf den PC-Ton" } } },
        { L"0.5.10", L"2026-11-29", {
            { L"fix",    L"Seitentasten der Maus (Zurück/Vor) und Mausrad beenden den Bildschirmschoner, bei allen Mäusen" },
            { L"neu",    L"In den Einstellungen schliesst die Zurück-Taste der Maus das offene Fenster (wie Esc)" } } },
        { L"0.5.9", L"2026-11-29", {
            { L"besser", L"Icon und Schriftzug bunt im Regenbogen-Verlauf wie StageMate und Lyricster (statt Silber)" } } },
        { L"0.5.8", L"2026-11-29", {
            { L"neu",    L"Neues Icon „SS“ und neuer ScreenSaver-Schriftzug in der Logo-Schrift Hypik (ersetzt Over There)" },
            { L"besser", L"Rechtstexte mit Abschnitt „Schriften“ (Quellenhinweis Hypik)" } } },
        { L"0.5.7", L"2026-11-27", {
            { L"fix",    L"Windows Defender stufte den Installer als \u201eEinstellungsveränderer\u201c ein: der Installer ändert keine Windows-Einstellungen mehr selbst, sondern öffnet den Bildschirmschoner-Dialog" },
            { L"intern", L"Laufende Prozesse werden über den Windows Restart Manager geschlossen statt mit taskkill" } } },
        { L"0.5.6", L"2026-11-27", {
            { L"besser", L"T.2.B läuft jetzt als \u201eT  .  2  .  B\u201c mit Leerschlägen und immer in Impact" } } },
        { L"0.5.5", L"2026-11-27", {
            { L"neu",    L"Zusätzlicher Lauftext-Modus \u201eT.2.B\u201c (mit Punkten), in der Schrift der Laufschrift; auch Teil von Wechseln" },
            { L"intern", L"Wählbares Gerätelogo aus v0.5.4 wieder entfernt (Missverständnis)" } } },
        { L"0.5.4", L"2026-11-27", {
            { L"neu",    L"Logo am Gerät wählbar (in v0.5.5 wieder entfernt)" } } },
        { L"0.5.3", L"2026-11-27", {
            { L"neu",    L"Texteingabe der Laufschrift wie gewohnt: markieren (Maus, Doppelklick, Umschalt, Strg+A), ausschneiden, kopieren, einfügen, rückgängig" },
            { L"neu",    L"Rechtsklick-Menü im Textfeld: Rückgängig, Ausschneiden, Kopieren, Einfügen, Löschen, Alles markieren" } } },
        { L"0.5.2", L"2026-11-27", {
            { L"fix",    L"Laufschrift in Over There wurde im Display abgeschnitten; die Schrift wird jetzt nach ihrer tatsächlichen Form eingepasst" } } },
        { L"0.5.1", L"2026-11-27", {
            { L"neu",    L"Eigenes Icon \u201ess\u201c für Bildschirmschoner, Einstellungsfenster und Installer" },
            { L"neu",    L"ScreenSaver-Schriftzug (Over There, Silber) oben links in den Einstellungen" } } },
        { L"0.5.0", L"2026-11-27", {
            { L"neu",    L"Laufschrift mit eigenem Text: unter \u201eText und Schrift\u201c eintippen oder einfügen, mit Live-Vorschau" },
            { L"neu",    L"Schrift der Laufschrift wählbar: Inter, Overthere, Comic Sans MS, Impact (fehlende Schriften werden angezeigt)" },
            { L"besser", L"Wechseln zeigt auch die Laufschrift" },
            { L"intern", L"Einstellungsdatei in Unicode, damit jedes Zeichen der Laufschrift erhalten bleibt" } } },
        { L"0.4.0", L"2026-11-27", {
            { L"neu",    L"Anzeige-Modi: Uhr, Uhr + Datum (wechselt alle 10 s auf das Datum), Plasma, Wellen (Equalizer) und Wechseln (alle Modi nacheinander)" },
            { L"besser", L"LEDs leuchten jetzt stufenlos, dadurch weiche Übergänge bei Plasma und Wellen" },
            { L"besser", L"Tempo steuert auch die Geschwindigkeit der Animationen" } } },
        { L"0.3.4", L"2026-11-27", {
            { L"fix",    L"Vorschau im Windows-Dialog beendet sich jetzt mit dem Dialog (vorher blieben Prozesse hängen)" },
            { L"fix",    L"Installer beendet laufende ScreenSaver-Prozesse selbst, das Update scheitert nicht mehr an \u201eZugriff verweigert\u201c" },
            { L"neu",    L"Installer erklärt auf der Seite \u201eBereit zur Installation\u201c, was bei \u201eZugriff verweigert\u201c zu tun ist (Task-Manager)" } } },
        { L"0.3.3", L"2026-11-26", {
            { L"intern", L"Testversion für die Update-Funktion (Download, Prüfsumme, Installieren über GitHub)" } } },
        { L"0.3.2", L"2026-11-26", {
            { L"neu",    L"Neuer Name: ScreenSaver (vorher Bildschirmschoner LED)" },
            { L"intern", L"Updates kommen von GitHub housi666/ScreenSaver; Einstellungen und Windows-Auswahl werden vom alten Namen übernommen" } } },
        { L"0.3.1", L"2026-11-26", {
            { L"neu",    L"Housi-Logo (Silber) oben links am Gerät, mit mehr Platz im Kopfbereich" } } },
        { L"0.3.0", L"2026-11-26", {
            { L"neu",    L"Einstellungen im Carbon-Stil nach Regelwerk: glänzende Display-Knöpfe, Live-Vorschau, Support, Rechtstexte, Changelog, Phasen-Hinweis" },
            { L"neu",    L"Gerätegrösse einstellbar (30 bis 100 Prozent des Bildschirms)" },
            { L"neu",    L"Logo-Platz oben links am Gerät statt des Programmnamens" },
            { L"neu",    L"Installer (Inno Setup) installiert den Bildschirmschoner nach Windows" },
            { L"neu",    L"Update-Funktion über GitHub mit Download, Prüfsumme und Installieren" },
            { L"neu",    L"Schrift Inter eingebettet" },
            { L"besser", L"Pixel-Shift bleibt immer im freien Rand, unabhängig von der Gerätegrösse" } } },
        { L"0.2.1", L"2026-11-26", {
            { L"fix",    L"Build-Fehler behoben (min/max- und DrawText-Makros von windows.h)" },
            { L"intern", L"Start-Dateien Test starten.bat und Einstellungen.bat" } } },
        { L"0.2.0", L"2026-11-26", {
            { L"neu",    L"Bildschirmschoner als .scr mit Vollbild, Einstellungen und Vorschau" },
            { L"neu",    L"Carbon-Gerät mit Glasdisplay und LED-Matrix 16 × 64" },
            { L"neu",    L"Uhr mit wanderndem Farbverlauf, Sekundenleiste, fünf Farbverläufe, Tempo" },
            { L"neu",    L"Monitor-Auswahl und Pixel-Shift gegen Einbrennen" } } },
        { L"0.1.1", L"2026-11-26", {
            { L"intern", L"Konzept: keine feste Akzentfarbe, Monitore wählbar, kein Tipps-Fenster" } } },
        { L"0.1.0", L"2026-11-23", {
            { L"intern", L"Projektgerüst in Phase 0 (Konzept, RoadMap, Changelog)" } } }
    };
    return v;
}
