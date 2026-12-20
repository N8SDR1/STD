// Copyright (C) 2026 Rick Langford (N8SDR)
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <vector>

#include <QObject>
#include <QString>

// Buffers TCI receive audio and decodes one FT8, FT4, FT2, JT65, or Q65
// period. FT8 can run MSHV's three passes. FT4 is one pass at 6.1 seconds.
// FT2 is one pass at 3.4 seconds. JT65 is one pass at 52 seconds of a 60
// second period. Q65 is one pass at 27 seconds of a 30 second period.
// MSK144 and MSKMS run MSHV's real-time ping decoder on overlapping
// 0.6 s blocks as the audio arrives, so a ping prints about a second
// after it lands, anywhere in the period.
// It never opens a socket and never transmits.
class Ft8Decode : public QObject {
  Q_OBJECT

public:
  enum class Period { Ft8, Ft4, Ft2, Jt65A, Jt65B, Jt65C, Q65A, Q65B, Q65C, Q65D, Msk144, Mskms };

  explicit Ft8Decode(QObject* parent = nullptr);
  ~Ft8Decode() override;

  // The low-pass applied before audio is cut to 12 kHz (empty at 12 kHz or
  // below). Public for the self-test.
  static std::vector<float> antiAliasTaps(int sampleRateHz);
  void pushAudio(const float* samples, int count, int sampleRateHz);
  void setArmed(bool armed, int lowHz, int highHz);
  void setSpot(int rxHz, int txHz);
  // depth is 1, 2, or 3. clockOffsetMs shifts the period clock.
  void setOptions(bool threeStage, int depth, bool ap, int clockOffsetMs);
  // FT4 is 7.5 s, one pass. FT2 is 3.75 s, one pass. FT8 keeps 15 s.
  void setMode(Period mode);
  // MSHV multi-answer a-priori state. This does not transmit.
  void setMultiAnswer(bool on);
  // MSHV's JT65 and Q65 Decode options. Depth and AP come from setOptions.
  // The calls and grid feed a-priori decoding. They do not transmit.
  struct SlowOptions {
    bool averaging = false;
    bool autoClearAverage = true;
    bool singleSignal = false;
    bool driftCorrection = false;
    bool vhfUhf = false;
    int maxCandidates = 8;
    bool emeDelay = false;
    bool deepSearch = false;
  };
  void setSlowOptions(const SlowOptions& options);
  void setApCalls(const QString& myCall, const QString& hisCall, const QString& hisGrid);
  // JT65 deep search list: "CALL,GRID4" lines. It does not transmit.
  void setDeepSearchCalls(const QStringList& callGrid);
  // MSK144 and MSKMS: MSHV's period (5, 7.5, 10, 15, or 30 s, in ms),
  // MSK40 short messages and SWL (MSK144 only), and the DF tolerance
  // around 1500 Hz (10 to 400).
  void setMskOptions(int periodMs, bool shortMessages, bool swl, int toleranceHz);
  // Drops the JT65 and Q65 averages before the next decode.
  void clearAverages();
  void clear();

signals:
  // FT8 only, once a period as its decode starts: how many signals stand
  // over the noise, whether or not any of them decodes.
  void periodSignals(int count);
  void decoded(const QString& time, int db, const QString& dt, const QString& message, int freqHz);
  // MSK144 and MSKMS lines come here first, then through decoded(): t0 is
  // seconds into the period, widthMs the ping width, rpt MSKMS's report
  // ("" in MSK144), and df, navg, bitErrors, eye MSHV's list columns.
  void mskDecoded(const QString& time, int db, const QString& t0, const QString& message, int freqHz,
                  int widthMs, const QString& rpt, int df, int navg, int bitErrors, const QString& eye);

private:
  void poll();
  void pollMsk();
  void ensureWorker();

  struct Private;
  Private* d_ = nullptr;
};
