// Copyright (C) 2026 Rick Langford (N8SDR)
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QPixmap>
#include <QPointF>
#include <QPolygonF>
#include <QRectF>
#include <QString>
#include <QVector>
#include <QWidget>

class QPushButton;

// The stations of the RADE list on a world map, in a window of its own. The
// outline is built in, so nothing is fetched. The home position is the
// locator in Options, User; this window only shows it. Clicking a station
// selects its row. Nothing here tunes, keys, or sends START.
class StationMap : public QWidget {
  Q_OBJECT

public:
  struct Dot {
    QString sid;
    QString call;
    QString grid;
    QString detail;  // dial and mode, for the line at the bottom
    bool transmitting = false;
    bool receiving = false;
  };

  explicit StationMap(QWidget* parent = nullptr);

  void setHome(const QString& grid);
  void setDots(const QVector<Dot>& dots, const QString& selectedSid);
  // Shows the whole world again.
  void showWorld();

  // The line at the bottom: the selected station, or how many are shown.
  QString infoText() const;
  int placedCount() const { return int(placed_.size()); }
  int outlineCount() const { return int(shapes_.size()); }
  // Where a station is drawn, or a null rectangle when it is not.
  QRectF dotRect(const QString& sid) const;

  // Great circle, lat and lon in degrees. x is lon and y is lat.
  static double distanceKm(QPointF from, QPointF to);
  static double bearing(QPointF from, QPointF to);
  // The path in one piece, or two when it crosses 180 degrees.
  static QVector<QPolygonF> path(QPointF from, QPointF to);

signals:
  void stationClicked(const QString& sid);
  void closed();

protected:
  void paintEvent(QPaintEvent* event) override;
  void resizeEvent(QResizeEvent* event) override;
  void wheelEvent(QWheelEvent* event) override;
  void mousePressEvent(QMouseEvent* event) override;
  void mouseMoveEvent(QMouseEvent* event) override;
  void mouseReleaseEvent(QMouseEvent* event) override;
  void closeEvent(QCloseEvent* event) override;
  void hideEvent(QHideEvent* event) override;

private:
  struct Shape {
    char kind = 'L';
    QPolygonF points;
    QRectF box;
  };
  struct Placed {
    Dot dot;
    QPointF at;
  };

  void loadOutline();
  void drawOutline();
  int mapHeight() const;
  double worldScale() const;
  void clampView();
  QPointF toScreen(QPointF lonLat) const;
  QPointF toWorld(QPointF screen) const;

  QVector<Shape> shapes_;
  QVector<Placed> placed_;
  int unplaced_ = 0;
  QString selected_;
  QString homeGrid_;
  QPointF home_;
  bool homeKnown_ = false;

  QPointF centre_{0.0, 13.0};
  double scale_ = 0.0;  // pixels per degree
  bool world_ = true;
  QPixmap outline_;
  QPointF outlineCentre_;
  double outlineScale_ = 0.0;

  QPoint pressAt_;
  QPointF pressCentre_;
  bool pressed_ = false;
  bool dragging_ = false;
  QPushButton* worldButton_ = nullptr;
};
