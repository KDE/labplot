/***************************************************************************
	File                 : Bar3DPlotPrivate.h
	Project              : LabPlot
	Description          : 3D Bar Plot
	--------------------------------------------------------------------
	SPDX-FileCopyrightText: 2026 Alexander Semke <alexander.semke@web.de>
	SPDX-License-Identifier: GPL-2.0-or-later
***************************************************************************/

#ifndef BAR3DPLOTPRIVATE_H
#define BAR3DPLOTPRIVATE_H

#include "backend/worksheet/WorksheetElementPrivate.h"

class QBar3DSeries;

class Bar3DPlotPrivate : public WorksheetElementPrivate {
public:
	explicit Bar3DPlotPrivate(Bar3DPlot*);

	QVector<const AbstractColumn*> dataColumns;
	QVector<QString> columnPaths; // Stored during load, used by Project::restorePointers
	QVector<QColor> colors; // One color per column
	QVector<QBar3DSeries*> seriesList; // One series per column

	Bar3DPlot* const q;

	void retransform() override {
	}
	void recalcShapeAndBoundingRect() override {
	}
};

#endif // BAR3DPLOTPRIVATE_H
