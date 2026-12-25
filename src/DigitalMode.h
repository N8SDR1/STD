// Copyright (C) 2026 Rick Langford (N8SDR)
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QString>

// Fldigi 4.2.06 Op Mode → Hell. "Hell" is the shared layout name.
inline bool hellFamily(const QString& mode) {
  return mode == QLatin1String("Hell") || mode == QLatin1String("Feld Hell") ||
         mode == QLatin1String("Slow Hell") || mode == QLatin1String("Feld Hell X5") ||
         mode == QLatin1String("Feld Hell X9") || mode == QLatin1String("FSK Hell") ||
         mode == QLatin1String("FSK Hell-105") || mode == QLatin1String("Hell 80");
}

// fldigi feld::restart column rate. Transmit pixels per second are
// 14 times this. Receive columns stay 20 pixels high.
inline double hellColumnRate(const QString& mode) {
  if (mode == QLatin1String("Slow Hell"))
    return 2.1875;
  if (mode == QLatin1String("Feld Hell X5"))
    return 87.5;
  if (mode == QLatin1String("Feld Hell X9"))
    return 157.5;
  if (mode == QLatin1String("Hell 80"))
    return 35.0;
  return 17.5;
}

// Fldigi hell_bandwidth for the frequency-shift rows. 0 is amplitude Hell.
inline double hellFskShiftHz(const QString& mode) {
  if (mode == QLatin1String("FSK Hell"))
    return 122.5;
  if (mode == QLatin1String("FSK Hell-105"))
    return 55.0;
  if (mode == QLatin1String("Hell 80"))
    return 300.0;
  return 0.0;
}

// Fldigi HELL_BW defaults. The waterfall band is this wide and is drawn
// around the carrier, not upward from it. Feld Hell is 245 Hz.
inline int hellBandwidthHz(const QString& mode) {
  if (mode == QLatin1String("Slow Hell"))
    return 30;
  if (mode == QLatin1String("Feld Hell X5"))
    return 1225;
  if (mode == QLatin1String("Feld Hell X9"))
    return 2205;
  if (mode == QLatin1String("FSK Hell"))
    return 250;
  if (mode == QLatin1String("FSK Hell-105"))
    return 120;
  if (mode == QLatin1String("Hell 80"))
    return 450;
  return 245;
}

// Fldigi keyboard text: one transmit box, a receive echo, CLR RX, and CLR TX.
// FT8, FT4, FT2, JT65, Q65, MSK144, and MSKMS stay on the MSHV sequencer. CW stays in Lyra.
// A later menu item is covered when its name starts with one of these
// (Olivia is not on the menu yet). Matching is case-insensitive.
inline bool rttyMode(const QString& mode) {
  return mode.startsWith(QLatin1String("RTTY"), Qt::CaseInsensitive);
}

// BPSK speeds. QPSK and 8PSK are a different constellation and are not these.
inline bool pskMode(const QString& mode) {
  if (mode.startsWith(QLatin1String("QPSK"), Qt::CaseInsensitive) ||
      mode.startsWith(QLatin1String("8PSK"), Qt::CaseInsensitive))
    return false;
  return mode.startsWith(QLatin1String("PSK"), Qt::CaseInsensitive) ||
         mode.startsWith(QLatin1String("BPSK"), Qt::CaseInsensitive);
}

// 0 when the name is not a BPSK speed STD modulates.
inline double pskBaud(const QString& mode) {
  if (!pskMode(mode))
    return 0.0;
  if (mode.contains(QLatin1String("1000")))
    return 1000.0;
  if (mode.contains(QLatin1String("500")))
    return 500.0;
  if (mode.contains(QLatin1String("250")))
    return 250.0;
  if (mode.contains(QLatin1String("125")))
    return 125.0;
  if (mode.contains(QLatin1String("63")))
    return 62.5;
  if (mode.contains(QLatin1String("31")))
    return 31.25;
  return 0.0;
}

// Fldigi QPSK. K=5 convolutional code, one dibit per varicode bit.
// 8PSK is a different constellation and is not this.
inline bool qpskMode(const QString& mode) {
  return mode.startsWith(QLatin1String("QPSK"), Qt::CaseInsensitive);
}

