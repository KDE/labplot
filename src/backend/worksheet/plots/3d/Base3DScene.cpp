#include "Base3DScene.h"
#include "Base3DScenePrivate.h"
#include "backend/lib/commandtemplates.h"

#include <QGraphicsProxyWidget>
#include <QtGraphsWidgets/Q3DBarsWidgetItem>
#include <QtGraphsWidgets/Q3DScatterWidgetItem>
#include <QtGraphsWidgets/Q3DSurfaceWidgetItem>

Base3DScene::Base3DScene(const QString& name, Base3DScenePrivate* dd, Base3DScene::Type baseType, AspectType type)
	: WorksheetElementContainer(name, dd, type) {
	Q_D(Base3DScene);
	d->type = baseType;
}

// ##############################################################################
// ##########################  getter methods  ##################################
// ##############################################################################

BASIC_SHARED_D_READER_IMPL(Base3DScene, Base3DScene::Theme, theme, theme)
BASIC_SHARED_D_READER_IMPL(Base3DScene, Base3DScene::ShadowQuality, shadowQuality, shadowQuality)
BASIC_SHARED_D_READER_IMPL(Base3DScene, int, xRotation, xRotation)
BASIC_SHARED_D_READER_IMPL(Base3DScene, int, yRotation, yRotation)
BASIC_SHARED_D_READER_IMPL(Base3DScene, int, zoomLevel, zoomLevel)
BASIC_SHARED_D_READER_IMPL(Base3DScene, Base3DScene::Type, type, type)
BASIC_SHARED_D_READER_IMPL(Base3DScene, bool, orthoProjection, orthoProjection)

// ##############################################################################
// #################  setter methods and undo commands ##########################
// ##############################################################################

STD_SETTER_CMD_IMPL_F_S(Base3DScene, SetShadowQuality, Base3DScene::ShadowQuality, shadowQuality, updateShadowQuality)
void Base3DScene::setShadowQuality(Base3DScene::ShadowQuality shadowQuality) {
	Q_D(Base3DScene);
	if (shadowQuality != d->shadowQuality)
		exec(new Base3DSceneSetShadowQualityCmd(d, shadowQuality, ki18n("%1: shadow quality changed")));
}

STD_SETTER_CMD_IMPL_F_S(Base3DScene, SetTheme, Base3DScene::Theme, theme, updateTheme)
void Base3DScene::setTheme(Base3DScene::Theme value) {
	Q_D(Base3DScene);
	if (value != d->theme)
		exec(new Base3DSceneSetThemeCmd(d, value, ki18n("%1: theme changed")));
}
STD_SETTER_CMD_IMPL_F_S(Base3DScene, SetXRotation, int, xRotation, updateXRotation)
void Base3DScene::setXRotation(int value) {
	Q_D(Base3DScene);
	if (value != d->xRotation)
		exec(new Base3DSceneSetXRotationCmd(d, value, ki18n("%1: X Rotation changed")));
}
STD_SETTER_CMD_IMPL_F_S(Base3DScene, SetYRotation, int, yRotation, updateYRotation)
void Base3DScene::setYRotation(int value) {
	Q_D(Base3DScene);
	if (value != d->yRotation)
		exec(new Base3DSceneSetYRotationCmd(d, value, ki18n("%1: Y Rotation changed")));
}
STD_SETTER_CMD_IMPL_F_S(Base3DScene, SetZoomLevel, int, zoomLevel, updateZoomLevel)
void Base3DScene::setZoomLevel(int value) {
	Q_D(Base3DScene);
	if (value != d->zoomLevel)
		exec(new Base3DSceneSetZoomLevelCmd(d, value, ki18n("%1: zoom changed")));
}

STD_SETTER_CMD_IMPL_F_S(Base3DScene, SetOrthoProjection, bool, orthoProjection, updateOrthoProjection)
void Base3DScene::setOrthoProjection(bool value) {
	Q_D(Base3DScene);
	if (value != d->orthoProjection)
		exec(new Base3DSceneSetOrthoProjectionCmd(d, value, ki18n("%1: projection changed")));
}

class Base3DSceneSetRectCmd : public QUndoCommand {
public:
	Base3DSceneSetRectCmd(Base3DScenePrivate* private_obj, const QRectF& rect)
		: m_private(private_obj)
		, m_rect(rect) {
		setText(i18n("%1: change geometry rect", m_private->name()));
	}

	void redo() override {
		// 		const double horizontalRatio = m_rect.width() / m_private->rect.width();
		// 		const double verticalRatio = m_rect.height() / m_private->rect.height();

		qSwap(m_private->rect, m_rect);

		// 		m_private->q->handleResize(horizontalRatio, verticalRatio, false);
		m_private->retransform();
		Q_EMIT m_private->q->rectChanged(m_private->rect);
	}

	void undo() override {
		redo();
	}

private:
	Base3DScenePrivate* m_private;
	QRectF m_rect;
};
void Base3DScene::setRect(const QRectF& rect) {
	Q_D(Base3DScene);
	if (rect != d->rect)
		exec(new Base3DSceneSetRectCmd(d, rect));
}
class Base3DSceneSetPrevRectCmd : public QUndoCommand {
public:
	Base3DSceneSetPrevRectCmd(Base3DScenePrivate* private_obj, const QRectF& rect)
		: m_private(private_obj)
		, m_rect(rect) {
		setText(i18n("%1: change geometry rect", m_private->name()));
	}

	void redo() override {
		if (m_initilized) {
			qSwap(m_private->rect, m_rect);
			m_private->retransform();
			Q_EMIT m_private->q->rectChanged(m_private->rect);
		} else {
			// this function is called for the first time,
			// nothing to do, we just need to remember what the previous rect was
			// which has happened already in the constructor.
			m_initilized = true;
		}
	}

