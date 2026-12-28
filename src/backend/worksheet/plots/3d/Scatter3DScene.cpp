/***************************************************************************
	File                 : Scatter3DScene.cpp
	Project              : LabPlot
	Description          : 3D Scatter Scene
	--------------------------------------------------------------------
	SPDX-FileCopyrightText: 2026 Alexander Semke <alexander.semke@web.de>
	SPDX-License-Identifier: GPL-2.0-or-later
***************************************************************************/

#include "Scatter3DScene.h"
#include "Axis3D.h"
#include "Scatter3DPlot.h"
#include "backend/lib/XmlStreamReader.h"
#include "backend/lib/commandtemplates.h"
#include "backend/lib/trace.h"
#include "backend/worksheet/plots/3d/Scatter3DScenePrivate.h"

#include <QGraphicsProxyWidget>
#include <QMenu>
#include <QtGraphsWidgets/Q3DScatterWidgetItem>

#include <KLocalizedString>

Scatter3DScene::Scatter3DScene(const QString& name, bool loading)
	: Base3DScene(name, new Scatter3DScenePrivate(this), Base3DScene::Scatter, AspectType::Scatter3DScene) {
	m_scatter = new Q3DScatterWidgetItem();

	// Create QQuickWidget and set it on the WidgetItem
	auto* quickWidget = new QQuickWidget();
	m_scatter->setWidget(quickWidget);

	// Apply initial rotation and zoom values to the widget
	Q_D(Scatter3DScene);
	m_scatter->setCameraXRotation(d->xRotation);
	m_scatter->setCameraYRotation(d->yRotation);
	m_scatter->setCameraZoomLevel(d->zoomLevel);
	m_scatter->setAspectRatio(d->aspectRatio);
	m_scatter->setHorizontalAspectRatio(d->horizontalAspectRatio);
	m_scatter->setOrthoProjection(d->orthoProjection);

	// Listen for child Plot additions
	connect(this, &AbstractAspect::childAspectAdded, this, &Scatter3DScene::handleChildAdded);
	connect(this, &AbstractAspect::childAspectAboutToBeRemoved, this, &Scatter3DScene::handleChildRemoved);

	// Only create default axes when NOT loading from file
	if (!loading) {
		Axis3D* xAxis = new Axis3D(QStringLiteral("x-axis"), Axis3D::X);
		Axis3D* yAxis = new Axis3D(QStringLiteral("y-axis"), Axis3D::Y);
		Axis3D* zAxis = new Axis3D(QStringLiteral("z-axis"), Axis3D::Z);
		addChild(xAxis);
		addChild(yAxis);
		addChild(zAxis);
	}
}

void Scatter3DScene::finalizeAdd() {
	WorksheetElement::finalizeAdd();
	// Connect axes for newly created scenes (not loaded from file)
	finalizeLoad();
}

Scatter3DScene::~Scatter3DScene() {
}

void Scatter3DScene::init(bool transform) {
	Q_D(Scatter3DScene);

	// Create proxy widget and set as child of this graphics item (only if not already created)
	if (m_scatter && m_scatter->widget() && !d->proxyWidget) {
		auto* widget = m_scatter->widget();
		d->proxyWidget = new QGraphicsProxyWidget();
		d->proxyWidget->setParentItem(static_cast<QGraphicsItem*>(d));
		d->proxyWidget->setWidget(widget);

		// Size from rect - only initialize if rect has valid size
		QRectF rect = d->rect;
		if (rect.width() > 0 && rect.height() > 0) {
			d->proxyWidget->setGeometry(QRectF(-rect.width() / 2, -rect.height() / 2, rect.width(), rect.height()));
			widget->resize(rect.width(), rect.height());
			widget->show();
		}
	} else if (d->proxyWidget) {
		// Proxy already exists, just update its size
		QRectF rect = d->rect;
		if (rect.width() > 0 && rect.height() > 0) {
			d->proxyWidget->setGeometry(QRectF(-rect.width() / 2, -rect.height() / 2, rect.width(), rect.height()));
			if (auto* widget = m_scatter->widget()) {
				widget->resize(rect.width(), rect.height());
				widget->updateGeometry();
				widget->update();
			}
		}
	}

	if (transform)
		retransform();
}

