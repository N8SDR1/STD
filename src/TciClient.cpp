// Copyright (C) 2026 Rick Langford (N8SDR)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "TciClient.h"
#include <QDateTime>

#include <QtEndian>

#include <QAbstractSocket>
#include <QCheckBox>
#include <QDataStream>
#include <QDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QList>
#include <QLineEdit>
#include <QPushButton>
#include <QSettings>
#include <QSpinBox>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>
#include <QWebSocket>
#include <QWidget>

#include <algorithm>
#include <cstdlib>
#include <cmath>
#include <cstring>

namespace {

constexpr int kHeaderBytes = 64;
constexpr int kSampleBytes = 4;  // float32
constexpr quint32 kFloat32 = 3;
constexpr quint32 kRxAudio = 1;
constexpr quint32 kTxAudio = 2;
constexpr quint32 kTxChrono = 3;

QStringList commandArgs(const QString& raw, QString* name) {
  const int split = raw.indexOf(':');
  const QString command = (split < 0 ? raw : raw.left(split)).trimmed();
  *name = command.toLower();
  if (split < 0 || split + 1 >= raw.size())
    return {};
  QStringList args = raw.mid(split + 1).split(',');
  for (QString& arg : args)
    arg = arg.trimmed();
  return args;
}

bool exclusiveSession(const QString& text) {
  const QString lower = text.toLower();
  return lower.contains(QLatin1String("one client")) ||
         lower.contains(QLatin1String("single client")) ||
         lower.contains(QLatin1String("another client")) ||
         lower.contains(QLatin1String("second client")) ||
         lower.contains(QLatin1String("already connected")) ||
         lower.contains(QLatin1String("already in use")) ||
         lower.contains(QLatin1String("only one")) ||
         lower.contains(QLatin1String("client limit")) ||
         (lower.contains(QLatin1String("busy")) && lower.contains(QLatin1String("client")));
}

bool flagIsTrue(const QString& text, bool* ok) {
  const QString value = text.trimmed().toLower();
  if (value == QLatin1String("true") || value == QLatin1String("1")) {
    *ok = true;
    return true;
  }
  if (value == QLatin1String("false") || value == QLatin1String("0")) {
    *ok = true;
    return false;
  }
  *ok = false;
  return false;
}

}  // namespace

TciClient::TciClient(QObject* parent) : QObject(parent) {}

void TciClient::connectToHost(const QString& hostText, quint16 port) {
  ++generation_;
  const int token = generation_;
  settled_ = false;
  userClose_ = false;
  open_ = false;
  transmit_ = false;
  audioStarted_ = false;
  text_.clear();
  sampleRate_ = kAudioRate;

  QString host = hostText.trimmed();
  if (host.startsWith(QLatin1String("ws://"), Qt::CaseInsensitive) ||
      host.startsWith(QLatin1String("wss://"), Qt::CaseInsensitive)) {
    const QUrl pasted(host);
    if (!pasted.host().isEmpty())
      host = pasted.host();
    if (pasted.port() > 0)
      port = static_cast<quint16>(pasted.port());
  }

  if (host.isEmpty() || port == 0) {
    settle(host.isEmpty() ? QStringLiteral("enter a host") : QStringLiteral("enter a port"));
    return;
  }

  host_ = host;
  port_ = port;

  if (socket_) {
    socket_->disconnect(this);
    socket_->abort();
    socket_->deleteLater();
    socket_ = nullptr;
  }

  socket_ = new QWebSocket(QString(), QWebSocketProtocol::VersionLatest, this);
  connect(socket_, &QWebSocket::connected, this, [this] {
    if (settled_)
      return;
    open_ = true;
    beginSession();
    emit sessionUp(host_, port_);
  });
  connect(socket_, &QWebSocket::disconnected, this, [this] {
    if (settled_ || userClose_)
      return;
    if (!open_)
      return;
    const QString reason = socket_ ? socket_->closeReason() : QString();
    if (exclusiveSession(reason)) {
      yieldSingleClient();
      return;
    }
    settle(reason.isEmpty() ? QStringLiteral("the TCI socket closed") : reason);
  });
  connect(socket_, &QWebSocket::errorOccurred, this, [this](QAbstractSocket::SocketError) {
    if (settled_ || userClose_)
      return;
    const QString reason = socket_ ? socket_->errorString() : QString();
    if (exclusiveSession(reason)) {
      yieldSingleClient();
      return;
    }
    // A live socket reports the close reason on disconnected. Settling
    // here would hide "this TCI server allows one client".
    if (open_)
      return;
    settle(reason.isEmpty() ? QStringLiteral("the TCI socket failed") : reason);
  });
  connect(socket_, &QWebSocket::textMessageReceived, this, [this](const QString& message) {
    text_ += message;
    int end = -1;
    while ((end = text_.indexOf(';')) >= 0) {
      const QString command = text_.left(end).trimmed();
      text_.remove(0, end + 1);
      if (!command.isEmpty())
        handleCommand(command);
    }
  });
  connect(socket_, &QWebSocket::binaryMessageReceived, this, [this](const QByteArray& frame) {
    onBinary(frame);
  });

  QUrl url;
  url.setScheme(QStringLiteral("ws"));
  url.setHost(host_);
  url.setPort(port_);
  socket_->open(url);
  armTimeout(token);
}

