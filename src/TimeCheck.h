// Copyright (C) 2026 Rick Langford (N8SDR)
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Asks an internet time server how far this PC's clock is off (SNTP, RFC
// 4330). It works with no decodes at all, which is when the clock is worst.
// It sends one empty time request and nothing about the station. It only
// measures: it never sets the clock and does not key.

#pragma once

#include <QByteArray>
#include <QElapsedTimer>
#include <QList>
#include <QObject>
#include <QPair>
#include <QString>

class QTimer;
class QUdpSocket;

class TimeCheck : public QObject {
  Q_OBJECT

public:
  explicit TimeCheck(QObject* parent = nullptr);

  // Options → Time Synchronization. On until turned off.
  static bool enabled();
  static void setEnabled(bool on);

  // Starts a check unless one is running. Ends in finished().
  void start();
  bool busy() const { return busy_; }

  // The last answer. Positive seconds: this PC's clock is fast.
  bool known() const { return known_; }
  double seconds() const { return seconds_; }
  QString server() const { return server_; }
  void forget();

  // The 48-byte request. cookie comes back in the answer, so a stray or
  // forged packet is not taken for one.
  static QByteArray request(quint64 cookie);
  // Reads an answer that came in at wallMs (this PC's UTC clock, ms) after
  // roundTripMs. False when it is not a usable answer to that request.
  static bool readAnswer(const QByteArray& packet, quint64 cookie, qint64 wallMs, double roundTripMs,
                         double* pcFastSeconds);
  // "3.5 s", "12 min", "5 h", "3 days".
  static QString amount(double seconds);

  // Self-test: ask these servers instead.
  void setServersForTest(const QList<QPair<QString, quint16>>& servers, int timeoutMs);

signals:
  // ok is false when no server answered or two of them disagreed.
  void finished(bool ok);

private:
  void ask();
  void answer();
  void next();
  void done(bool ok);

  QUdpSocket* socket_ = nullptr;
  QTimer* timeout_ = nullptr;
  QElapsedTimer since_;
  QList<QPair<QString, quint16>> servers_;
  int timeoutMs_ = 4000;
  int at_ = 0;
  quint64 cookie_ = 0;
  bool busy_ = false;
  bool known_ = false;
  double seconds_ = 0.0;
  QString server_;
  // A first answer that says the clock is off, waiting for a second opinion.
  bool held_ = false;
  double heldSeconds_ = 0.0;
  QString heldServer_;
};

// Notices signals on the band with nothing decoding: eight FT8 periods with
// signals in them and at most one decode (a stray false one) between them.
class NoDecodeWatch {
public:
  // A period is being decoded; signalCount is how many stand over the noise.
  void period(int signalCount, qint64 nowMs);
  void decoded();
  void reset();
  // True once for each stretch of silence, then not again until something
  // decodes properly or reset().
  bool take();

private:
  struct Slot {
    qint64 ms;
    int decodes;
  };
  QList<Slot> slots_;
  bool told_ = false;
};
