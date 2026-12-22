#ifndef BASE3DPLOTPRIVATE_H
#define BASE3DPLOTPRIVATE_H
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
	int zoomLevel{100};
	Base3DScene::ShadowQuality shadowQuality{Base3DScene::Medium};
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
};

#endif // BASE3DPLOTPRIVATE_H
