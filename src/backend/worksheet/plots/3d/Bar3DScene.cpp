/***************************************************************************
	File                 : Bar3DScene.cpp
	Project              : LabPlot
	Description          : 3D Bar Plot
	--------------------------------------------------------------------
	SPDX-FileCopyrightText: 2025-2026 Alexander Semke <alexander.semke@web.de>
	SPDX-FileCopyrightText: 2025 Kuntal Bar <barkuntal6@gmail.com>
	SPDX-License-Identifier: GPL-2.0-or-later
***************************************************************************/

#include "Bar3DScene.h"
#include "Axis3D.h"
#include "Bar3DPlot.h"
#include "Bar3DScenePrivate.h"
#include "backend/lib/XmlStreamReader.h"
#include "backend/lib/commandtemplates.h"
#include "backend/lib/trace.h"
#include "backend/worksheet/WorksheetElementPrivate.h"
#include "backend/worksheet/plots/3d/Bar3DPlot.h"

#include <QGraphicsProxyWidget>
#include <QGraphicsScene>
#include <QIcon>
#include <QMenu>
#include <QtGraphsWidgets/Q3DBarsWidgetItem>

#include <KLocalizedString>
#include <QtGraphsWidgets/Q3DBarsWidgetItem>

#include <KLocalizedString>

Bar3DScene::Bar3DScene(const QString& name, bool loading)
	: Base3DScene(name, new Bar3DScenePrivate(this), Base3DScene::Bar, AspectType::Bar3DScene) {
	m_bar = new Q3DBarsWidgetItem();

	// Create QQuickWidget and set it on the WidgetItem
	auto* quickWidget = new QQuickWidget();
	m_bar->setWidget(quickWidget);

	// Apply initial rotation and zoom values to the widget
	Q_D(Bar3DScene);
	m_bar->setCameraXRotation(d->xRotation);
	m_bar->setCameraYRotation(d->yRotation);
	m_bar->setCameraZoomLevel(d->zoomLevel);
	m_bar->setAspectRatio(d->aspectRatio);
	m_bar->setHorizontalAspectRatio(d->horizontalAspectRatio);
	m_bar->setOrthoProjection(d->orthoProjection);

	// Listen for child Plot additions
	connect(this, &AbstractAspect::childAspectAdded, this, &Bar3DScene::handleChildAdded);
	connect(this, &AbstractAspect::childAspectAboutToBeRemoved, this, &Bar3DScene::handleChildRemoved);

	// Create three axes: row (category), column (category), value
	if (!loading) {
		auto* rowAxis = new Axis3D(QStringLiteral("row-axis"), Axis3D::X, Axis3D::Category);
		auto* columnAxis = new Axis3D(QStringLiteral("column-axis"), Axis3D::Y, Axis3D::Category);
		auto* valueAxis = new Axis3D(QStringLiteral("value-axis"), Axis3D::Z, Axis3D::Value);
		addChild(rowAxis);
		addChild(columnAxis);
		addChild(valueAxis);
	}
}

void Bar3DScene::finalizeAdd() {
	WorksheetElement::finalizeAdd();
	// Connect axes for newly created scenes (not loaded from file)
	finalizeLoad();
}

void Bar3DScene::finalizeLoad() {
	Q_D(Bar3DScene);

	// Connect axes to the 3D bar widget after load
	for (auto* child : children<Axis3D>()) {
		if (child->type() == Axis3D::X && child->axisType() == Axis3D::Category) {
			// Row axis
			if (auto* catAxis = child->categoryAxis())
				m_bar->setRowAxis(catAxis);
		} else if (child->type() == Axis3D::Y && child->axisType() == Axis3D::Category) {
			// Column axis
			if (auto* catAxis = child->categoryAxis())
				m_bar->setColumnAxis(catAxis);
		} else if (child->type() == Axis3D::Z && child->axisType() == Axis3D::Value) {
			// Value axis
			if (auto* valAxis = child->valueAxis())
				m_bar->setValueAxis(valAxis);
		}

		// Apply loaded axis properties
		child->applyProperties();
	}

	// Add all plot series to the scene now that they have loaded their properties
	for (auto* plot : children<Bar3DPlot>()) {
		// Trigger recalc to visualize the bars
		plot->retransform();
	}

	// Just initialize the widget after load
	init();

	// Apply loaded properties to the widget (base properties that don't need series)
	d->updateXRotation();
	d->updateYRotation();
	d->updateZoomLevel();
	d->updateTheme();
	d->updateShadowQuality();

	// Properties that need series data will be applied when recalc() is called
	// (updateColor accesses seriesList which is empty until recalc)
}