void TciClient::disconnectFromHost() {
  if (settled_ && !open_)
    return;
  userClose_ = true;
  ++generation_;
  // AUDIO_STOP is per socket. It drops this subscription only.
  // Unkey first if this socket was the one that sent TRX.
  if (transmit_)
    setTransmit(false);
  if (socket_)
    socket_->flush();
  stopAudio();
  open_ = false;
  transmit_ = false;
  if (socket_)
    socket_->close();
  settle(QString());
}

bool TciClient::setTransmit(bool on) {
  if (!socket_ || socket_->state() != QAbstractSocket::ConnectedState || !open_) {
    transmit_ = false;
    return false;
  }
  if (on == transmit_)
    return true;
  // true keys. false unkeys, and only after this socket sent true.
  transmit_ = on;
  sendCommand(on ? QStringLiteral("trx:0,true,tci") : QStringLiteral("trx:0,false"));
  return true;
}

void TciClient::setDialHz(qint64 hz) {
  if (hz <= 0)
    return;
  // MSHV Network::set_freq for a TCI model. Receiver 0, VFO A.
  sendCommand(QStringLiteral("vfo:0,0,%1").arg(hz));
}

void TciClient::setSideband(const QString& sideband) {
  const QString token = sideband.trimmed().toLower();
  if (token != QLatin1String("digu") && token != QLatin1String("digl"))
    return;
  // MSHV Network::set_mode writes modulation:<trx>,<mode>. DIGL is
  // the same command with the lower sideband token.
  sendCommand(QStringLiteral("modulation:0,%1").arg(token));
}

void TciClient::sendCommand(const QString& command) {
  if (!socket_ || socket_->state() != QAbstractSocket::ConnectedState)
    return;
  socket_->sendTextMessage(command.endsWith(';') ? command : command + QLatin1Char(';'));
}

void TciClient::enableRxSensors() {
  if (!open_)
    return;
  sendCommand(QStringLiteral("rx_sensors_enable:true,200"));
}

void TciClient::beginSession() {
  // Receiver 0, real RX audio, this socket only. Lyra stores that
  // flag per client and does not treat it as startRequested, so a
  // live Protocol 2 session stays up. START would close that session.
  // AUDIO_SAMPLERATE and AUDIO_STREAM_* are global, so they are not
  // sent. A band button may write VFO and MODULATION later. TRX is
  // not sent here. Tune and TX are the only callers of setTransmit.
  sendCommand(QStringLiteral("AUDIO_START:0"));
  audioStarted_ = true;
  rxChannel_ = 0;
  lastFormat_ = 0xffffffffu;
  lastRx0Ms_ = 0;
}

void TciClient::stopAudio() {
  if (!audioStarted_)
    return;
  audioStarted_ = false;
  sendCommand(QStringLiteral("AUDIO_STOP:0"));
}

void TciClient::yieldSingleClient() {
  if (settled_)
    return;
  // Drop our socket so the client that was already there can have the
  // radio back. Staying connected is what leaves that session down.
  stopAudio();
  userClose_ = true;
  ++generation_;
  open_ = false;
  transmit_ = false;
  settle(QStringLiteral("this TCI server allows one client"));
  if (socket_ && socket_->state() != QAbstractSocket::UnconnectedState)
    socket_->close();
}

