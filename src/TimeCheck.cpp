// Copyright (C) 2026 Rick Langford (N8SDR)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "TimeCheck.h"

#include <QDateTime>
#include <QRandomGenerator>
#include <QSettings>
#include <QTimer>
#include <QUdpSocket>
#include <QtEndian>

#include <cmath>

namespace {
constexpr int kPacket = 48;
// NTP counts seconds from 1900, Unix from 1970.
constexpr qint64 kNtpToUnix = 2208988800LL;
// A slower answer than this cannot place the clock well enough.
constexpr double kMaxRoundTripMs = 1000.0;
// An answer this far off is checked against the second server.
constexpr double kAskAgainSeconds = 0.25;
// Two servers this close agree.
constexpr double kAgreeSeconds = 0.6;

// NoDecodeWatch.
constexpr int kMinSignals = 4;
constexpr int kPeriods = 8;
constexpr int kStrayDecodes = 1;
constexpr qint64 kStaleMs = 6 * 60 * 1000;

// An NTP timestamp as Unix milliseconds. The 32-bit seconds wrap in 2036.
double unixMs(const char* at) {
  const quint32 secs = qFromBigEndian<quint32>(at);
  const quint32 frac = qFromBigEndian<quint32>(at + 4);
  const qint64 era = secs < 0x80000000u ? (qint64(1) << 32) : 0;
  return double(qint64(secs) + era - kNtpToUnix) * 1000.0 + double(frac) * 1000.0 / 4294967296.0;
}
}  // namespace

TimeCheck::TimeCheck(QObject* parent) : QObject(parent) {
  servers_ = {{QStringLiteral("time.cloudflare.com"), 123}, {QStringLiteral("time.windows.com"), 123}};
  timeout_ = new QTimer(this);
  timeout_->setSingleShot(true);
  connect(timeout_, &QTimer::timeout, this, &TimeCheck::next);
}

bool TimeCheck::enabled() {
  return QSettings().value(QStringLiteral("clock/internetCheck"), true).toBool();
}

void TimeCheck::setEnabled(bool on) {
  QSettings().setValue(QStringLiteral("clock/internetCheck"), on);
}

void TimeCheck::setServersForTest(const QList<QPair<QString, quint16>>& servers, int timeoutMs) {
  servers_ = servers;
  timeoutMs_ = timeoutMs;
}

void TimeCheck::forget() {
  known_ = false;
  seconds_ = 0.0;
  server_.clear();
}

void TimeCheck::start() {
  if (busy_)
    return;
  busy_ = true;
  held_ = false;
  at_ = 0;
  ask();
}

void TimeCheck::ask() {
  if (socket_) {
    socket_->disconnect(this);
    socket_->deleteLater();
    socket_ = nullptr;
  }
  if (at_ >= servers_.size()) {
    // Nobody left to confirm a first answer: it stands.
    if (held_) {
      known_ = true;
      seconds_ = heldSeconds_;
      server_ = heldServer_;
    }
    done(held_);
    return;
  }
  cookie_ = QRandomGenerator::global()->generate64() | 1u;
  socket_ = new QUdpSocket(this);
  connect(socket_, &QUdpSocket::connected, this, [this] {
    since_.start();
    socket_->write(request(cookie_));
  });
  connect(socket_, &QUdpSocket::readyRead, this, &TimeCheck::answer);
  connect(socket_, &QUdpSocket::errorOccurred, this, [this] {
    // Leave the socket's own signal before replacing it.
    timeout_->start(0);
  });
  timeout_->start(timeoutMs_);
  socket_->connectToHost(servers_.at(at_).first, servers_.at(at_).second);
}