Bar3DScene::~Bar3DScene() {
}

void Bar3DScene::init(bool transform) {
	Q_D(Bar3DScene);

	// Create proxy widget and set as child of this graphics item (only if not already created)
	if (m_bar && m_bar->widget() && !d->proxyWidget) {
		auto* widget = m_bar->widget();
		d->proxyWidget = new QGraphicsProxyWidget();
		d->proxyWidget->setParentItem(static_cast<QGraphicsItem*>(d));
		d->proxyWidget->setWidget(widget);

		// Size from rect
		QRectF rect = d->rect;
		d->proxyWidget->setGeometry(QRectF(-rect.width() / 2, -rect.height() / 2, rect.width(), rect.height()));
		widget->resize(rect.width(), rect.height());
		widget->show();
	} else if (d->proxyWidget) {
		// Proxy already exists, just update its size
		QRectF rect = d->rect;
		d->proxyWidget->setGeometry(QRectF(-rect.width() / 2, -rect.height() / 2, rect.width(), rect.height()));
		if (auto* widget = m_bar->widget())
			widget->resize(rect.width(), rect.height());
	}

	if (transform)
		retransform();
}

void Bar3DScene::retransform() {
	Q_D(Bar3DScene);
	d->retransform();
}

void Bar3DScene::recalc() {
	Q_D(Bar3DScene);
	d->recalc();
}

void Bar3DScene::handleChildAdded(const AbstractAspect* child) {
	auto* plot = dynamic_cast<const Bar3DPlot*>(child);
	if (!plot)
		return;

	// Connect to Plot column changes to trigger recalc
	connect(plot, &Bar3DPlot::dataColumnsChanged, this, &Bar3DScene::recalc);

	// Trigger immediate recalc if columns are already set
	if (!plot->dataColumns().isEmpty())
		recalc();
}

void Bar3DScene::handleChildRemoved(const AbstractAspect* child) {
	auto* plot = dynamic_cast<const Bar3DPlot*>(child);
	if (!plot)
		return;

	// Clear all series and recalc from remaining children
	if (m_bar) {
		// Remove all series
		auto seriesList = m_bar->seriesList();
		for (auto* series : seriesList)
			m_bar->removeSeries(series);

		// Recalc will rebuild from remaining Plot children
		recalc();

		if (auto* widget = m_bar->widget())
			widget->update();
	}
}

// ##############################################################################
// ##########################  getter methods  ##################################
// ##############################################################################

BASIC_SHARED_D_READER_IMPL(Bar3DScene, QColor, color, color)

// ##############################################################################
// #################  setter methods and undo commands ##########################
// ##############################################################################

STD_SETTER_CMD_IMPL_F_S(Bar3DScene, SetColor, QColor, color, updateColor)
void Bar3DScene::setColor(QColor color) {
	Q_D(Bar3DScene);
	if (color != d->color)
		exec(new Bar3DSceneSetColorCmd(d, color, ki18n("%1: color changed")));
}

class Bar3DSceneSetRectCmd : public QUndoCommand {
public:
	Bar3DSceneSetRectCmd(Bar3DScenePrivate* private_obj, const QRectF& rect)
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
	Bar3DScenePrivate* m_private;
	QRectF m_rect;
};
void Bar3DScene::setRect(const QRectF& rect) {
	Q_D(Bar3DScene);
	if (rect != d->rect)
		exec(new Bar3DSceneSetRectCmd(d, rect));
}
class Bar3DSceneAreaSetPrevRectCmd : public QUndoCommand {
public:
	Bar3DSceneAreaSetPrevRectCmd(Bar3DScenePrivate* private_obj, const QRectF& rect)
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
	Bar3DScenePrivate* m_private;
	QRectF m_rect;
	bool m_initilized{false};
};

void Bar3DScene::setPrevRect(const QRectF& prevRect) {
	Q_D(Bar3DScene);
	exec(new Bar3DSceneAreaSetPrevRectCmd(d, prevRect));
}

void Bar3DScene::handleResize(double horizontalRatio, double verticalRatio, bool pageResize) {
}