void TciClient::handleCommand(const QString& raw) {
  if (exclusiveSession(raw)) {
    yieldSingleClient();
    return;
  }
  QString name;
  const QStringList args = commandArgs(raw, &name);
  if (name == QLatin1String("audio_samplerate") && !args.isEmpty()) {
    bool ok = false;
    const int rate = args.at(0).toInt(&ok);
    if (ok && rate > 0)
      sampleRate_ = rate;
    return;
  }
  if (name == QLatin1String("vfo") && args.size() >= 3) {
    bool ok = false;
    const qint64 hz = args.at(2).toLongLong(&ok);
    if (ok && args.at(0) == QLatin1String("0") && args.at(1) == QLatin1String("0"))
      emit dialChanged(hz);
    return;
  }
  if (name == QLatin1String("rx_filter_band") && args.size() >= 3) {
    if (args.at(0) != QLatin1String("0"))
      return;
    bool okLo = false;
    bool okHi = false;
    const int low = args.at(1).toInt(&okLo);
    const int high = args.at(2).toInt(&okHi);
    if (okLo && okHi)
      emit receiveBandChanged(low, high);
    return;
  }
  if ((name == QLatin1String("rx_sensors") && args.size() >= 2) ||
      (name == QLatin1String("rx_channel_sensors") && args.size() >= 3) ||
      (name == QLatin1String("rx_channel_sensors_ex") && args.size() >= 3)) {
    const bool channel = name != QLatin1String("rx_sensors");
    if (args.at(0) != QLatin1String("0") || (channel && args.at(1) != QLatin1String("0")))
      return;
    bool ok = false;
    const double dbm = args.at(channel ? 2 : 1).toDouble(&ok);
    if (ok)
      emit rxSmeterDbm(dbm);
    return;
  }
  if (name == QLatin1String("lyra_snr") && !args.isEmpty()) {
    bool ok = false;
    const double snr = args.at(0).toDouble(&ok);
    if (ok)
      emit rxSnrDb(snr);
    return;
  }
  if (name == QLatin1String("modulation") && args.size() >= 2) {
    if (args.at(0) == QLatin1String("0") && !args.at(1).isEmpty())
      emit modeChanged(args.at(1));
    return;
  }
  if (name == QLatin1String("trx") && args.size() >= 2) {
    if (args.at(0) != QLatin1String("0"))
      return;
    bool ok = false;
    const bool on = flagIsTrue(args.at(1), &ok);
    if (ok)
      emit pttChanged(on);
  }
}

