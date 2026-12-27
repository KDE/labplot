/***************************************************************************
	File                 : Scatter3DPlotPrivate.h
	Project              : LabPlot
	Description          : 3D Scatter Plot
	--------------------------------------------------------------------
	SPDX-FileCopyrightText: 2026 Alexander Semke <alexander.semke@web.de>
	SPDX-License-Identifier: GPL-2.0-or-later
***************************************************************************/

#ifndef SCATTER3DPLOTPRIVATE_H
#define SCATTER3DPLOTPRIVATE_H

#include "backend/worksheet/WorksheetElementPrivate.h"

class QScatter3DSeries;

class Scatter3DPlotPrivate : public WorksheetElementPrivate {
public:
	explicit Scatter3DPlotPrivate(Scatter3DPlot*);

	Scatter3DPlot::PointStyle pointStyle{Scatter3DPlot::Sphere};
	float itemSize{0.1f};
	float opacity{1.0f};
	QColor color{Qt::blue};

	const AbstractColumn* xColumn{nullptr};
	const AbstractColumn* yColumn{nullptr};
	const AbstractColumn* zColumn{nullptr};

	QString xColumnPath;
	QString yColumnPath;
	QString zColumnPath;

	QScatter3DSeries* series{nullptr};

	Scatter3DPlot* const q;

	void retransform() override {
	}
	void recalcShapeAndBoundingRect() override {
	}

	void updatePointStyle();
	void updateItemSize();
	void updateOpacity();
	void updateColor();
};

#endif // SCATTER3DPLOTPRIVATE_H
