// Copyright (C) 2026 Rick Langford (N8SDR)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "rade/StationMap.h"

#include "WxFeed.h"

#include <QApplication>
#include <QCloseEvent>
#include <QFile>
#include <QFontMetrics>
#include <QLocale>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QSettings>
#include <QWheelEvent>

#include <algorithm>
#include <cmath>

namespace {

constexpr double kRad = 3.141592653589793 / 180.0;
constexpr double kNorth = 84.0;
constexpr double kSouth = -58.0;
constexpr double kMaxScale = 80.0;
constexpr int kInfoHeight = 30;
constexpr int kDot = 5;
constexpr int kReach = 11;

QFont uiFont(int px, bool bold = false) {
  QFont font(QStringLiteral("Segoe UI"));
  font.setPixelSize(px);
  font.setBold(bold);
  return font;
}

QString geometryKey() {
  return QStringLiteral("rade/mapGeometry");
}

}  // namespace

StationMap::StationMap(QWidget* parent) : QWidget(parent, Qt::Window) {
  setObjectName(QStringLiteral("radeStationMap"));
  setWindowTitle(QStringLiteral("STD station map"));
  setAttribute(Qt::WA_ShowWithoutActivating);
  setMinimumSize(420, 240);
  resize(960, 420);
  setToolTip(QStringLiteral(
      "The stations in the RADE list, by locator. Red is on the air, green is receiving, blue is the rest. "
      "Click a station to select its row and see the path, distance, and heading. "
      "The wheel zooms and dragging moves the map. This does not tune, key, or send START."));
  worldButton_ = new QPushButton(QStringLiteral("World"), this);
  worldButton_->setObjectName(QStringLiteral("radeMapWorld"));
  worldButton_->setFont(uiFont(13));
  worldButton_->setFocusPolicy(Qt::NoFocus);
  worldButton_->setToolTip(QStringLiteral("Show the whole world again. This does not key."));
  connect(worldButton_, &QPushButton::clicked, this, &StationMap::showWorld);
  loadOutline();
  if (!qEnvironmentVariableIsSet("STD_SELFTEST")) {
    const QByteArray saved = QSettings().value(geometryKey()).toByteArray();
    if (!saved.isEmpty())
      restoreGeometry(saved);
  }
  showWorld();
}

void StationMap::loadOutline() {
  QFile file(QStringLiteral(":/std/worldmap.txt"));
  if (!file.open(QIODevice::ReadOnly))
    return;
  while (!file.atEnd()) {
    const QByteArray line = file.readLine().trimmed();
    if (line.size() < 3 || line.at(0) == '#')
      continue;
    Shape shape;
    shape.kind = line.at(0);
    const QList<QByteArray> parts = line.mid(2).split(' ');
    shape.points.reserve(parts.size());
    for (const QByteArray& part : parts) {
      const int comma = part.indexOf(',');
      if (comma > 0)
        shape.points << QPointF(part.left(comma).toDouble(), part.mid(comma + 1).toDouble());
    }
    if (shape.points.size() < 2)
      continue;
    shape.box = shape.points.boundingRect();
    shapes_ << shape;
  }
}

double StationMap::distanceKm(QPointF from, QPointF to) {
  const double lat1 = from.y() * kRad;
  const double lat2 = to.y() * kRad;
  const double a = std::pow(std::sin((lat2 - lat1) / 2.0), 2) +
                   std::cos(lat1) * std::cos(lat2) * std::pow(std::sin((to.x() - from.x()) * kRad / 2.0), 2);
  return 2.0 * 6371.0 * std::asin(std::sqrt(std::clamp(a, 0.0, 1.0)));
}

double StationMap::bearing(QPointF from, QPointF to) {
  const double lat1 = from.y() * kRad;
  const double lat2 = to.y() * kRad;
  const double dLon = (to.x() - from.x()) * kRad;
  const double deg = std::atan2(std::sin(dLon) * std::cos(lat2),
                                std::cos(lat1) * std::sin(lat2) - std::sin(lat1) * std::cos(lat2) * std::cos(dLon)) /
                     kRad;
  return std::fmod(deg + 360.0, 360.0);
}