void TciClient::onBinary(const QByteArray& frame) {
  if (frame.size() < kHeaderBytes)
    return;

  QDataStream stream(frame);
  stream.setByteOrder(QDataStream::LittleEndian);
  stream.setFloatingPointPrecision(QDataStream::SinglePrecision);
  quint32 receiver = 0;
  quint32 sampleRate = 0;
  quint32 format = 0;
  quint32 codec = 0;
  quint32 crc = 0;
  quint32 length = 0;
  quint32 type = 0;
  quint32 channels = 0;
  stream >> receiver >> sampleRate >> format >> codec >> crc >> length >> type >> channels;
  if (stream.status() != QDataStream::Ok)
    return;

  Q_UNUSED(codec);
  Q_UNUSED(crc);
  const int payloadBytes = frame.size() - kHeaderBytes;
  // Host pull. The reply is type-2 audio from the TX pump. No START.
  if (type == kTxChrono) {
    if (length > 0 && length <= 16384)
      emit txPull(int(sampleRate), int(length), int(channels < 1 ? 1 : channels));
    return;
  }
  if (type != kRxAudio)
    return;

  // Lyra's type-1 payload is one demodulated channel, duplicated when
  // the header says stereo. Channel 0 is that real audio. No TX reply.
  const int ch = channels < 1 ? 1 : int(channels);
  const int bps = containerBytes(format, payloadBytes, int(length));
  // AUDIO_STREAM_SAMPLE_TYPE is global: any client, or the server, can
  // change the format mid-session. Follow it and say so.
  if (format != lastFormat_ || sampleRate != lastRate_ || channels != lastChannels_) {
    lastFormat_ = format;
    lastRate_ = sampleRate;
    lastChannels_ = channels;
    rxFormat_ = describeFormat(format, int(sampleRate), ch);
    qInfo("TCI receive audio: %s", qPrintable(rxFormat_));
    emit rxFormatChanged(rxFormat_, bps != 0);
  }
  if (bps == 0 || length == 0)
    return;
  // Trust the bytes that arrived over the header's count if they differ.
  int scalars = int(length);
  if (payloadBytes < scalars * bps)
    scalars = payloadBytes / bps;
  const int frames = scalars / ch;
  if (frames <= 0)
    return;
  // We asked for receiver 0. Some servers send every receiver's audio to
  // every client; mixing two receivers into one stream breaks decoding.
  // A server that numbers its only receiver differently still works:
  // other receivers are dropped only while receiver 0 keeps arriving.
  const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
  if (receiver == 0)
    lastRx0Ms_ = nowMs;
  else if (nowMs - lastRx0Ms_ <= 2000)
    return;

  QByteArray mono(frames * int(sizeof(float)), Qt::Uninitialized);
  float* dst = reinterpret_cast<float*>(mono.data());
  const char* base = frame.constData() + kHeaderBytes;
  if (!decodeChannel0(format, base, frames, ch, dst, bps))
    return;
  // Lyra and stock Thetis put the same receiver audio in both channels;
  // when the left is silent and the right is not, the receiver is on the
  // right, so read that one.
  if (ch >= 2) {
    auto rmsOf = [frames](const float* x) {
      double sum = 0.0;
      for (int i = 0; i < frames; ++i)
        sum += double(x[i]) * double(x[i]);
      return std::sqrt(sum / frames);
    };
    const double rms0 = rmsOf(dst);
    QByteArray right(frames * int(sizeof(float)), Qt::Uninitialized);
    auto* r = reinterpret_cast<float*>(right.data());
    if (decodeChannel0(format, base + bps, frames, ch, r, bps)) {
      const double rms1 = rmsOf(r);
      if (rxChannel_ == 0 && rms1 > 1.0e-6 && rms1 > rms0 * 4.0)
        rxChannel_ = 1;
      else if (rxChannel_ == 1 && rms0 > 1.0e-6 && rms0 > rms1 * 4.0)
        rxChannel_ = 0;
      if (rxChannel_ == 1)
        std::memcpy(dst, r, size_t(frames) * sizeof(float));
    }
  }
  if (sampleRate > 0)
    sampleRate_ = int(sampleRate);
  emit rxAudio(sampleRate_, mono);
}

int TciClient::bytesPerSample(quint32 format) {
  switch (format) {
    case kInt16:
      return 2;
    case kInt24:
      return 3;
    case kInt32:
    case kFloat32Format:
      return 4;
    default:
      return 0;
  }
}

int TciClient::containerBytes(quint32 format, int payloadBytes, int scalars) {
  const int own = bytesPerSample(format);
  if (format == kInt24 && scalars > 0 && payloadBytes >= scalars * 4 && payloadBytes < scalars * 4 + 4)
    return 4;
  return own;
}

bool TciClient::decodeChannel0(quint32 format, const char* src, int frames, int channels, float* dst,
                               int container) {
  const int own = bytesPerSample(format);
  if (own == 0 || !src || !dst || frames < 0)
    return false;
  const int bps = container > 0 ? container : own;
  if (format == kInt24 && bps == 4) {
    // 24-bit in 32-bit words: low-justified (±2^23) or left-justified
    // (±2^31). Judge the block by its largest value.
    const int stride = (channels < 1 ? 1 : channels) * 4;
    qint64 peak = 0;
    for (int i = 0; i < frames; ++i)
      peak = std::max<qint64>(peak, std::abs(qint64(qFromLittleEndian<qint32>(src + i * stride))));
    const double full = peak <= (qint64(1) << 23) ? 8388608.0 : 2147483648.0;
    for (int i = 0; i < frames; ++i)
      dst[i] = float(double(qFromLittleEndian<qint32>(src + i * stride)) / full);
    return true;
  }
  const int stride = (channels < 1 ? 1 : channels) * bps;
  for (int i = 0; i < frames; ++i) {
    const auto* p = reinterpret_cast<const unsigned char*>(src + i * stride);
    switch (format) {
      case kInt16:
        dst[i] = float(qFromLittleEndian<qint16>(p)) / 32768.0f;
        break;
      case kInt24: {
        // Three bytes, little-endian, sign in the top bit of the third.
        qint32 v = qint32(p[0]) | (qint32(p[1]) << 8) | (qint32(p[2]) << 16);
        if (v & 0x800000)
          v -= 0x1000000;
        dst[i] = float(v) / 8388608.0f;
        break;
      }
      case kInt32:
        dst[i] = float(double(qFromLittleEndian<qint32>(p)) / 2147483648.0);
        break;
      default: {
        const quint32 bits = qFromLittleEndian<quint32>(p);
        float value = 0.0f;
        std::memcpy(&value, &bits, sizeof(value));
        dst[i] = value;
        break;
      }
    }
  }
  return true;
}