void TimeCheck::answer() {
  while (socket_ && socket_->hasPendingDatagrams()) {
    const double trip = double(since_.nsecsElapsed()) / 1.0e6;
    const qint64 wall = QDateTime::currentMSecsSinceEpoch();
    QByteArray packet(int(socket_->pendingDatagramSize()), '\0');
    if (socket_->readDatagram(packet.data(), packet.size()) < kPacket)
      continue;
    double off = 0.0;
    if (!readAnswer(packet, cookie_, wall, trip, &off))
      continue;
    const QString name = servers_.at(at_).first;
    if (held_) {
      // The second opinion. A disagreement says nothing about this clock.
      const bool agree = std::fabs(off - heldSeconds_) <= kAgreeSeconds;
      if (agree) {
        known_ = true;
        seconds_ = off;
        server_ = name;
      }
      done(agree);
      return;
    }
    if (std::fabs(off) >= kAskAgainSeconds) {
      held_ = true;
      heldSeconds_ = off;
      heldServer_ = name;
      next();
      return;
    }
    known_ = true;
    seconds_ = off;
    server_ = name;
    done(true);
    return;
  }
}

void TimeCheck::next() {
  timeout_->stop();
  ++at_;
  ask();
}

void TimeCheck::done(bool ok) {
  timeout_->stop();
  if (socket_) {
    socket_->disconnect(this);
    socket_->deleteLater();
    socket_ = nullptr;
  }
  busy_ = false;
  emit finished(ok);
}

QByteArray TimeCheck::request(quint64 cookie) {
  QByteArray p(kPacket, '\0');
  p[0] = char(0x23);  // version 4, client
  qToBigEndian<quint64>(cookie, p.data() + 40);
  return p;
}

bool TimeCheck::readAnswer(const QByteArray& packet, quint64 cookie, qint64 wallMs, double roundTripMs,
                           double* pcFastSeconds) {
  if (packet.size() < kPacket || !pcFastSeconds)
    return false;
  const auto* p = packet.constData();
  const int leap = (quint8(p[0]) >> 6) & 3;
  const int mode = quint8(p[0]) & 7;
  const int stratum = quint8(p[1]);
  // 3 is a server that has no time itself; stratum 0 is a refusal.
  if (leap == 3 || mode != 4 || stratum < 1 || stratum > 15)
    return false;
  if (qFromBigEndian<quint64>(p + 24) != cookie || qFromBigEndian<quint64>(p + 40) == 0)
    return false;
  if (roundTripMs < 0.0 || roundTripMs > kMaxRoundTripMs)
    return false;
  // The server's own turnaround is not travel time.
  const double received = unixMs(p + 32);
  const double sent = unixMs(p + 40);
  double travel = roundTripMs - (sent - received);
  if (travel < 0.0 || travel > roundTripMs)
    travel = roundTripMs;
  *pcFastSeconds = (double(wallMs) - (sent + travel / 2.0)) / 1000.0;
  return true;
}

QString TimeCheck::amount(double seconds) {
  const double s = std::fabs(seconds);
  if (s < 60.0)
    return QStringLiteral("%1 s").arg(s, 0, 'f', 1);
  if (s < 3600.0)
    return QStringLiteral("%1 min").arg(std::round(s / 60.0), 0, 'f', 0);
  if (s < 48.0 * 3600.0)
    return QStringLiteral("%1 h").arg(std::round(s / 3600.0), 0, 'f', 0);
  return QStringLiteral("%1 days").arg(std::round(s / 86400.0), 0, 'f', 0);
}

void NoDecodeWatch::period(int signalCount, qint64 nowMs) {
  while (!slots_.isEmpty() && (nowMs - slots_.first().ms > kStaleMs || nowMs < slots_.first().ms))
    slots_.removeFirst();
  if (signalCount < kMinSignals)
    return;
  slots_.push_back(Slot{nowMs, 0});
  // The newest period is still being decoded, so keep one more than we judge.
  while (slots_.size() > kPeriods + 1)
    slots_.removeFirst();
}

void NoDecodeWatch::decoded() {
  if (!slots_.isEmpty())
    ++slots_.last().decodes;
  int sum = 0;
  for (const Slot& s : slots_)
    sum += s.decodes;
  if (sum > kStrayDecodes)
    told_ = false;
}

void NoDecodeWatch::reset() {
  slots_.clear();
  told_ = false;
}

bool NoDecodeWatch::take() {
  if (told_ || slots_.size() <= kPeriods)
    return false;
  int sum = 0;
  for (const Slot& s : slots_)
    sum += s.decodes;
  if (sum > kStrayDecodes)
    return false;
  told_ = true;
  return true;
}
