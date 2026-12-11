// Copyright (C) 2026 Rick Langford (N8SDR)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "HeardWatch.h"

#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSettings>
#include <QTimer>
#include <QUrl>
#include <QUrlQuery>
#include <QXmlStreamReader>

#include <QTimeZone>

namespace {
// PSK Reporter asks clients not to query more often than every five minutes.
constexpr int kEveryMs = 5 * 60 * 1000;
// After a transmission, wait for the reports to come in before asking.
constexpr int kAfterTxMs = 90 * 1000;
// Asked only while we have transmitted this recently.
constexpr qint64 kTxWindowSecs = 30 * 60;
// Reports this old are dropped.
constexpr qint64 kKeepSecs = 15 * 60;
// WSPR transmits one 2-minute period in several, so look further back.
constexpr qint64 kWsprKeepSecs = 30 * 60;
// A WSPR spot reaches the database a few minutes after the period ends.
constexpr int kWsprAfterTxMs = 5 * 60 * 1000;

// Newest report per station and band.
QList<HeardReport> newestPerStation(const QList<HeardReport>& in) {
  QHash<QString, int> at;
  QList<HeardReport> newest;
  for (const HeardReport& r : in) {
    const QString key = r.call + QLatin1Char('|') + QString::number(r.freqHz / 1000000);
    auto it = at.constFind(key);
    if (it == at.constEnd()) {
      at.insert(key, newest.size());
      newest << r;
    } else if (r.time > newest.at(it.value()).time) {
      newest[it.value()] = r;
    }
  }
  return newest;
}
}  // namespace

HeardWatch::HeardWatch(QObject* parent) : QObject(parent) {
  net_ = new QNetworkAccessManager(this);
  timer_ = new QTimer(this);
  timer_->setInterval(kEveryMs);
  connect(timer_, &QTimer::timeout, this, &HeardWatch::poll);
  soon_ = new QTimer(this);
  soon_->setSingleShot(true);
  connect(soon_, &QTimer::timeout, this, &HeardWatch::poll);
  enabled_ = QSettings().value(QStringLiteral("pskr/heardMe"), false).toBool();
  if (enabled_)
    timer_->start();
}

void HeardWatch::setEnabled(bool on) {
  if (on == enabled_)
    return;
  enabled_ = on;
  QSettings().setValue(QStringLiteral("pskr/heardMe"), on);
  if (on) {
    timer_->start();
  } else {
    timer_->stop();
    soon_->stop();
    reports_.clear();
    lastError_.clear();
  }
  emit changed();
}

void HeardWatch::setCall(const QString& call) {
  const QString up = call.trimmed().toUpper();
  if (up == call_)
    return;
  call_ = up;
  reports_.clear();
  emit changed();
}

void HeardWatch::noteTransmit() {
  lastTx_ = QDateTime::currentDateTimeUtc();
  if (enabled_ && !soon_->isActive())
    soon_->start(wspr_ ? kWsprAfterTxMs : kAfterTxMs);
}

void HeardWatch::setWspr(bool on) {
  if (on == wspr_)
    return;
  wspr_ = on;
  reports_.clear();
  lastError_.clear();
  checkedAt_ = QDateTime();
  lastAsked_ = QDateTime();
  if (enabled_ && lastTx_.isValid() && lastTx_.secsTo(QDateTime::currentDateTimeUtc()) <= kTxWindowSecs)
    soon_->start(5000);
  emit changed();
}

QString HeardWatch::sourceName() const {
  return wspr_ ? QStringLiteral("WSPRnet") : QStringLiteral("PSK Reporter");
}

int HeardWatch::keepMinutes() const {
  return int((wspr_ ? kWsprKeepSecs : kKeepSecs) / 60);
}

QString HeardWatch::wsprUrl(const QString& call) {
  // The callsign goes into SQL: keep only what a callsign can hold.
  QString safe;
  for (const QChar c : call.trimmed().toUpper())
    if ((c >= QLatin1Char('A') && c <= QLatin1Char('Z')) || (c >= QLatin1Char('0') && c <= QLatin1Char('9')) ||
        c == QLatin1Char('/'))
      safe += c;
  const QString sql = QStringLiteral(
                          "SELECT time, frequency, rx_sign, rx_loc, snr FROM wspr.rx WHERE tx_sign = '%1' "
                          "AND time > subtractMinutes(now(), %2) ORDER BY time DESC LIMIT 500 FORMAT JSON")
                          .arg(safe)
                          .arg(kWsprKeepSecs / 60);
  QUrl url(QStringLiteral("https://db1.wspr.live/"));
  QUrlQuery q;
  q.addQueryItem(QStringLiteral("query"), sql);
  url.setQuery(q);
  return url.toString(QUrl::FullyEncoded);
}