QString TciClient::describeFormat(quint32 format, int sampleRateHz, int channels) {
  QString kind;
  switch (format) {
    case kInt16:
      kind = QStringLiteral("16-bit");
      break;
    case kInt24:
      kind = QStringLiteral("24-bit");
      break;
    case kInt32:
      kind = QStringLiteral("32-bit integer");
      break;
    case kFloat32Format:
      kind = QStringLiteral("32-bit float");
      break;
    default:
      kind = QStringLiteral("format %1 (STD cannot read it)").arg(format);
      break;
  }
  return QStringLiteral("%1, %2 Hz, %3 channel%4")
      .arg(kind)
      .arg(sampleRateHz)
      .arg(channels)
      .arg(channels == 1 ? QString() : QStringLiteral("s"));
}

void TciClient::setTxGain(float linear) {
  if (!(linear > 0.0f))
    linear = 1.0f;
  txGain_ = linear;
}

void TciClient::pushTxAudio(const float* samples, int count, int sampleRateHz, int channels) {
  if (sampleRateHz == 48000)
    sampleRate_ = sampleRateHz;
  const int rate = sampleRateHz > 0 ? sampleRateHz : 48000;
  const int ch = channels == 2 ? 2 : 1;
  sendTxAudio(samples, count, rate, ch);
}

void TciClient::sendTxAudio(const float* samples, int count, int rate, int channels) {
  if (!socket_ || !open_ || !transmit_ || count <= 0 || !samples)
    return;
  if (channels != 1 && channels != 2)
    channels = 1;
  if (rate <= 0)
    rate = 48000;

  QByteArray frame;
  QDataStream stream(&frame, QIODevice::WriteOnly);
  stream.setByteOrder(QDataStream::LittleEndian);
  stream.setFloatingPointPrecision(QDataStream::SinglePrecision);
  stream << quint32(0) << quint32(rate) << kFloat32 << quint32(0) << quint32(0) << quint32(count)
         << kTxAudio << quint32(channels);
  for (int i = 0; i < 8; ++i)
    stream << quint32(0);
  const float gain = txGain_;
  for (int i = 0; i < count; ++i)
    stream << samples[i] * gain;
  if (frame.size() != kHeaderBytes + count * kSampleBytes)
    return;
  socket_->sendBinaryMessage(frame);
  const int frames = channels == 2 ? count / 2 : count;
  if (frames <= 0)
    return;
  QByteArray monitor(frames * int(sizeof(float)), Qt::Uninitialized);
  auto* shaped = reinterpret_cast<float*>(monitor.data());
  int over = 0;
  for (int i = 0; i < frames; ++i) {
    const float raw = samples[channels == 2 ? i * 2 : i] * gain;
    if (std::fabs(raw) > 1.0f)
      ++over;
    shaped[i] = std::clamp(raw, -1.0f, 1.0f);
  }
  emit txMonitor(rate, monitor, over * 8 > frames);
}

void TciClient::settle(const QString& error) {
  if (settled_)
    return;
  settled_ = true;
  open_ = false;
  transmit_ = false;
  emit sessionDown(error);
}

void TciClient::armTimeout(int token) {
  QTimer::singleShot(8000, this, [this, token] {
    if (token != generation_ || settled_ || open_)
      return;
    settle(QStringLiteral("timed out waiting for the TCI socket"));
    if (socket_)
      socket_->abort();
  });
}