void Scatter3DScene::retransform() {
	Q_D(Scatter3DScene);
	d->retransform();
}

void Scatter3DScene::finalizeLoad() {
	Q_D(Scatter3DScene);

	// Connect axes to the 3D widget after load
	// Qt Graphs uses Y as vertical axis, but we want Z vertical (scientific convention)
	// So we swap Y and Z assignments
	for (auto* child : children<Axis3D>()) {
		if (child->type() == Axis3D::X) {
			if (auto* valueAxis = child->valueAxis())
				m_scatter->setAxisX(valueAxis);
		} else if (child->type() == Axis3D::Y) {
			if (auto* valueAxis = child->valueAxis())
				m_scatter->setAxisZ(valueAxis); // Y data → Z axis (depth)
		} else if (child->type() == Axis3D::Z) {
			if (auto* valueAxis = child->valueAxis())
				m_scatter->setAxisY(valueAxis); // Z data → Y axis (vertical)
		}

		// Apply loaded axis properties
		child->applyProperties();
	}

	// Add all plot series to the scene now that they have loaded their properties
	for (auto* plot : children<Scatter3DPlot>()) {
		QScatter3DSeries* series = plot->series();
		if (!m_scatter->seriesList().contains(series)) {
			m_scatter->addSeries(series);
			series->setVisible(plot->isVisible());
		}
	}

	// Initialize the widget after load
	init();

	// Apply loaded properties to the widget
	d->updateXRotation();
	d->updateYRotation();
	d->updateZoomLevel();
	// NOTE: Don't call updateTheme() here - it would override plot colors loaded from the project.
	// Theme colors are only defaults for new plots. Loaded plots keep their saved colors.
	d->updateShadowQuality();

	// Apply axis ranges after series are added
	auto axes = children<Axis3D>();
	for (auto* axis : axes) {
		if (!axis->autoRange()) {
			if (axis->type() == Axis3D::X) {
				m_scatter->axisX()->setAutoAdjustRange(false);
				m_scatter->axisX()->setRange(axis->minRange(), axis->maxRange());
			} else if (axis->type() == Axis3D::Y) {
				m_scatter->axisZ()->setAutoAdjustRange(false);
				m_scatter->axisZ()->setRange(axis->minRange(), axis->maxRange());
			} else if (axis->type() == Axis3D::Z) {
				m_scatter->axisY()->setAutoAdjustRange(false);
				m_scatter->axisY()->setRange(axis->minRange(), axis->maxRange());
			}
		}
	}
}

// ##############################################################################
// ##########################  getter methods  ##################################
// ##############################################################################
BASIC_SHARED_D_READER_IMPL(Scatter3DScene, const AbstractColumn*, xColumn, xColumn)
BASIC_SHARED_D_READER_IMPL(Scatter3DScene, const AbstractColumn*, yColumn, yColumn)
BASIC_SHARED_D_READER_IMPL(Scatter3DScene, const AbstractColumn*, zColumn, zColumn)
BASIC_SHARED_D_READER_IMPL(Scatter3DScene, QString, xColumnPath, xColumnPath)
BASIC_SHARED_D_READER_IMPL(Scatter3DScene, QString, yColumnPath, yColumnPath)
BASIC_SHARED_D_READER_IMPL(Scatter3DScene, QString, zColumnPath, zColumnPath)