QVector<QPolygonF> StationMap::path(QPointF from, QPointF to) {
  const double angle = distanceKm(from, to) / 6371.0;
  const double sinAngle = std::sin(angle);
  if (std::abs(sinAngle) < 1e-6)
    return {QPolygonF{from, to}};
  QVector<QPolygonF> pieces{QPolygonF{from}};
  constexpr int kSteps = 96;
  QPointF last = from;
  for (int i = 1; i <= kSteps; ++i) {
    const double f = double(i) / kSteps;
    const double a = std::sin((1.0 - f) * angle) / sinAngle;
    const double b = std::sin(f * angle) / sinAngle;
    const double x = a * std::cos(from.y() * kRad) * std::cos(from.x() * kRad) +
                     b * std::cos(to.y() * kRad) * std::cos(to.x() * kRad);
    const double y = a * std::cos(from.y() * kRad) * std::sin(from.x() * kRad) +
                     b * std::cos(to.y() * kRad) * std::sin(to.x() * kRad);
    const double z = a * std::sin(from.y() * kRad) + b * std::sin(to.y() * kRad);
    const QPointF next(std::atan2(y, x) / kRad, std::atan2(z, std::sqrt(x * x + y * y)) / kRad);
    if (std::abs(next.x() - last.x()) > 180.0) {
      // Over the date line: run out one edge and come in at the other.
      const double edge = last.x() > 0.0 ? 180.0 : -180.0;
      const double span = next.x() + 2.0 * edge - last.x();
      const double part = std::abs(span) > 1e-9 ? (edge - last.x()) / span : 0.0;
      const double lat = last.y() + (next.y() - last.y()) * part;
      pieces.last() << QPointF(edge, lat);
      pieces << QPolygonF{QPointF(-edge, lat)};
    }
    pieces.last() << next;
    last = next;
  }
  return pieces;
}

void StationMap::setHome(const QString& grid) {
  if (grid == homeGrid_)
    return;
  homeGrid_ = grid;
  double lat = 0.0;
  double lon = 0.0;
  homeKnown_ = WxFeed::gridToLatLon(grid, &lat, &lon);
  home_ = QPointF(lon, lat);
  update();
}

void StationMap::setDots(const QVector<Dot>& dots, const QString& selectedSid) {
  placed_.clear();
  unplaced_ = 0;
  for (const Dot& dot : dots) {
    double lat = 0.0;
    double lon = 0.0;
    if (WxFeed::gridToLatLon(dot.grid, &lat, &lon))
      placed_ << Placed{dot, QPointF(lon, lat)};
    else
      ++unplaced_;
  }
  // Drawn last is on top: the ones receiving, then the ones on the air.
  std::stable_sort(placed_.begin(), placed_.end(), [](const Placed& a, const Placed& b) {
    auto rank = [](const Dot& d) { return d.transmitting ? 2 : d.receiving ? 1 : 0; };
    return rank(a.dot) < rank(b.dot);
  });
  selected_ = selectedSid;
  update();
}

QString StationMap::infoText() const {
  for (const Placed& p : placed_) {
    if (selected_.isEmpty() || p.dot.sid != selected_)
      continue;
    QStringList parts{p.dot.call, p.dot.grid};
    if (homeKnown_) {
      const bool miles = QSettings().value(QStringLiteral("dx/distMiles"), true).toBool();
      const double km = distanceKm(home_, p.at);
      parts << QStringLiteral("%1 %2").arg(QLocale(QLocale::English).toString(int(std::lround(miles ? km / 1.609344 : km))),
                                           miles ? QStringLiteral("mi") : QStringLiteral("km"));
      parts << QStringLiteral("%1°").arg(int(std::lround(bearing(home_, p.at))) % 360);
    }
    if (!p.dot.detail.isEmpty())
      parts << p.dot.detail;
    return parts.join(QStringLiteral("   "));
  }
  QString text = QStringLiteral("%1 on the map").arg(placed_.size());
  if (unplaced_ > 0)
    text += QStringLiteral(", %1 without a usable grid").arg(unplaced_);
  return text + (homeKnown_ ? QStringLiteral(". Click one for the path.")
                            : QStringLiteral(". Set your locator in Options, User for distance and heading."));
}

int StationMap::mapHeight() const {
  return std::max(1, height() - kInfoHeight);
}

double StationMap::worldScale() const {
  return std::min(width() / 360.0, mapHeight() / (kNorth - kSouth));
}

void StationMap::showWorld() {
  world_ = true;
  centre_ = QPointF(0.0, (kNorth + kSouth) / 2.0);
  scale_ = worldScale();
  update();
}

void StationMap::clampView() {
  scale_ = std::clamp(scale_, worldScale(), std::max(kMaxScale, worldScale()));
  const double halfLon = width() / scale_ / 2.0;
  const double halfLat = mapHeight() / scale_ / 2.0;
  centre_.setX(halfLon >= 180.0 ? 0.0 : std::clamp(centre_.x(), -180.0 + halfLon, 180.0 - halfLon));
  centre_.setY(halfLat * 2.0 >= kNorth - kSouth
                   ? (kNorth + kSouth) / 2.0
                   : std::clamp(centre_.y(), kSouth + halfLat, kNorth - halfLat));
}