void openTciConnectDialog(QWidget* parent, TciClient* client) {
  QSettings settings;
  QString host = settings.value(QStringLiteral("tci/host"), QStringLiteral("127.0.0.1")).toString();
  int port = settings.value(QStringLiteral("tci/port"), TciClient::kDefaultPort).toInt();
  if (port < 1 || port > 65535)
    port = TciClient::kDefaultPort;

  QDialog dialog(parent);
  dialog.setWindowTitle(QStringLiteral("TCI radio"));
  dialog.setModal(true);
  dialog.setMinimumWidth(380);

  auto* hostEdit = new QLineEdit(host, &dialog);
  hostEdit->setObjectName(QStringLiteral("tciHost"));
  hostEdit->setPlaceholderText(QStringLiteral("127.0.0.1"));
  hostEdit->setClearButtonEnabled(true);

  auto* portEdit = new QSpinBox(&dialog);
  portEdit->setObjectName(QStringLiteral("tciPort"));
  portEdit->setRange(1, 65535);
  portEdit->setValue(port);
  portEdit->setToolTip(QStringLiteral("TCI port. The usual default is 50001."));

  auto* form = new QFormLayout;
  form->setContentsMargins(0, 0, 0, 0);
  form->setSpacing(8);
  form->addRow(QStringLiteral("Host"), hostEdit);
  form->addRow(QStringLiteral("Port"), portEdit);

  const bool savedConnect = settings.value(QStringLiteral("tci/autoConnect"), true).toBool();
  const bool savedMonitor = settings.value(QStringLiteral("tci/autoMonitor"), true).toBool();
  auto* autoConnect = new QCheckBox(QStringLiteral("Auto-connect"), &dialog);
  autoConnect->setObjectName(QStringLiteral("tciAutoConnectBox"));
  autoConnect->setChecked(savedConnect);
  autoConnect->setToolTip(QStringLiteral(
      "On launch, open the saved host and port. Sends AUDIO_START only. Does not send START and does not key."));
  auto* autoMonitor = new QCheckBox(QStringLiteral("Auto monitor"), &dialog);
  autoMonitor->setObjectName(QStringLiteral("tciAutoMonitorBox"));
  autoMonitor->setChecked(savedMonitor);
  autoMonitor->setToolTip(QStringLiteral(
      "Stay on receive and decode. Does not transmit."));

  auto* note = new QLabel(
      QStringLiteral(
          "Connect shares the radio and subscribes to receive audio. "
          "It does not send START, and it does not key. "
          "Auto-connect uses this host and port the next time STD opens. "
          "Auto monitor stays on receive and decode and does not transmit. "
          "A band button sets the FT8 dial and the sideband."),
      &dialog);
  note->setWordWrap(true);
  note->setObjectName(QStringLiteral("panelNote"));

  auto* connectButton = new QPushButton(client->isOpen() ? QStringLiteral("Disconnect")
                                                          : QStringLiteral("Connect"),
                                         &dialog);
  auto* closeButton = new QPushButton(QStringLiteral("Close"), &dialog);
  auto* buttons = new QHBoxLayout;
  buttons->addStretch(1);
  buttons->addWidget(connectButton);
  buttons->addWidget(closeButton);

  auto* layout = new QVBoxLayout(&dialog);
  layout->setContentsMargins(16, 16, 16, 16);
  layout->setSpacing(12);
  layout->addLayout(form);
  layout->addWidget(autoConnect);
  layout->addWidget(autoMonitor);
  layout->addWidget(note);
  layout->addLayout(buttons);

  QObject::connect(autoConnect, &QCheckBox::toggled, &dialog, [](bool on) {
    QSettings store;
    store.setValue(QStringLiteral("tci/autoConnect"), on);
  });
  QObject::connect(autoMonitor, &QCheckBox::toggled, &dialog, [](bool on) {
    QSettings store;
    store.setValue(QStringLiteral("tci/autoMonitor"), on);
  });

  QObject::connect(closeButton, &QPushButton::clicked, &dialog, &QDialog::accept);
  QObject::connect(connectButton, &QPushButton::clicked, &dialog, [client, hostEdit, portEdit, connectButton] {
    if (client->isOpen()) {
      client->disconnectFromHost();
      return;
    }
    const QString nextHost = hostEdit->text().trimmed();
    const quint16 nextPort = static_cast<quint16>(portEdit->value());
    QSettings store;
    store.setValue(QStringLiteral("tci/host"), nextHost);
    store.setValue(QStringLiteral("tci/port"), nextPort);
    connectButton->setEnabled(false);
    client->connectToHost(nextHost, nextPort);
  });
  QObject::connect(client, &TciClient::sessionUp, &dialog, [connectButton](const QString&, quint16) {
    connectButton->setEnabled(true);
    connectButton->setText(QStringLiteral("Disconnect"));
  });
  QObject::connect(client, &TciClient::sessionDown, &dialog, [connectButton](const QString&) {
    connectButton->setEnabled(true);
    connectButton->setText(QStringLiteral("Connect"));
  });

  hostEdit->setFocus();
  dialog.exec();
}
