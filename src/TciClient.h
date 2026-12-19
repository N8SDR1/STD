// Copyright (C) 2026 Rick Langford (N8SDR)
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QByteArray>
#include <QObject>

class QWidget;

// One TCI WebSocket. Connect shares a radio that is already on the
// air. The only command it sends then is AUDIO_START for receiver 0,
// which subscribes this socket to real RX audio. It does not send
// START or the global audio-format setters. TRX is sent only by
// setTransmit, and only when the operator presses TX. A later band
// or mode choice may send one VFO write and one MODULATION.
class TciClient : public QObject {
  Q_OBJECT

public:
  static constexpr quint16 kDefaultPort = 50001;
  static constexpr int kAudioRate = 12000;

  explicit TciClient(QObject* parent = nullptr);
  // Self-test only: handle one binary frame as if it came off the socket.
  void feedBinaryForTest(const QByteArray& frame) { onBinary(frame); }

  void connectToHost(const QString& host, quint16 port);
  void disconnectFromHost();
  bool isOpen() const { return open_; }
  QString host() const { return host_; }
  quint16 port() const { return port_; }

  // Sends trx:0,true,tci or trx:0,false. Call this only from the TX
  // button. Connect does not call it. False is sent only after true.
  bool setTransmit(bool on);
  bool isTransmitting() const { return transmit_; }

  // Local multiplier for a TX audio frame. Does not send a command.
  void setTxGain(float linear);

  // Type-2 TX audio. Lyra accepts it only after trx:0,true,tci.
  // channels is 1 (mono) or 2 (L and R already interleaved in samples).
  // count is the number of floats. This does not send START.
  void pushTxAudio(const float* samples, int count, int sampleRateHz, int channels = 1);

  // FT8 dial on receiver 0, VFO A. No-op unless the socket is open.
  // Does not send START and does not key.
  void setDialHz(qint64 hz);

  // DIGU or DIGL on receiver 0. Any other token is ignored.
  void setSideband(const QString& sideband);

  // Asks for S-meter readings (rx_sensors_enable:true). Sent only when
  // Auto RST is on. Never sends false: other programs on the same radio
  // may be using the readings. Does not key and does not send START.
  void enableRxSensors();

  // TCI audio sample formats, as the frame header names them.
  static constexpr quint32 kInt16 = 0;
  static constexpr quint32 kInt24 = 1;
  static constexpr quint32 kInt32 = 2;
  static constexpr quint32 kFloat32Format = 3;
  // Bytes per scalar, or 0 for a format STD cannot read.
  static int bytesPerSample(quint32 format);
  // Channel 0 of interleaved little-endian samples, as float in ±1.
  // False for a format STD cannot read.
  // container is the bytes each sample takes in the frame: the format's
  // own size, or 4 for 24-bit carried in 32-bit words.
  static bool decodeChannel0(quint32 format, const char* src, int frames, int channels, float* dst,
                             int container = 0);
  // Bytes each sample takes, judged from the frame: the format's size,
  // or 4 when a 24-bit frame is exactly 4 bytes a sample.
  static int containerBytes(quint32 format, int payloadBytes, int scalars);
  // "24-bit, 48000 Hz, 2 channels", or "format 7 (not readable), ...".
  static QString describeFormat(quint32 format, int sampleRateHz, int channels);
  // The receive audio format last seen, empty before the first frame.
  QString rxFormat() const { return rxFormat_; }

signals:
  void sessionUp(const QString& host, quint16 port);
  void sessionDown(const QString& error);
  void dialChanged(qint64 hz);
  void modeChanged(const QString& mode);
  void pttChanged(bool on);
  // Receiver 0 passband, as reported. low and high keep the radio's sign.
  void receiveBandChanged(int lowHz, int highHz);
  // Receiver 0 S-meter in dBm (rx_sensors or rx_channel_sensors).
  void rxSmeterDbm(double dbm);
  // Lyra's receive SNR in dB (lyra_snr), when it sends it.
  void rxSnrDb(double snrDb);
  // Mono float32, one real channel taken from a type-1 RX frame.
  void rxAudio(int sampleRateHz, const QByteArray& mono);
  // Loopback of a type-2 TX frame after TX gain, one channel.
  // overFullScale is true when the unclamped samples passed ±1.
  // This is not a key and it is not START.
  void txMonitor(int sampleRateHz, const QByteArray& mono, bool overFullScale);
  // Host TX_CHRONO pull. length is the header scalar count. Answer with
  // pushTxAudio. This is not a key and it is not START.
  void txPull(int sampleRateHz, int length, int channels);
  // The receive audio format changed (first frame, or the server or
  // another client switched it). readable is false when STD drops it.
  void rxFormatChanged(const QString& text, bool readable);

private:
  void sendCommand(const QString& command);
  void beginSession();
  void handleCommand(const QString& raw);
  void yieldSingleClient();
  void stopAudio();
  void onBinary(const QByteArray& frame);
  void sendTxAudio(const float* samples, int count, int rate, int channels);
  void settle(const QString& error);
  void armTimeout(int token);

  class QWebSocket* socket_ = nullptr;
  QString host_;
  quint16 port_ = kDefaultPort;
  QString text_;
  int sampleRate_ = kAudioRate;
  int generation_ = 0;
  bool open_ = false;
  bool settled_ = true;
  bool userClose_ = false;
  bool transmit_ = false;
  bool audioStarted_ = false;
  float txGain_ = 1.0f;
  QString rxFormat_;
  quint32 lastFormat_ = 0xffffffffu;
  quint32 lastRate_ = 0;
  quint32 lastChannels_ = 0;
  // The stereo channel receive audio is read from: 0, or 1 when only the
  // right channel carries the receiver.
  int rxChannel_ = 0;
  // Receiver 0 audio was seen this recently (ms since epoch); other
  // receivers are dropped while it keeps coming.
  qint64 lastRx0Ms_ = 0;
};

void openTciConnectDialog(QWidget* parent, TciClient* client);