QPointF StationMap::toScreen(QPointF p) const {
  return QPointF(width() / 2.0 + (p.x() - centre_.x()) * scale_, mapHeight() / 2.0 - (p.y() - centre_.y()) * scale_);
}

QPointF StationMap::toWorld(QPointF p) const {
  return QPointF(centre_.x() + (p.x() - width() / 2.0) / scale_, centre_.y() - (p.y() - mapHeight() / 2.0) / scale_);
}

QRectF StationMap::dotRect(const QString& sid) const {
  for (const Placed& p : placed_)
    if (p.dot.sid == sid) {
      const QPointF at = toScreen(p.at);
      return QRectF(at.x() - kDot, at.y() - kDot, 2 * kDot, 2 * kDot);
    }
  return QRectF();
}

void StationMap::drawOutline() {
  const double dpr = devicePixelRatioF();
  outline_ = QPixmap(QSize(width(), mapHeight()) * dpr);
  outline_.setDevicePixelRatio(dpr);
  outline_.fill(QColor(QStringLiteral("#0b1822")));
  outlineCentre_ = centre_;
  outlineScale_ = scale_;
  QPainter painter(&outline_);
  painter.setRenderHint(QPainter::Antialiasing);
  const QRectF view = QRectF(toWorld(QPointF(0, mapHeight())), toWorld(QPointF(width(), 0))).normalized();
  const QColor water(QStringLiteral("#0b1822"));
  for (const Shape& shape : shapes_) {
    // A straight border has a box with no width, which intersects() refuses.
    if (shape.box.right() < view.left() || shape.box.left() > view.right() || shape.box.bottom() < view.top() ||
        shape.box.top() > view.bottom())
      continue;
    QPolygonF drawn;
    drawn.reserve(shape.points.size());
    for (const QPointF& p : shape.points)
      drawn << toScreen(p);
    if (shape.kind == 'B') {
      painter.setPen(QPen(QColor(QStringLiteral("#46627a")), 0.7));
      painter.drawPolyline(drawn);
    } else {
      painter.setPen(QPen(QColor(QStringLiteral("#4d7391")), 0.8));
      painter.setBrush(shape.kind == 'W' ? water : QColor(QStringLiteral("#22374a")));
      painter.drawPolygon(drawn);
    }
  }
}

void StationMap::paintEvent(QPaintEvent*) {
  QPainter painter(this);
  painter.fillRect(rect(), QColor(QStringLiteral("#0b1822")));
  painter.setClipRect(0, 0, width(), mapHeight());
  const QSize want = QSize(width(), mapHeight()) * devicePixelRatioF();
  const bool sameSize = outline_.size() == want && outlineScale_ == scale_;
  // While dragging, the drawn outline slides; it is redrawn at the end.
  if (!sameSize || (outlineCentre_ != centre_ && !dragging_))
    drawOutline();
  painter.drawPixmap(QPointF((outlineCentre_.x() - centre_.x()) * scale_, (centre_.y() - outlineCentre_.y()) * scale_),
                     outline_);
  painter.setRenderHint(QPainter::Antialiasing);

  const Placed* chosen = nullptr;
  for (const Placed& p : placed_)
    if (!selected_.isEmpty() && p.dot.sid == selected_)
      chosen = &p;
  if (homeKnown_) {
    if (chosen) {
      painter.setPen(QPen(QColor(QStringLiteral("#ffd54a")), 1.6));
      for (const QPolygonF& piece : path(home_, chosen->at)) {
        QPolygonF drawn;
        for (const QPointF& p : piece)
          drawn << toScreen(p);
        painter.drawPolyline(drawn);
      }
    }
    const QPointF at = toScreen(home_);
    painter.setPen(QPen(QColor(QStringLiteral("#ffffff")), 1.6));
    painter.setBrush(Qt::NoBrush);
    painter.drawEllipse(at, 6, 6);
    painter.drawLine(at - QPointF(9, 0), at + QPointF(9, 0));
    painter.drawLine(at - QPointF(0, 9), at + QPointF(0, 9));
  }
  for (const Placed& p : placed_) {
    painter.setPen(QPen(QColor(QStringLiteral("#0b1822")), 1));
    painter.setBrush(p.dot.transmitting ? QColor(QStringLiteral("#ff4d5e"))
                     : p.dot.receiving  ? QColor(QStringLiteral("#3ddc84"))
                                        : QColor(QStringLiteral("#58b4ff")));
    painter.drawEllipse(toScreen(p.at), kDot, kDot);
  }
  if (chosen) {
    painter.setPen(QPen(QColor(QStringLiteral("#ffd54a")), 2));
    painter.setBrush(Qt::NoBrush);
    painter.drawEllipse(toScreen(chosen->at), kDot + 4, kDot + 4);
  }

  // Calls, the chosen one first, then the ones on the air. A call with no
  // room is left out until the map is zoomed.
  QVector<QRectF> taken;
  auto label = [&](const Placed& p, bool always) {
    const QFont font = uiFont(12, p.dot.transmitting || always);
    const QFontMetrics metrics(font);
    const QPointF at = toScreen(p.at);
    QRectF box(at.x() + kDot + 5, at.y() - metrics.height() / 2.0, metrics.horizontalAdvance(p.dot.call),
               metrics.height());
    if (box.right() > width() - 2)
      box.moveRight(at.x() - kDot - 5);
    if (!always && std::any_of(taken.cbegin(), taken.cend(), [&](const QRectF& r) { return r.intersects(box); }))
      return;
    taken << box;
    painter.setFont(font);
    painter.setPen(QColor(QStringLiteral("#0b1822")));
    painter.drawText(box.translated(1, 1), Qt::AlignLeft | Qt::AlignVCenter | Qt::TextDontClip, p.dot.call);
    painter.setPen(always ? QColor(QStringLiteral("#ffd54a")) : QColor(QStringLiteral("#e8eef4")));
    painter.drawText(box, Qt::AlignLeft | Qt::AlignVCenter | Qt::TextDontClip, p.dot.call);
  };
  if (chosen)
    label(*chosen, true);
  for (auto it = placed_.crbegin(); it != placed_.crend(); ++it)
    if (&*it != chosen)
      label(*it, false);

  painter.setClipping(false);
  painter.fillRect(0, mapHeight(), width(), kInfoHeight, QColor(QStringLiteral("#162230")));
  painter.setFont(uiFont(13));
  painter.setPen(QColor(QStringLiteral("#e8eef4")));
  const QRect line(10, mapHeight(), worldButton_->x() - 20, kInfoHeight);
  painter.drawText(line, Qt::AlignLeft | Qt::AlignVCenter,
                   painter.fontMetrics().elidedText(infoText(), Qt::ElideRight, line.width()));
}

