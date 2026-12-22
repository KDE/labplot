#ifndef BASE3DPLOTPRIVATE_H
#define BASE3DPLOTPRIVATE_H
#include "Base3DPlot.h"

#include <backend/worksheet/WorksheetElementContainerPrivate.h>

class WorksheetElementContainerPrivate;
class QGraphicsProxyWidget;
class Base3DPlotPrivate : public WorksheetElementContainerPrivate {
public:
	explicit Base3DPlotPrivate(Base3DPlot* owner);
	Base3DPlot::Type type{Base3DPlot::Scatter};
	int xRotation{90};
	int yRotation{0};
	Base3DPlot::Theme theme{Base3DPlot::Qt};
	int zoomLevel{100};
	Base3DPlot::ShadowQuality shadowQuality{Base3DPlot::Medium};
	void retransform() override;
	void recalcShapeAndBoundingRect() override;

	Base3DPlot* q{nullptr};
	QGraphicsProxyWidget* proxyWidget{nullptr};

	// trigger update
	void updateXRotation();
	void updateYRotation();
	void updateTheme();
	void updateZoomLevel();
	void updateShadowQuality();
};

#endif // BASE3DPLOTPRIVATE_H