// 0 when the name is not a QPSK speed STD modulates. There is no QPSK1000.
inline double qpskBaud(const QString& mode) {
  if (!qpskMode(mode))
    return 0.0;
  if (mode.contains(QLatin1String("500")))
    return 500.0;
  if (mode.contains(QLatin1String("250")))
    return 250.0;
  if (mode.contains(QLatin1String("125")))
    return 125.0;
  if (mode.contains(QLatin1String("63")))
    return 62.5;
  if (mode.contains(QLatin1String("31")))
    return 31.25;
  return 0.0;
}

inline bool keyedPsk(const QString& mode) {
  return (pskMode(mode) && pskBaud(mode) > 0.0) || qpskBaud(mode) > 0.0;
}

// Olivia, Contestia, MFSK, DominoEX, and Thor share the SQL slider and the AFC switch.
inline bool multiToneText(const QString& mode) {
  return mode.startsWith(QLatin1String("Olivia "), Qt::CaseInsensitive) ||
         mode.startsWith(QLatin1String("Contestia "), Qt::CaseInsensitive) ||
         mode.startsWith(QLatin1String("MFSK"), Qt::CaseInsensitive) ||
         mode.startsWith(QLatin1String("DominoEX "), Qt::CaseInsensitive) ||
         mode.startsWith(QLatin1String("Thor "), Qt::CaseInsensitive);
}

// HF WEFAX receive. The name is the Fldigi menu label. It does not key.
inline bool wefaxMode(const QString& mode) {
  return mode.startsWith(QLatin1String("WEFAX"), Qt::CaseInsensitive);
}

// SSTV. Receive in this stage; the mode comes from the VIS header.
inline bool sstvMode(const QString& mode) {
  return mode.compare(QLatin1String("SSTV"), Qt::CaseInsensitive) == 0;
}

// MSHV JT65. The generator tone stays near 1270 Hz. A is HF, B and C
// are the wider spacings. 60 second period.
inline bool jt65Mode(const QString& mode) {
  return mode == QLatin1String("JT65A") || mode == QLatin1String("JT65B") ||
         mode == QLatin1String("JT65C");
}

// MSHV mode65: A=1, B=2, C=4.
inline int jt65Mode65(const QString& mode) {
  if (mode.endsWith(QLatin1Char('C')))
    return 4;
  if (mode.endsWith(QLatin1Char('B')))
    return 2;
  return 1;
}

// Tone spacing times about 66 tones. A is ~178 Hz.
inline int jt65ChannelHz(const QString& mode) {
  if (mode == QLatin1String("JT65C"))
    return 720;
  if (mode == QLatin1String("JT65B"))
    return 360;
  if (mode == QLatin1String("JT65A"))
    return 180;
  return 0;
}

// MSHV Q65. Default period is 30 s. The tone follows the cursor.
inline bool q65Mode(const QString& mode) {
  return mode == QLatin1String("Q65A") || mode == QLatin1String("Q65B") ||
         mode == QLatin1String("Q65C") || mode == QLatin1String("Q65D");
}

// MSHV mq65: A=1, B=2, C=4, D=8.
inline int q65Mq65(const QString& mode) {
  if (mode.endsWith(QLatin1Char('D')))
    return 8;
  if (mode.endsWith(QLatin1Char('C')))
    return 4;
  if (mode.endsWith(QLatin1Char('B')))
    return 2;
  return 1;
}

// DecoderQ65 modid: A=14, B=15, C=16, D=17.
inline int q65ModId(const QString& mode) {
  if (mode.endsWith(QLatin1Char('D')))
    return 17;
  if (mode.endsWith(QLatin1Char('C')))
    return 16;
  if (mode.endsWith(QLatin1Char('B')))
    return 15;
  return 14;
}

inline int q65ChannelHz(const QString& mode) {
  if (mode == QLatin1String("Q65D"))
    return 1740;
  if (mode == QLatin1String("Q65C"))
    return 870;
  if (mode == QLatin1String("Q65B"))
    return 440;
  if (mode == QLatin1String("Q65A"))
    return 220;
  return 0;
}