// ##############################################################################
// #################  setter methods and undo commands ##########################
// ##############################################################################
STD_SETTER_CMD_IMPL_F_S(Scatter3DScene, SetXColumn, const AbstractColumn*, xColumn, recalc)
void Scatter3DScene::setXColumn(const AbstractColumn* xCol) {
	Q_D(Scatter3DScene);
	if (xCol != d->xColumn)
		exec(new Scatter3DSceneSetXColumnCmd(d, xCol, ki18n("%1: X Column changed")));
	if (xCol) {
		connect(xCol, &AbstractColumn::dataChanged, this, &Scatter3DScene::recalc);
		if (xCol->parentAspect())
			connect(xCol->parentAspect(), &AbstractAspect::childAspectAboutToBeRemoved, this, &Scatter3DScene::xColumnAboutToBeRemoved);
	}
}
STD_SETTER_CMD_IMPL_F_S(Scatter3DScene, SetYColumn, const AbstractColumn*, yColumn, recalc)
void Scatter3DScene::setYColumn(const AbstractColumn* yCol) {
	Q_D(Scatter3DScene);
	if (yCol != d->yColumn)
		exec(new Scatter3DSceneSetYColumnCmd(d, yCol, ki18n("%1: Y Column changed")));
	if (yCol) {
		connect(yCol, &AbstractColumn::dataChanged, this, &Scatter3DScene::recalc);
		if (yCol->parentAspect())
			connect(yCol->parentAspect(), &AbstractAspect::childAspectAboutToBeRemoved, this, &Scatter3DScene::yColumnAboutToBeRemoved);
	}
}
STD_SETTER_CMD_IMPL_F_S(Scatter3DScene, SetZColumn, const AbstractColumn*, zColumn, recalc)
void Scatter3DScene::setZColumn(const AbstractColumn* zCol) {
	Q_D(Scatter3DScene);
	if (zCol != d->zColumn)
		exec(new Scatter3DSceneSetZColumnCmd(d, zCol, ki18n("%1: Z Column changed")));
	if (zCol) {
		connect(zCol, &AbstractColumn::dataChanged, this, &Scatter3DScene::recalc);
		if (zCol->parentAspect())
			connect(zCol->parentAspect(), &AbstractAspect::childAspectAboutToBeRemoved, this, &Scatter3DScene::zColumnAboutToBeRemoved);
	}
}

void Scatter3DScene::xColumnAboutToBeRemoved(const AbstractAspect*) {
	Q_D(Scatter3DScene);
	d->xColumn = nullptr;
}

void Scatter3DScene::yColumnAboutToBeRemoved(const AbstractAspect*) {
	Q_D(Scatter3DScene);
	d->yColumn = nullptr;
}
void Scatter3DScene::zColumnAboutToBeRemoved(const AbstractAspect*) {
	Q_D(Scatter3DScene);
	d->zColumn = nullptr;
}

void Scatter3DScene::handleResize(double horizontalRatio, double verticalRatio, bool pageResize) {
	Q_D(Scatter3DScene);
	Q_UNUSED(horizontalRatio);
	Q_UNUSED(verticalRatio);
	Q_UNUSED(pageResize);

	// Resize the 3D widget to match the scene's rect
	if (d->proxyWidget && m_scatter && m_scatter->widget()) {
		const QRectF& rect = d->rect;
		d->proxyWidget->setGeometry(QRectF(-rect.width() / 2, -rect.height() / 2, rect.width(), rect.height()));
		m_scatter->widget()->resize(rect.width(), rect.height());
	}
}

void Scatter3DScene::restorePlotColors() {
	// After theme change, Qt Graphs assigns new colors from the theme palette.
	// Read those colors back and update each plot so the dock widget shows the correct values.
	for (auto* plot : children<Scatter3DPlot>()) {
		QScatter3DSeries* series = plot->series();
		QColor themeColor = series->baseColor();

		// Update plot's internal color to match what the theme assigned
		// This ensures the dock widget displays the actual series color
		const_cast<Scatter3DPlot*>(plot)->setColor(themeColor);
	}
}

void Scatter3DScene::recalc() {
	Q_D(Scatter3DScene);
	d->recalc();
}

void Scatter3DScene::handleChildAdded(const AbstractAspect* child) {
	auto* plot = dynamic_cast<const Scatter3DPlot*>(child);
	if (!plot)
		return;

	// Connect to visibility changes
	connect(plot, &Scatter3DPlot::visibleChanged, this, [this, plot](bool visible) {
		auto* series = plot->series();
		if (series)
			series->setVisible(visible);
	});

	// Don't add series during load - finalizeLoad will handle it
	if (isLoading())
		return;

	// Add the plot's series to the scene
	QScatter3DSeries* series = plot->series();
	if (!m_scatter->seriesList().contains(series)) {
		m_scatter->addSeries(series);
		series->setVisible(plot->isVisible());
	}

	// Trigger retransform if columns are already set
	if (plot->xColumn() && plot->yColumn() && plot->zColumn())
		const_cast<Scatter3DPlot*>(plot)->retransform();
}

