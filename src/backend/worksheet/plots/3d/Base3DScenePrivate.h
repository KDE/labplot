#ifndef BASE3DSCENEPRIVATE_H
#define BASE3DSCENEPRIVATE_H
#include "Base3DScene.h"

#include <backend/worksheet/WorksheetElementContainerPrivate.h>

class WorksheetElementContainerPrivate;
class QGraphicsProxyWidget;
class Base3DScenePrivate : public WorksheetElementContainerPrivate {
public:
	explicit Base3DScenePrivate(Base3DScene* owner);
	Base3DScene::Type type{Base3DScene::Scatter};
	int xRotation{90};
	int yRotation{0};
	Base3DScene::Theme theme{Base3DScene::Qt};
	// Camera zoom level (100-500): controls 3D camera zoom, NOT worksheet view scaling.
	// Higher values = camera zooms in (scene appears larger). Separate from worksheet zoom.
	int zoomLevel{150};
	Base3DScene::ShadowQuality shadowQuality{Base3DScene::Medium};
	double aspectRatio{1.0};
	double horizontalAspectRatio{1.0};
	bool orthoProjection{false};
	void retransform() override;
	void recalcShapeAndBoundingRect() override;

	Base3DScene* q{nullptr};
	QGraphicsProxyWidget* proxyWidget{nullptr};

	// trigger update
	void updateXRotation();
	void updateYRotation();
	void updateTheme();
	void updateZoomLevel();
	void updateShadowQuality();
	void updateOrthoProjection();
};

#endif // BASE3DSCENEPRIVATE_H