void StationMap::resizeEvent(QResizeEvent* event) {
  QWidget::resizeEvent(event);
  const QSize size(std::max(72, worldButton_->sizeHint().width()), kInfoHeight - 4);
  worldButton_->setGeometry(width() - size.width() - 4, height() - size.height() - 2, size.width(), size.height());
  if (world_)
    showWorld();
  else
    clampView();
}

void StationMap::wheelEvent(QWheelEvent* event) {
  event->accept();
  if (event->angleDelta().y() == 0 || event->position().y() > mapHeight())
    return;
  const QPointF under = toWorld(event->position());
  scale_ *= std::pow(1.25, event->angleDelta().y() / 120.0);
  scale_ = std::clamp(scale_, worldScale(), std::max(kMaxScale, worldScale()));
  // The place under the pointer stays there.
  centre_ += under - toWorld(event->position());
  clampView();
  world_ = scale_ <= worldScale() * 1.001;
  update();
}

void StationMap::mousePressEvent(QMouseEvent* event) {
  if (event->button() != Qt::LeftButton || event->position().y() > mapHeight())
    return;
  pressed_ = true;
  dragging_ = false;
  pressAt_ = event->position().toPoint();
  pressCentre_ = centre_;
}

void StationMap::mouseMoveEvent(QMouseEvent* event) {
  if (!pressed_)
    return;
  const QPoint moved = event->position().toPoint() - pressAt_;
  if (!dragging_ && moved.manhattanLength() < QApplication::startDragDistance())
    return;
  dragging_ = true;
  centre_ = pressCentre_ + QPointF(-moved.x() / scale_, moved.y() / scale_);
  clampView();
  update();
}

void StationMap::mouseReleaseEvent(QMouseEvent* event) {
  if (event->button() != Qt::LeftButton || !pressed_)
    return;
  pressed_ = false;
  if (dragging_) {
    dragging_ = false;
    update();
    return;
  }
  // Stations that share a spot take turns, the top one first.
  QStringList under;
  for (auto it = placed_.crbegin(); it != placed_.crend(); ++it) {
    const QPointF off = toScreen(it->at) - event->position();
    if (std::hypot(off.x(), off.y()) <= kReach)
      under << it->dot.sid;
  }
  if (!under.isEmpty())
    emit stationClicked(under.at((under.indexOf(selected_) + 1) % under.size()));
}

void StationMap::hideEvent(QHideEvent* event) {
  pressed_ = false;
  dragging_ = false;
  if (!event->spontaneous() && !qEnvironmentVariableIsSet("STD_SELFTEST"))
    QSettings().setValue(geometryKey(), saveGeometry());
  QWidget::hideEvent(event);
}

void StationMap::closeEvent(QCloseEvent* event) {
  QWidget::closeEvent(event);
  emit closed();
}
