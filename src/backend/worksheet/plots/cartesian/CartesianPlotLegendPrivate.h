/*
	File                 : CartesianPlotLegendPrivate.h
	Project              : LabPlot
	Description          : Private members of CartesianPlotLegend
	--------------------------------------------------------------------
	SPDX-FileCopyrightText: 2013-2024 Alexander Semke <alexander.semke@web.de>

	SPDX-License-Identifier: GPL-2.0-or-later
*/

#ifndef CARTESIANPLOTLEGENDPRIVATE_H
#define CARTESIANPLOTLEGENDPRIVATE_H

#include "backend/worksheet/WorksheetElementPrivate.h"
#include <QFont>
#include <QLineF>
#include <QPointer>

class Background;
class CartesianPlotLegend;
class Line;
class Plot;

class CartesianPlotLegendPrivate : public WorksheetElementPrivate {
public:
	explicit CartesianPlotLegendPrivate(CartesianPlotLegend* owner);

	CartesianPlotLegend* const q;

	void retransform() override;
	void updatePosition();
	void titleHovered();

	// QGraphicsItem's virtual functions
	void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) override;
	virtual QPainterPath shape() const override;
	virtual void recalcShapeAndBoundingRect() override;
	void mousePressEvent(QGraphicsSceneMouseEvent*) override;
	void mouseMoveEvent(QGraphicsSceneMouseEvent*) override;
	void mouseReleaseEvent(QGraphicsSceneMouseEvent*) override;

	QFont labelFont;
	bool usePlotColor{true};
	QColor labelColor;
	bool labelColumnMajor{true};
	qreal lineSymbolWidth{Worksheet::convertToSceneUnits(1, Worksheet::Unit::Centimeter)}; // the width of line+symbol
	QList<double> maxColumnTextWidths; // the maximal width of the text within each column
	int columnCount{0}; // the actual number of columns, can be smaller than the specified layoutColumnCount
	int rowCount{0}; // the number of rows in the legend, depends on the number of curves and on columnCount

	const CartesianPlot* plot{nullptr};

	TextLabel* title{nullptr};
	Background* background{nullptr};

	// Border
	Line* borderLine{nullptr};
	qreal borderCornerRadius{0.0};

	// Layout
	qreal layoutTopMargin{Worksheet::convertToSceneUnits(0.2, Worksheet::Unit::Centimeter)};
	qreal layoutBottomMargin{Worksheet::convertToSceneUnits(0.2, Worksheet::Unit::Centimeter)};
	qreal layoutLeftMargin{Worksheet::convertToSceneUnits(0.2, Worksheet::Unit::Centimeter)};
	qreal layoutRightMargin{Worksheet::convertToSceneUnits(0.2, Worksheet::Unit::Centimeter)};
	qreal layoutVerticalSpacing{Worksheet::convertToSceneUnits(0.1, Worksheet::Unit::Centimeter)};
	qreal layoutHorizontalSpacing{Worksheet::convertToSceneUnits(0.1, Worksheet::Unit::Centimeter)};
	int layoutColumnCount{1};

private:
	QList<Plot*> m_plots; // list containing all visible plots/curves
	QStringList m_names;
	QList<Plot*> m_itemPlots; // the corresponding plot for every legend item, plots with multiple datasets have multiple items
	QPointer<Plot> m_hoveredPlot; // plot whose legend item is currently hovered
	QPointer<Plot> m_pressedPlot; // plot whose legend item was pressed, reset when the item or the legend is moved
	QPointer<Plot> m_draggedPlot; // plot whose legend item is currently being dragged to another position in the legend
	QLineF m_dropLine; // marks the position where the dragged item will be inserted, null if it cannot be dropped

	bool translatePainter(QPainter*, int& row, int& col, int height);
	QRectF itemRect(int index) const;
	Plot* plotAt(QPointF) const;
	int dropIndexAt(QPointF, QLineF* dropLine = nullptr) const;
	void dropDraggedPlot(QPointF);
	void setHoveredPlot(Plot*);
	void updateHover(QPointF);
	void select(QGraphicsItem*);
	void hoverEnterEvent(QGraphicsSceneHoverEvent*) override;
	void hoverMoveEvent(QGraphicsSceneHoverEvent*) override;
	void hoverLeaveEvent(QGraphicsSceneHoverEvent*) override;
	void drawPlotName(QPainter*, const Plot*, const QString& fallbackName, int x, int h, const QColor& defaultColor);
};

#endif
