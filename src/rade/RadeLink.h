// Copyright (C) 2026 Rick Langford (N8SDR)
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QString>

// Loads std_rade.dll (cdecl) from the executable directory. The DLL is
// built from freedv/rade_c v2.0.0.
// Speech goes in at 16 kHz and comes out at 48 kHz, float. Modem samples
// are 8 kHz real, nominal 1.
class RadeLink {
public:
  RadeLink();
  ~RadeLink();

  RadeLink(const RadeLink&) = delete;
  RadeLink& operator=(const RadeLink&) = delete;

  // Resolves the exports. False when the DLL is not beside the executable.
  bool load();
  bool loaded() const { return open_ != nullptr; }
  bool opened() const { return opened_; }

  // v2 selects RADE V2. noBpf sets RADE_NO_TX_BPF, which this rade_c
  // honors for V2 only.
  bool open(bool v2, bool noBpf);
  void close();

  int tx(const float* speech, int n, float* modem, int cap);
  int finish(float* modem, int cap);
  int rx(const float* modem, int n, float* speech, int cap);
  int sync();
  // Callsign, as FreeDV sends it: in the V1 end-of-over, and all through a
  // V2 over.
  void setCallsign(const QString& call);
  // Mic noise suppression (RNNoise) and the speech bandwidth expander, as
  // in the FreeDV app. Both are on until this is called.
  void setOptions(bool denoise, bool wide);
  // Last callsign read; seq goes up each time one decodes. V1 sends it once,
  // when the station un-keys. V2 repeats it about every 4.5 s.
  int heard(QString* call);
  float snr();
  // Peak of the levelled speech since the previous read, 0 to 1.
  // Drive is applied after this and does not change it.
  float micPeak();
  // Frequency offset of the received station in Hz, 0 when not in sync.
  float freqOffset();
  // V2 only, when a station is there but too far off to lock on to. 1: its
  // signal is too high in audio frequency, -1: too low, 0: nothing to say.
  int mistune();
  int selftest();
  QString error() const { return error_; }

private:
  void note();

  void* radeModule_ = nullptr;
  void* shimModule_ = nullptr;
  bool opened_ = false;
  QString error_;

  using OpenFn = int (*)(int, int);
  using CloseFn = void (*)();
  using TxFn = int (*)(const float*, int, float*, int);
  using FinishFn = int (*)(float*, int);
  using RxFn = int (*)(const float*, int, float*, int);
  using SyncFn = int (*)();
  using SnrFn = float (*)();
  using TestFn = int (*)();
  using ErrFn = const char* (*)();
  using CallFn = void (*)(const char*);
  using HeardFn = int (*)(char*, int);
  using OptionsFn = void (*)(int, int);
  OpenFn open_ = nullptr;
  CloseFn close_ = nullptr;
  TxFn tx_ = nullptr;
  FinishFn finish_ = nullptr;
  RxFn rx_ = nullptr;
  SyncFn sync_ = nullptr;
  SnrFn snr_ = nullptr;
  SnrFn micPeak_ = nullptr;
  SnrFn foff_ = nullptr;
  SyncFn mistune_ = nullptr;
  TestFn selftest_ = nullptr;
  ErrFn errorFn_ = nullptr;
  CallFn call_ = nullptr;
  HeardFn heard_ = nullptr;
  OptionsFn options_ = nullptr;
};

// Offscreen self-test. 0 means rade_tx produced energy and rade_rx accepted it.
int radeCodecSelfTest();