// MSHV MSK144 meteor scatter. 2000 baud MSK, tones fixed at 1000 and
// 2000 Hz, one 72 ms frame repeated for the whole period. MSK144 sends
// the 77-bit messages (and MSK40 "<CALL1 CALL2> RPT" short frames).
// MSKMS is MSHV's MSK144 variant: 72-bit messages and the classic
// duration-strength report (26, R27). Periods are 5, 10, 15, or 30 s.
inline bool mskmsMode(const QString& mode) {
  return mode == QLatin1String("MSKMS");
}

inline bool mskMode(const QString& mode) {
  return mode == QLatin1String("MSK144") || mskmsMode(mode);
}

// MSK144's two tones are 1000 and 2000 Hz at 2000 baud, so the signal
// fills 500 to 2500 Hz, centered on 1500 Hz.
inline int mskChannelHz(const QString& mode) {
  return mskMode(mode) ? 2000 : 0;
}

// An MSKMS report: first digit duration 2-5, second strength 6-9.
inline bool mskmsReportWord(const QString& word) {
  return word.size() == 2 && word.at(0) >= QLatin1Char('2') && word.at(0) <= QLatin1Char('5') &&
         word.at(1) >= QLatin1Char('6') && word.at(1) <= QLatin1Char('9');
}

// WSPR-2. Not a keyboard mode and not the FT8 sequencer.
inline bool wsprMode(const QString& mode) {
  return mode.compare(QLatin1String("WSPR"), Qt::CaseInsensitive) == 0;
}

// RADE HF digital voice. V2 is the current FreeDV mode (FreeDV 3.0). V1 is
// the older one, for stations still on FreeDV 2. They do not interoperate. Neither one is a keyboard mode,
// and neither one uses the FT8 sequencer or the Hell tape.
inline QString radeV1Name() {
  return QStringLiteral("RADE V1");
}

inline QString radeV2Name() {
  return QStringLiteral("RADE V2");
}

inline bool radeV2(const QString& mode) {
  return mode.startsWith(QLatin1String("RADE V2"), Qt::CaseInsensitive);
}

inline bool radeMode(const QString& mode) {
  return mode.compare(radeV1Name(), Qt::CaseInsensitive) == 0 || radeV2(mode);
}

inline bool sequencedFamily(const QString& mode) {
  return mode == QLatin1String("FT8") || mode == QLatin1String("FT4") ||
         mode == QLatin1String("FT2") || jt65Mode(mode) || q65Mode(mode) || mskMode(mode);
}

inline bool keyboardTextMode(const QString& mode) {
  if (hellFamily(mode))
    return true;
  static const char* prefixes[] = {"RTTY",    "PSK",   "BPSK", "QPSK", "8PSK", "Olivia",
                                   "Contestia", "MT63", "MFSK", "Domino", "THOR", "IFKP",
                                   "Throb",     "JS8"};
  for (const char* prefix : prefixes) {
    if (mode.startsWith(QLatin1String(prefix), Qt::CaseInsensitive))
      return true;
  }
  return false;
}

// The cursor is the carrier, and the signal sits on both sides of it.
// FT8, FT4, FT2, JT65, Q65, and JS8 start at the cursor and run upward.
// MSK144 and MSKMS sit on 500 to 2500 Hz around a 1500 Hz center.
inline bool carrierCenteredMode(const QString& mode) {
  // MSK144 is centered on 1500 Hz, not built upward from the cursor.
  if (mskMode(mode))
    return true;
  if (sequencedFamily(mode) || mode.startsWith(QLatin1String("JS8"), Qt::CaseInsensitive))
    return false;
  if (hellFamily(mode) || rttyMode(mode) || keyedPsk(mode) || wsprMode(mode) || wefaxMode(mode) ||
      sstvMode(mode))
    return true;
  return mode.startsWith(QLatin1String("Olivia "), Qt::CaseInsensitive) ||
         mode.startsWith(QLatin1String("Contestia "), Qt::CaseInsensitive) ||
         mode.startsWith(QLatin1String("MFSK"), Qt::CaseInsensitive) ||
         mode.startsWith(QLatin1String("DominoEX "), Qt::CaseInsensitive) ||
         mode.startsWith(QLatin1String("Thor "), Qt::CaseInsensitive) ||
         mode.startsWith(QLatin1String("MT63"), Qt::CaseInsensitive);
}