void Scatter3DScene::handleChildRemoved(const AbstractAspect* child) {
	auto* plot = dynamic_cast<const Scatter3DPlot*>(child);
	if (!plot)
		return;

	// Remove the plot's series from the scene
	if (m_scatter) {
		QScatter3DSeries* series = plot->series();
		if (m_scatter->seriesList().contains(series))
			m_scatter->removeSeries(series);

		if (auto* widget = m_scatter->widget())
			widget->update();
	}
}

QMenu* Scatter3DScene::createContextMenu() {
	auto* action = new QAction(QIcon::fromTheme(QStringLiteral("labplot-3d-plot")), i18n("Add New 3D Scatter Plot"), this);
	connect(action, &QAction::triggered, this, &Scatter3DScene::addPlot);

	auto* menu = WorksheetElement::createContextMenu();
	auto* visibilityAction = this->visibilityAction();
	menu->insertAction(visibilityAction, action);
	menu->insertSeparator(visibilityAction);

	return menu;
}

void Scatter3DScene::addPlot() {
	auto* plot = new Scatter3DPlot(i18n("3D Scatter Plot"));
	addChild(plot);
}

// #####################################################################
// ################### Private implementation ##########################
// #####################################################################
Scatter3DScenePrivate::Scatter3DScenePrivate(Scatter3DScene* owner)
	: Base3DScenePrivate(owner)
	, q(owner) {
}