	void undo() override {
		redo();
	}

private:
	Base3DScenePrivate* m_private;
	QRectF m_rect;
	bool m_initilized{false};
};

void Base3DScene::setPrevRect(const QRectF& prevRect) {
	Q_D(Base3DScene);
	exec(new Base3DSceneSetPrevRectCmd(d, prevRect));
}

void Base3DScene::handleResize(double horizontalRatio, double verticalRatio, bool pageResize) {
}
void Base3DScene::retransform() {
	Q_D(Base3DScene);
	d->retransform();
}
// #####################################################################
// ################### Private implementation ##########################
// #####################################################################
Base3DScenePrivate::Base3DScenePrivate(Base3DScene* owner)
	: WorksheetElementContainerPrivate(owner)
	, xRotation(90)
	, yRotation(0)
	, theme(Base3DScene::Qt)
	, shadowQuality(Base3DScene::Medium)
	, q(owner) {
}

void Base3DScenePrivate::recalcShapeAndBoundingRect() {
	// The shape is a rectangle matching the scene's rect
	prepareGeometryChange();
	m_shape = QPainterPath();
	m_shape.addRect(QRectF(-rect.width() / 2, -rect.height() / 2, rect.width(), rect.height()));
	m_boundingRectangle = m_shape.boundingRect();
}
void Base3DScenePrivate::retransform() {
	const bool suppress = suppressRetransform || q->isLoading();
	trackRetransformCalled(suppress);

	if (suppress)
		return;

	prepareGeometryChange();
	setPos(rect.x() + rect.width() / 2, rect.y() + rect.height() / 2);

	q->setRect(rect);

	WorksheetElementContainerPrivate::recalcShapeAndBoundingRect();

	q->WorksheetElementContainer::retransform();
}

void Base3DScenePrivate::updateTheme() {
	// QtGraphs API: setTheme() is called directly on the graph widget, not on activeTheme()
	// Cast theme enum from Base3DScene::Theme to QGraphsTheme::Theme
	auto graphsTheme = static_cast<QGraphsTheme::Theme>(theme);

	switch (type) {
	case Base3DScene::Type::Surface:
		q->m_surface->activeTheme()->setTheme(graphsTheme);
		break;
	case Base3DScene::Type::Scatter:
		q->m_scatter->activeTheme()->setTheme(graphsTheme);
		break;
	case Base3DScene::Type::Bar:
		q->m_bar->activeTheme()->setTheme(graphsTheme);
		break;
	default:
		break;
	}

	// Theme application overwrites series colors - restore custom colors
	q->restorePlotColors();

	Q_EMIT q->changed();
}

void Base3DScenePrivate::updateZoomLevel() {
	// QtGraphs widget API: camera properties are directly on the widget
	switch (type) {
	case Base3DScene::Type::Surface:
		q->m_surface->setCameraZoomLevel(zoomLevel);
		break;
	case Base3DScene::Type::Scatter:
		q->m_scatter->setCameraZoomLevel(zoomLevel);
		break;
	case Base3DScene::Type::Bar:
		q->m_bar->setCameraZoomLevel(zoomLevel);
		break;
	default:
		break;
	}
	Q_EMIT q->changed();
}

void Base3DScenePrivate::updateShadowQuality() {
	// QtGraphs API: enum is QtGraphs3D::ShadowQuality
	auto quality = static_cast<QtGraphs3D::ShadowQuality>(shadowQuality);
	switch (type) {
	case Base3DScene::Type::Surface:
		q->m_surface->setShadowQuality(quality);
		break;
	case Base3DScene::Type::Scatter:
		q->m_scatter->setShadowQuality(quality);
		break;
	case Base3DScene::Type::Bar:
		q->m_bar->setShadowQuality(quality);
		break;
	default:
		break;
	}
	Q_EMIT q->changed();
}
void Base3DScenePrivate::updateXRotation() {
	// QtGraphs widget API: camera properties are directly on the widget
	switch (type) {
	case Base3DScene::Type::Surface:
		q->m_surface->setCameraXRotation(xRotation);
		break;
	case Base3DScene::Type::Scatter:
		q->m_scatter->setCameraXRotation(xRotation);
		break;
	case Base3DScene::Type::Bar:
		q->m_bar->setCameraXRotation(xRotation);
		break;
	default:
		break;
	}
	if (proxyWidget)
		proxyWidget->update();
	Q_EMIT q->changed();
}
void Base3DScenePrivate::updateYRotation() {
	// QtGraphs widget API: camera properties are directly on the widget
	switch (type) {
	case Base3DScene::Type::Surface:
		q->m_surface->setCameraYRotation(yRotation);
		break;
	case Base3DScene::Type::Scatter:
		q->m_scatter->setCameraYRotation(yRotation);
		break;
	case Base3DScene::Type::Bar:
		q->m_bar->setCameraYRotation(yRotation);
		break;
	default:
		break;
	}
	if (proxyWidget)
		proxyWidget->update();
	Q_EMIT q->changed();
}

void Base3DScenePrivate::updateOrthoProjection() {
	switch (type) {
	case Base3DScene::Type::Surface:
		q->m_surface->setOrthoProjection(orthoProjection);
		break;
	case Base3DScene::Type::Scatter:
		q->m_scatter->setOrthoProjection(orthoProjection);
		break;
	case Base3DScene::Type::Bar:
		q->m_bar->setOrthoProjection(orthoProjection);
		break;
	default:
		break;
	}
	Q_EMIT q->orthoProjectionChanged(orthoProjection);
	Q_EMIT q->changed();
}