// #####################################################################
// ################### Private implementation ##########################
// #####################################################################
Bar3DScenePrivate::Bar3DScenePrivate(Bar3DScene* owner)
	: Base3DScenePrivate(owner)
	, q(owner)
	, color(Qt::green) {
}
void Bar3DScenePrivate::retransform() {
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

void Bar3DScenePrivate::recalcShapeAndBoundingRect() {
}

void Bar3DScenePrivate::recalc() {
	// Clear existing series
	auto seriesList = q->m_bar->seriesList();
	for (auto* series : seriesList)
		q->m_bar->removeSeries(series);

	// Create one series per column across all Bar3DPlot children
	auto plots = q->children<Bar3DPlot>(AbstractAspect::ChildIndexFlag::IncludeHidden);
	if (plots.isEmpty()) {
		qDebug() << Q_FUNC_INFO << "No plots";
		return;
	}

	for (auto* plot : plots) {
		const auto& columns = plot->dataColumns();
		const auto& colors = plot->colors();
		if (columns.isEmpty())
			continue;

		// Determine number of rows from shortest column
		int numRows = INT_MAX;
		for (const auto* column : columns) {
			if (column != nullptr)
				numRows = std::min(numRows, column->availableRowCount());
		}
		if (numRows == 0 || numRows == INT_MAX)
			continue;

		// Clear old series list for this plot
		plot->clearSeriesList();

		// Create one series per column
		for (int colIdx = 0; colIdx < columns.size(); ++colIdx) {
			const auto* column = columns[colIdx];
			if (!column)
				continue;

			// Build data array for this one column
			auto* dataArray = new QBarDataArray;
			QBarDataRow dataRow;
			dataRow.resize(numRows);
			for (int row = 0; row < numRows; ++row) {
				const float value = static_cast<float>(column->valueAt(row));
				dataRow[row].setValue(value);
			}
			dataArray->append(dataRow);

			auto* series = new QBar3DSeries;
			series->dataProxy()->resetArray(*dataArray);

			// Use plot color for this column
			QColor seriesColor = colIdx < colors.size() ? colors[colIdx] : Qt::blue;
			series->setBaseColor(seriesColor);

			q->m_bar->addSeries(series);
			plot->addSeries(series);
		}
	}

	Q_EMIT q->changed();
}

void Bar3DScenePrivate::updateColor() {
	auto* series = q->m_bar->seriesList().first();
	if (!series)
		return;
	series->setBaseColor(color);
	// q->m_bar->update();
	Q_EMIT q->changed();
}

// ##############################################################################
// ##################  Serialization/Deserialization  ###########################
// ##############################################################################
//! Save as XML
void Bar3DScene::save(QXmlStreamWriter* writer) const {
	Q_D(const Bar3DScene);

	writer->writeStartElement("bar3DScene");

	// Save basic attributes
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
	writer->writeAttribute("color", d->color.name());
	writer->writeEndElement();

	// Save all children (axes and plots)
	for (auto* child : children<AbstractAspect>(ChildIndexFlag::IncludeHidden))
		child->save(writer);

	writer->writeEndElement(); // bar3DScene
}

bool Bar3DScene::load(XmlStreamReader* reader, bool preview) {
	Q_D(Bar3DScene);

	// Reading basic attributes
	if (!readBasicAttributes(reader))
		return false;

	QXmlStreamAttributes attribs;
	QString str;

	while (!reader->atEnd()) {
		reader->readNext();

		if (reader->isEndElement() && reader->name() == QLatin1String("bar3DScene"))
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

			str = attribs.value(QStringLiteral("color")).toString();
			if (!str.isEmpty())
				d->color.setNamedColor(str);
		} else if (!preview && reader->name() == QLatin1String("axis3d")) {
			auto* axis = new Axis3D(QString(), Axis3D::X);
			if (axis->load(reader, preview))
				addChildFast(axis);
			else {
				delete axis;
				return false;
			}
		} else if (reader->name() == QLatin1String("bar3DPlot")) {
			auto* plot = new Bar3DPlot(QString());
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

// ##############################################################################
// ######################### Context Menu  ######################################
// ##############################################################################

void Bar3DScene::initMenus() {
	m_addNewMenu = new QMenu(i18n("Add New"));
	m_addNewMenu->setIcon(QIcon::fromTheme(QStringLiteral("list-add")));

	auto* action = new QAction(QIcon::fromTheme(QStringLiteral("labplot-3d-plot")), i18n("3D Bar"), this);
	connect(action, &QAction::triggered, this, &Bar3DScene::addPlot);
	m_addNewMenu->addAction(action);

	m_menusInitialized = true;
}

QMenu* Bar3DScene::createContextMenu() {
	if (!m_menusInitialized)
		initMenus();

	QMenu* menu = WorksheetElement::createContextMenu();
	QAction* visibilityAction = this->visibilityAction();

	menu->insertMenu(visibilityAction, m_addNewMenu);
	menu->insertSeparator(visibilityAction);

	return menu;
}

void Bar3DScene::addPlot() {
	auto* plot = new Bar3DPlot(i18n("Bar Plot"));
	addChild(plot);
}