QList<HeardReport> HeardWatch::parseWspr(const QByteArray& json, QString* error) {
  QJsonParseError pe;
  const QJsonDocument doc = QJsonDocument::fromJson(json, &pe);
  if (pe.error != QJsonParseError::NoError || !doc.isObject() || !doc.object().value(QLatin1String("data")).isArray()) {
    if (error)
      *error = QStringLiteral("WSPRnet sent something that is not a spot list.");
    return {};
  }
  QList<HeardReport> out;
  for (const QJsonValue& v : doc.object().value(QLatin1String("data")).toArray()) {
    const QJsonObject o = v.toObject();
    HeardReport r;
    r.call = o.value(QLatin1String("rx_sign")).toString().trimmed().toUpper();
    r.locator = o.value(QLatin1String("rx_loc")).toString().trimmed();
    r.mode = QStringLiteral("WSPR");
    // UInt64 comes as a number, or as a string under some settings.
    const QJsonValue f = o.value(QLatin1String("frequency"));
    r.freqHz = f.isString() ? f.toString().toLongLong() : qint64(f.toDouble());
    r.snr = o.value(QLatin1String("snr")).toInt();
    QDateTime t = QDateTime::fromString(o.value(QLatin1String("time")).toString(), QStringLiteral("yyyy-MM-dd HH:mm:ss"));
    t.setTimeZone(QTimeZone(QTimeZone::UTC));
    r.time = t;
    if (!r.call.isEmpty())
      out << r;
  }
  if (error)
    error->clear();
  return newestPerStation(out);
}

QString HeardWatch::url(const QString& call) {
  QUrl url(QStringLiteral("https://retrieve.pskreporter.info/query"));
  QUrlQuery q;
  q.addQueryItem(QStringLiteral("senderCallsign"), call);
  q.addQueryItem(QStringLiteral("flowStartSeconds"), QString::number(-kKeepSecs));
  q.addQueryItem(QStringLiteral("rronly"), QStringLiteral("1"));
  q.addQueryItem(QStringLiteral("noactive"), QStringLiteral("1"));
  url.setQuery(q);
  return url.toString(QUrl::FullyEncoded);
}

QList<HeardReport> HeardWatch::parse(const QByteArray& xml, QString* error) {
  QList<HeardReport> out;
  QXmlStreamReader reader(xml);
  bool sawList = false;
  while (!reader.atEnd()) {
    if (!reader.readNextStartElement())
      continue;
    if (reader.name() == QLatin1String("receptionReports")) {
      sawList = true;
      continue;
    }
    if (reader.name() != QLatin1String("receptionReport")) {
      reader.skipCurrentElement();
      continue;
    }
    const QXmlStreamAttributes a = reader.attributes();
    HeardReport r;
    r.call = a.value(QLatin1String("receiverCallsign")).toString().trimmed().toUpper();
    r.locator = a.value(QLatin1String("receiverLocator")).toString().trimmed();
    r.country = a.value(QLatin1String("receiverDXCC")).toString().trimmed();
    r.mode = a.value(QLatin1String("mode")).toString().trimmed();
    r.freqHz = a.value(QLatin1String("frequency")).toLongLong();
    r.snr = a.value(QLatin1String("sNR")).toInt();
    r.time = QDateTime::fromSecsSinceEpoch(a.value(QLatin1String("flowStartSeconds")).toLongLong(),
                                           QTimeZone(QTimeZone::UTC));
    if (!r.call.isEmpty())
      out << r;
    reader.skipCurrentElement();
  }
  if ((reader.hasError() && reader.error() != QXmlStreamReader::PrematureEndOfDocumentError) || !sawList) {
    if (error)
      *error = QStringLiteral("PSK Reporter sent something that is not a report list.");
    return {};
  }
  if (error)
    error->clear();
  return newestPerStation(out);
}

void HeardWatch::setReports(const QList<HeardReport>& reports) {
  const QDateTime cut = QDateTime::currentDateTimeUtc().addSecs(-(wspr_ ? kWsprKeepSecs : kKeepSecs));
  reports_.clear();
  for (const HeardReport& r : reports) {
    if (!r.time.isValid() || r.time >= cut)
      reports_ << r;
  }
  emit changed();
}

bool HeardWatch::due() const {
  if (!enabled_ || busy_ || call_.isEmpty() || !lastTx_.isValid())
    return false;
  const QDateTime now = QDateTime::currentDateTimeUtc();
  if (lastTx_.secsTo(now) > kTxWindowSecs)
    return false;
  return !lastAsked_.isValid() || lastAsked_.msecsTo(now) >= kEveryMs - 5000;
}

void HeardWatch::poll() {
  if (qEnvironmentVariableIsSet("STD_SELFTEST") || !due())
    return;
  busy_ = true;
  lastAsked_ = QDateTime::currentDateTimeUtc();
  const bool wspr = wspr_;
  QNetworkRequest request{QUrl(wspr ? wsprUrl(call_) : url(call_))};
  request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("STD/") + QStringLiteral(STD_VERSION));
  request.setTransferTimeout(60000);
  QNetworkReply* reply = net_->get(request);
  connect(reply, &QNetworkReply::finished, this, [this, reply, wspr] {
    reply->deleteLater();
    busy_ = false;
    // The mode changed while we asked: this answer is for the other source.
    if (wspr != wspr_)
      return;
    checkedAt_ = QDateTime::currentDateTimeUtc();
    if (reply->error() != QNetworkReply::NoError) {
      lastError_ = QStringLiteral("%1 did not answer (%2).").arg(sourceName(), reply->errorString());
      emit changed();
      return;
    }
    QString error;
    const QByteArray body = reply->readAll();
    const QList<HeardReport> list = wspr ? parseWspr(body, &error) : parse(body, &error);
    lastError_ = error;
    if (error.isEmpty())
      setReports(list);
    else
      emit changed();
  });
}
