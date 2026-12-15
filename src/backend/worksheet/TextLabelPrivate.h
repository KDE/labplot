/*
	File                 : TextLabelPrivate.h
	Project              : LabPlot
	Description          : Private members of TextLabel
	--------------------------------------------------------------------
	SPDX-FileCopyrightText: 2012-2025 Alexander Semke <alexander.semke@web.de>
	SPDX-FileCopyrightText: 2019-2022 Stefan Gerlach <stefan.gerlach@uni.kn>
	SPDX-License-Identifier: GPL-2.0-or-later
*/

#ifndef TEXTLABELPRIVATE_H
#define TEXTLABELPRIVATE_H

#include "src/backend/worksheet/TextLabel.h"
#include "src/backend/worksheet/WorksheetElementPrivate.h"
#include "tools/TeXRenderer.h"
#include <QFutureWatcher>
#include <QScreen>

#include <gsl/gsl_const_cgs.h>

class ScaledTextItem;
class TextLabel;

class TextLabelPrivate : public WorksheetElementPrivate {
public:
	explicit TextLabelPrivate(TextLabel*);

	double zoomFactor{-1.0};
	int teXImageResolution{static_cast<int>(QApplication::primaryScreen()->physicalDotsPerInchX())};
	double teXImageScaleFactor{
		Worksheet::convertToSceneUnits(GSL_CONST_CGS_INCH / QApplication::primaryScreen()->physicalDotsPerInchX(), Worksheet::Unit::Centimeter)};

	TextLabel::TextWrapper textWrapper; // contains text and mode (HTML, TeX, Markdown)
	QFont teXFont{QStringLiteral("Computer Modern"), 12}; // font for TeX mode, reasonable default font and size
	QColor fontColor{Qt::black}; // used only by the theme for unformatted text. The text font is in the HTML and so this variable is never set
	QColor backgroundColor{1, 1, 1, 0}; // white transparent
	struct TeXRenderOutput {
		QByteArray pdfData;
		TeXRenderer::Result result;
		quint64 generation{0};
	};

	QImage teXImage;
	QByteArray teXPdfData;
	QFutureWatcher<TeXRenderOutput> teXImageFutureWatcher;
	TeXRenderer::Result teXRenderResult;
	quint64 teXRenderGeneration{0};

	TextLabel::BorderShape borderShape{TextLabel::BorderShape::NoBorder};
	Line* borderLine{nullptr};

	void retransform() override;
	void updateBoundingRect();
	void setZoomFactor(double);
	virtual void recalcShapeAndBoundingRect() override;
	void updatePosition();
	void updateText();
	void updateTeXImage();
	void updateBackground();
	void updateBorder();
	QRectF size() const;
	QPointF findNearestGluePoint(QPointF scenePoint);
	TextLabel::GluePoint gluePointAt(int index);

	ScaledTextItem* m_textItem{nullptr};

	QRectF boundingRectangleText; // bounding rectangle of the text, doesn't include the border shape
	QPainterPath borderShapePath;
	QPainterPath labelShape;

	// reimplemented from QGraphicsItem
	QPainterPath shape() const override;
	void paint(QPainter*, const QStyleOptionGraphicsItem*, QWidget* = nullptr) override;
	TextLabel* const q{nullptr};

	// used in the InfoElement (Marker) to attach the line to the label
	QVector<TextLabel::GluePoint> m_gluePoints;
};

#endif
