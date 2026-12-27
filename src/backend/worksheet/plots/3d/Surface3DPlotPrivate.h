/***************************************************************************
	File                 : Surface3DPlotPrivate.h
	Project              : LabPlot
	Description          : 3D Surface Plot
	--------------------------------------------------------------------
	SPDX-FileCopyrightText: 2026 Alexander Semke <alexander.semke@web.de>
	SPDX-License-Identifier: GPL-2.0-or-later
***************************************************************************/

#ifndef SURFACE3DPLOTPRIVATE_H
#define SURFACE3DPLOTPRIVATE_H

#include "backend/worksheet/WorksheetElementPrivate.h"

class QSurface3DSeries;

class Surface3DPlotPrivate : public WorksheetElementPrivate {
public:
	explicit Surface3DPlotPrivate(Surface3DPlot*);

	Surface3DPlot::DrawMode drawMode{Surface3DPlot::DrawSurface};
	Surface3DPlot::DataSource dataSource{Surface3DPlot::DataSource_Matrix};
	Surface3DPlot::ColorType colorType{Surface3DPlot::SingleColor};
	bool flatShading{false};
	bool smooth{false};
	QColor color{Qt::blue};
	QString colorMap;

	const AbstractColumn* xColumn{nullptr};
	const AbstractColumn* yColumn{nullptr};
	const AbstractColumn* zColumn{nullptr};
	const Matrix* matrix{nullptr};

	QString xColumnPath;
	QString yColumnPath;
	QString zColumnPath;
	QString matrixPath;

	QSurface3DSeries* series{nullptr};

	Surface3DPlot* const q;

	// Update methods to apply properties to the series
	void updateDrawMode();
	void updateColor();
	void updateColorMap();
	void updateFlatShading();
	void updateSmooth();

	void retransform() override {
	}
	void recalcShapeAndBoundingRect() override {
	}
};

#endif // SURFACE3DPLOTPRIVATE_H