void Scatter3DScenePrivate::retransform() {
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
void Scatter3DScenePrivate::recalcShapeAndBoundingRect() {
}
void Scatter3DScenePrivate::recalc() {
	// Process all child Scatter3DPlots
	auto plots = q->children<Scatter3DPlot>(AbstractAspect::ChildIndexFlag::IncludeHidden);
	if (plots.isEmpty())
		return;

	PERFTRACE(QLatin1String(Q_FUNC_INFO));

	for (auto* plot : plots) {
		const AbstractColumn* xCol = plot->xColumn();
		const AbstractColumn* yCol = plot->yColumn();
		const AbstractColumn* zCol = plot->zColumn();

		if (!xCol || !yCol || !zCol)
			continue;

		const int numPoints = std::min(xCol->availableRowCount(), std::min(yCol->availableRowCount(), zCol->availableRowCount()));
		if (numPoints == 0)
			continue;

		QScatterDataArray* data = new QScatterDataArray;
		data->resize(numPoints);

		QScatterDataItem* ptrToDataArray = &data->first();
		for (int i = 0; i < numPoints; ++i) {
			const float x = static_cast<float>(xCol->valueAt(i));
			const float y = static_cast<float>(yCol->valueAt(i));
			const float z = static_cast<float>(zCol->valueAt(i));

			ptrToDataArray->setPosition(QVector3D(x, y, z));
			++ptrToDataArray;
		}

		// Use the plot's series instead of creating a new one
		QScatter3DSeries* series = plot->series();
		series->dataProxy()->resetArray(*data);

		// Add to scene if not already added
		if (!q->m_scatter->seriesList().contains(series)) {
			q->m_scatter->addSeries(series);
			series->setVisible(plot->isVisible());
		}
	}

	Q_EMIT q->changed();
}

// ##############################################################################
// ##################  Serialization/Deserialization  ###########################
// ##############################################################################
//! Save as XML
void Scatter3DScene::save(QXmlStreamWriter* writer) const {
	Q_D(const Scatter3DScene);

	writer->writeStartElement("scatter3DScene");

	// Save base class attributes
	writeBasicAttributes(writer);
	writeCommentElement(writer);

	// Save geometry
	writer->writeStartElement("geometry");
	writer->writeAttribute("x", QString::number(d->rect.x()));
	writer->writeAttribute("y", QString::number(d->rect.y()));
	writer->writeAttribute("width", QString::number(d->rect.width()));
	writer->writeAttribute("height", QString::number(d->rect.height()));
	writer->writeAttribute("visible", QString::number(d->isVisible()));
	writer->writeEndElement();

	// Save general properties
	writer->writeStartElement("general");
	writer->writeAttribute("xRotation", QString::number(d->xRotation));
	writer->writeAttribute("yRotation", QString::number(d->yRotation));
	writer->writeAttribute("theme", QString::number(static_cast<int>(d->theme)));
	writer->writeAttribute("zoomLevel", QString::number(d->zoomLevel));
	writer->writeAttribute("shadowQuality", QString::number(static_cast<int>(d->shadowQuality)));
	writer->writeEndElement();

	// Save x, y, z columns
	WRITE_COLUMN(d->xColumn, xColumn);
	WRITE_COLUMN(d->yColumn, yColumn);
	WRITE_COLUMN(d->zColumn, zColumn);

	// Save all children (axes and plots)
	for (auto* child : children<AbstractAspect>(ChildIndexFlag::IncludeHidden))
		child->save(writer);

	writer->writeEndElement();
}

//! Load as XML
bool Scatter3DScene::load(XmlStreamReader* reader, bool preview) {
	Q_D(Scatter3DScene);

	// Reading basic attributes
	if (!readBasicAttributes(reader))
		return false;

	QXmlStreamAttributes attribs;
	QString str;

	while (!reader->atEnd()) {
		reader->readNext();

		if (reader->isEndElement() && reader->name() == QLatin1String("scatter3DScene"))
			break;

		if (!reader->isStartElement())
			continue;

		if (!preview && reader->name() == QLatin1String("comment")) {
			if (!readCommentElement(reader))
				return false;
		} else if (!preview && reader->name() == QLatin1String("geometry")) {
			attribs = reader->attributes();

			str = attribs.value(QStringLiteral("x")).toString();
			if (!str.isEmpty())
				d->rect.setX(str.toDouble());

			str = attribs.value(QStringLiteral("y")).toString();
			if (!str.isEmpty())
				d->rect.setY(str.toDouble());

			str = attribs.value(QStringLiteral("width")).toString();
			if (!str.isEmpty())
				d->rect.setWidth(str.toDouble());

			str = attribs.value(QStringLiteral("height")).toString();
			if (!str.isEmpty())
				d->rect.setHeight(str.toDouble());

			str = attribs.value(QStringLiteral("visible")).toString();
			if (!str.isEmpty())
				d->setVisible(str.toInt());
		} else if (!preview && reader->name() == QLatin1String("general")) {
			attribs = reader->attributes();

			READ_INT_VALUE("xRotation", xRotation, int);
			READ_INT_VALUE("yRotation", yRotation, int);
			READ_INT_VALUE("theme", theme, Base3DScene::Theme);
			READ_INT_VALUE("zoomLevel", zoomLevel, int);
			READ_INT_VALUE("shadowQuality", shadowQuality, Base3DScene::ShadowQuality);
		} else if (reader->name() == QLatin1String("column")) {
			attribs = reader->attributes();

			str = attribs.value(QStringLiteral("path")).toString();
			if (!str.isEmpty())
				d->xColumnPath = str; // Assuming xColumnPath should be set here. Adapt as needed.
		} else if (!preview && reader->name() == QLatin1String("axis3d")) {
			auto* axis = new Axis3D(QString(), Axis3D::X);
			if (axis->load(reader, preview))
				addChildFast(axis);
			else {
				delete axis;
				return false;
			}
		} else if (reader->name() == QLatin1String("scatter3DPlot")) {
			auto* plot = new Scatter3DPlot(QString());
			if (plot->load(reader, preview))
				addChildFast(plot);
			else {
				delete plot;
				return false;
			}
		} else { // Unknown element handling
			reader->raiseWarning(i18n("Unknown element '%1'", reader->name().toString()));
			if (!reader->skipToEndElement())
				return false;
		}
	}

	// Connect axes after all children are loaded
	finalizeLoad();

	return true;
}
