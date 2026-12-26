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
