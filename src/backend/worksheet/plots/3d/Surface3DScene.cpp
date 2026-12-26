/*
	File                 : Surface3DScene.cpp
	Project              : LabPlot
	Description          : 3D Surface Plot
	--------------------------------------------------------------------
	SPDX-FileCopyrightText: 2024-2026 Alexander Semke <alexander.semke@web.de>
	SPDX-FileCopyrightText: 2024 Kuntal Bar <barkuntal6@gmail.com>
	SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "Surface3DScene.h"
#include "Axis3D.h"
#include "Surface3DPlot.h"
#include "Surface3DScenePrivate.h"
#include "backend/lib/XmlStreamReader.h"
#include "backend/lib/commandtemplates.h"
#include "backend/lib/macros.h"
#include "backend/worksheet/WorksheetElementPrivate.h"
#include "tools/ColorMapsManager.h"

#include <QGraphicsProxyWidget>
#include <QGraphicsScene>
#include <QIcon>
#include <QMenu>
#include <QtGraphsWidgets/Q3DSurfaceWidgetItem>

#include <KLocalizedString>

Surface3DScene::Surface3DScene(const QString& name, bool loading)
	: Base3DScene(name, new Surface3DScenePrivate(this), Base3DScene::Surface, AspectType::Surface3DScene) {
	m_surface = new Q3DSurfaceWidgetItem();

	// Create QQuickWidget and set it on the WidgetItem
	auto* quickWidget = new QQuickWidget();
	m_surface->setWidget(quickWidget);

	// Apply initial rotation and zoom values to the widget
	Q_D(Surface3DScene);
	m_surface->setCameraXRotation(d->xRotation);
	m_surface->setCameraYRotation(d->yRotation);
	m_surface->setCameraZoomLevel(d->zoomLevel);
	m_surface->setAspectRatio(d->aspectRatio);
	m_surface->setHorizontalAspectRatio(d->horizontalAspectRatio);
	m_surface->setOrthoProjection(d->orthoProjection);

	// Listen for child Plot additions
	connect(this, &AbstractAspect::childAspectAdded, this, &Surface3DScene::handleChildAdded);
	connect(this, &AbstractAspect::childAspectAboutToBeRemoved, this, &Surface3DScene::handleChildRemoved);

	// Only create default axes when NOT loading from file
	if (!loading) {
		Axis3D* xAxis = new Axis3D(QStringLiteral("x-axis"), Axis3D::X);
		Axis3D* yAxis = new Axis3D(QStringLiteral("y-axis"), Axis3D::Y);
		Axis3D* zAxis = new Axis3D(QStringLiteral("z-axis"), Axis3D::Z);
		addChild(xAxis);
		addChild(yAxis);
		addChild(zAxis);
		// Swap Y and Z for scientific convention (Z vertical)
		if (auto* valueAxis = xAxis->valueAxis())
			m_surface->setAxisX(valueAxis);
		if (auto* valueAxis = yAxis->valueAxis())
			m_surface->setAxisZ(valueAxis); // Y → depth
		if (auto* valueAxis = zAxis->valueAxis())
			m_surface->setAxisY(valueAxis); // Z → vertical
	}
}

void Surface3DScene::finalizeAdd() {
	WorksheetElement::finalizeAdd();
}

Surface3DScene::~Surface3DScene() {
}

void Surface3DScene::init(bool transform) {
	Q_D(Surface3DScene);

	// Create proxy widget and set as child of this graphics item (only if not already created)
	if (m_surface && m_surface->widget() && !d->proxyWidget) {
		auto* widget = m_surface->widget();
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
		if (auto* widget = m_surface->widget())
			widget->resize(rect.width(), rect.height());
	}

	if (transform)
		retransform();
}

void Surface3DScene::retransform() {
	Q_D(Surface3DScene);
	d->retransform();
}

void Surface3DScene::finalizeLoad() {
	Q_D(Surface3DScene);

	// Connect axes to the 3D widget after load
	// Qt Graphs uses Y as vertical axis, but we want Z vertical (scientific convention)
	// So we swap Y and Z assignments
	for (auto* child : children<Axis3D>()) {
		if (child->type() == Axis3D::X) {
			if (auto* valueAxis = child->valueAxis())
				m_surface->setAxisX(valueAxis);
		} else if (child->type() == Axis3D::Y) {
			if (auto* valueAxis = child->valueAxis())
				m_surface->setAxisZ(valueAxis); // Y data → Z axis (depth)
		} else if (child->type() == Axis3D::Z) {
			if (auto* valueAxis = child->valueAxis())
				m_surface->setAxisY(valueAxis); // Z data → Y axis (vertical)
		}

		// Apply loaded axis properties
		child->applyProperties();
	}

	// Initialize the widget after load
	init();

	// Apply loaded properties to the widget (base properties that don't need series)
	d->updateXRotation();
	d->updateYRotation();
	d->updateZoomLevel();
	d->updateTheme();
	d->updateShadowQuality();

	// Trigger recalc to generate data and apply axis ranges
	recalc();
}
// Spreadsheet slots
void Surface3DScene::xColumnAboutToBeRemoved(const AbstractAspect*) {
	Q_D(Surface3DScene);
	d->xColumn = nullptr;
}

void Surface3DScene::yColumnAboutToBeRemoved(const AbstractAspect*) {
	Q_D(Surface3DScene);
	d->yColumn = nullptr;
}

void Surface3DScene::zColumnAboutToBeRemoved(const AbstractAspect*) {
	Q_D(Surface3DScene);
	d->zColumn = nullptr;
}

// Matrix slots
void Surface3DScene::matrixAboutToBeRemoved(const AbstractAspect*) {
	Q_D(Surface3DScene);
	d->matrix = nullptr;
}

// ##############################################################################
// ##########################  getter methods  ##################################
// ##############################################################################

// General parameters
BASIC_SHARED_D_READER_IMPL(Surface3DScene, Surface3DScene::DataSource, dataSource, sourceType)
BASIC_SHARED_D_READER_IMPL(Surface3DScene, Surface3DScene::DrawMode, drawMode, drawMode)

BASIC_SHARED_D_READER_IMPL(Surface3DScene, QColor, color, color)

BASIC_SHARED_D_READER_IMPL(Surface3DScene, bool, flatShading, flatShading)
BASIC_SHARED_D_READER_IMPL(Surface3DScene, bool, smooth, smooth)

// Matrix parameters
BASIC_SHARED_D_READER_IMPL(Surface3DScene, const Matrix*, matrix, matrix)
const QString& Surface3DScene::matrixPath() const {
	Q_D(const Surface3DScene);
	return d->matrixPath;
}

// Spreadsheet parameters
BASIC_SHARED_D_READER_IMPL(Surface3DScene, const AbstractColumn*, xColumn, xColumn)
BASIC_SHARED_D_READER_IMPL(Surface3DScene, const AbstractColumn*, yColumn, yColumn)
BASIC_SHARED_D_READER_IMPL(Surface3DScene, const AbstractColumn*, zColumn, zColumn)

const QString& Surface3DScene::xColumnPath() const {
	Q_D(const Surface3DScene);
	return d->xColumnPath;
}
const QString& Surface3DScene::yColumnPath() const {
	Q_D(const Surface3DScene);
	return d->yColumnPath;
}
const QString& Surface3DScene::zColumnPath() const {
	Q_D(const Surface3DScene);
	return d->zColumnPath;
}

void Surface3DScene::show(bool visible) {
	// Visibility is handled by Scene's QGraphicsProxyWidget
	Q_UNUSED(visible)
}

void Surface3DScene::recalc() {
	Q_D(Surface3DScene);
	d->recalc();
}

void Surface3DScene::handleChildAdded(const AbstractAspect* child) {
	auto* plot = dynamic_cast<const Surface3DPlot*>(child);
	if (!plot)
		return;

	// Connect to Plot changes to trigger recalc
	connect(plot, &Surface3DPlot::sourceTypeChanged, this, &Surface3DScene::recalc);
	connect(plot, &Surface3DPlot::xColumnChanged, this, &Surface3DScene::recalc);
	connect(plot, &Surface3DPlot::yColumnChanged, this, &Surface3DScene::recalc);
	connect(plot, &Surface3DPlot::zColumnChanged, this, &Surface3DScene::recalc);
	connect(plot, &Surface3DPlot::matrixChanged, this, [this, plot]() {
		// When matrix pointer changes, connect to the new matrix's data changes
		if (plot->matrix()) {
			connect(plot->matrix(), &Matrix::dataChanged, this, &Surface3DScene::recalc, Qt::UniqueConnection);
		}
		recalc();
	});

	// If plot already has a matrix, connect to its data changes now
	if (plot->matrix()) {
		connect(plot->matrix(), &Matrix::dataChanged, this, &Surface3DScene::recalc, Qt::UniqueConnection);
	}

	// Connect visual property changes to update the series
	connect(plot, &Surface3DPlot::drawModeChanged, this, [this](Surface3DPlot::DrawMode mode) {
		if (!m_surface->seriesList().isEmpty()) {
			auto* series = m_surface->seriesList().first();
			series->setDrawMode(static_cast<QSurface3DSeries::DrawFlags>(mode));
			Q_EMIT changed();
		}
	});
	connect(plot, &Surface3DPlot::colorChanged, this, [this](QColor) {
		// Color changes only apply when no color map is set
		// When color map is active, it overrides the solid color
		recalc();
	});
	connect(plot, &Surface3DPlot::colorMapChanged, this, [this](QString) {
		recalc();
	});
	connect(plot, &Surface3DPlot::flatShadingChanged, this, [this](bool flat) {
		if (!m_surface->seriesList().isEmpty()) {
			auto* series = m_surface->seriesList().first();
			series->setShading(flat ? QSurface3DSeries::Shading::Flat : QSurface3DSeries::Shading::Smooth);
			Q_EMIT changed();
		}
	});

	// Trigger immediate recalc if data is already set
	if (plot->dataSource() == Surface3DPlot::DataSource_Spreadsheet) {
		if (plot->xColumn() && plot->yColumn() && plot->zColumn())
			recalc();
	} else if (plot->dataSource() == Surface3DPlot::DataSource_Matrix) {
		if (plot->matrix())
			recalc();
	}
}

void Surface3DScene::handleChildRemoved(const AbstractAspect* child) {
	auto* plot = dynamic_cast<const Surface3DPlot*>(child);
	if (!plot)
		return;

	// Clear all series and recalc from remaining children
	if (m_surface) {
		// Remove all series
		auto seriesList = m_surface->seriesList();
		for (auto* series : seriesList)
			m_surface->removeSeries(series);

		// Recalc will rebuild from remaining Plot children
		recalc();

		if (auto* widget = m_surface->widget())
			widget->update();
	}
}

// ##############################################################################
// #################  setter methods and undo commands ##########################
// ##############################################################################

// General
STD_SETTER_CMD_IMPL_F_S(Surface3DScene, SetDataSource, Surface3DScene::DataSource, sourceType, recalc)
void Surface3DScene::setDataSource(Surface3DScene::DataSource sourceType) {
	Q_D(Surface3DScene);
	if (sourceType != d->sourceType)
		exec(new Surface3DSceneSetDataSourceCmd(d, sourceType, ki18n("%1: data source changed")));
}
STD_SETTER_CMD_IMPL_F_S(Surface3DScene, SetDrawMode, Surface3DScene::DrawMode, drawMode, updateDrawMode)
void Surface3DScene::setDrawMode(Surface3DScene::DrawMode drawMode) {
	Q_D(Surface3DScene);
	if (drawMode != d->drawMode)
		exec(new Surface3DSceneSetDrawModeCmd(d, drawMode, ki18n("%1: draw mode changed")));
}

STD_SETTER_CMD_IMPL_F_S(Surface3DScene, SetColor, QColor, color, updateColor)
void Surface3DScene::setColor(QColor color) {
	Q_D(Surface3DScene);
	if (color != d->color)
		exec(new Surface3DSceneSetColorCmd(d, color, ki18n("%1: color changed")));
}

STD_SETTER_CMD_IMPL_F_S(Surface3DScene, SetFlatShading, bool, flatShading, updateFlatShading)
void Surface3DScene::setFlatShading(bool flatShading) {
	Q_D(Surface3DScene);
	if (flatShading != d->flatShading)
		exec(new Surface3DSceneSetFlatShadingCmd(d, flatShading, ki18n("%1: flat shading changed")));
}

STD_SETTER_CMD_IMPL_F_S(Surface3DScene, SetSmooth, bool, smooth, updateSmoothMesh)
void Surface3DScene::setSmooth(bool smooth) {
	Q_D(Surface3DScene);
	if (smooth != d->smooth)
		exec(new Surface3DSceneSetSmoothCmd(d, smooth, ki18n("%1: smooth changed")));
}
STD_SETTER_CMD_IMPL_F_S(Surface3DScene, SetMatrix, const Matrix*, matrix, recalc)
void Surface3DScene::setMatrix(const Matrix* matrix) {
	Q_D(Surface3DScene);
	if (matrix != d->matrix)
		exec(new Surface3DSceneSetMatrixCmd(d, matrix, ki18n("%1: matrix changed")));
	if (matrix) {
		connect(matrix, &Matrix::dataChanged, this, &Surface3DScene::recalc);
		if (matrix->parentAspect())
			connect(matrix->parentAspect(), &AbstractAspect::childAspectAboutToBeRemoved, this, &Surface3DScene::matrixAboutToBeRemoved);
	}
}
STD_SETTER_CMD_IMPL_F_S(Surface3DScene, SetXColumn, const AbstractColumn*, xColumn, recalc)
void Surface3DScene::setXColumn(const AbstractColumn* xCol) {
	Q_D(Surface3DScene);
	if (xCol != d->xColumn)
		exec(new Surface3DSceneSetXColumnCmd(d, xCol, ki18n("%1: X Column changed")));
	if (xCol) {
		connect(xCol, &AbstractColumn::dataChanged, this, &Surface3DScene::recalc);
		if (xCol->parentAspect())
			connect(xCol->parentAspect(), &AbstractAspect::childAspectAboutToBeRemoved, this, &Surface3DScene::xColumnAboutToBeRemoved);
	}
}
STD_SETTER_CMD_IMPL_F_S(Surface3DScene, SetYColumn, const AbstractColumn*, yColumn, recalc)
void Surface3DScene::setYColumn(const AbstractColumn* yCol) {
	Q_D(Surface3DScene);
	if (yCol != d->yColumn)
		exec(new Surface3DSceneSetYColumnCmd(d, yCol, ki18n("%1: Y Column changed")));
	if (yCol) {
		connect(yCol, &AbstractColumn::dataChanged, this, &Surface3DScene::recalc);
		if (yCol->parentAspect())
			connect(yCol->parentAspect(), &AbstractAspect::childAspectAboutToBeRemoved, this, &Surface3DScene::yColumnAboutToBeRemoved);
	}
}
STD_SETTER_CMD_IMPL_F_S(Surface3DScene, SetZColumn, const AbstractColumn*, zColumn, recalc)
void Surface3DScene::setZColumn(const AbstractColumn* zCol) {
	Q_D(Surface3DScene);
	if (zCol != d->zColumn)
		exec(new Surface3DSceneSetZColumnCmd(d, zCol, ki18n("%1: Z Column changed")));
	if (zCol) {
		connect(zCol, &AbstractColumn::dataChanged, this, &Surface3DScene::recalc);
		if (zCol->parentAspect())
			connect(zCol->parentAspect(), &AbstractAspect::childAspectAboutToBeRemoved, this, &Surface3DScene::zColumnAboutToBeRemoved);
	}
}

// #####################################################################
// ################### Private implementation ##########################
// #####################################################################

Surface3DScenePrivate::Surface3DScenePrivate(Surface3DScene* owner)
	: Base3DScenePrivate(owner)
	, q(owner)
	, sourceType(Surface3DScene::DataSource_Spreadsheet)
	, drawMode(Surface3DScene::DrawWireframeSurface)
	, color(Qt::green) {
}

void Surface3DScenePrivate::recalc() {
	// Get the plot to check what data it has
	auto plots = q->children<Surface3DPlot>();
	if (plots.isEmpty())
		return;

	auto* plot = plots.first();

	// Generate based on what data the plot has
	// Check matrix first, then columns
	if (plot->matrix())
		generateMatrixData();
	else if (plot->xColumn() && plot->yColumn() && plot->zColumn())
		generateSpreadsheetData();
	else
		return;

	Q_EMIT q->changed();
}

void Surface3DScenePrivate::updateDrawMode() const {
	QSurface3DSeries* series = q->m_surface->seriesList().first();
	series->setDrawMode(static_cast<QSurface3DSeries::DrawFlags>(drawMode));
	Q_EMIT q->changed();
}

void Surface3DScenePrivate::updateColor() const {
	auto* series = q->m_surface->seriesList().first();
	if (!series)
		return;
	series->setBaseColor(color);
	Q_EMIT q->changed();
}

void Surface3DScenePrivate::updateFlatShading() const {
	QSurface3DSeries* series = q->m_surface->seriesList().first();
	// QtGraphs API: use setShading() instead of setFlatShadingEnabled()
	series->setShading(flatShading ? QSurface3DSeries::Shading::Flat : QSurface3DSeries::Shading::Smooth);
	Q_EMIT q->changed();
}

void Surface3DScenePrivate::updateSmoothMesh() const {
	QSurface3DSeries* series = q->m_surface->seriesList().first();
	// QtGraphs API: setShading() handles both flat and smooth
	series->setShading(smooth ? QSurface3DSeries::Shading::Smooth : QSurface3DSeries::Shading::Flat);
	Q_EMIT q->changed();
}

void Surface3DScenePrivate::generateMatrixData() const {
	auto plots = q->children<Surface3DPlot>();
	if (plots.isEmpty())
		return;

	auto* plot = plots.first();
	const Matrix* matrix = plot->matrix();

	if (!matrix)
		return;

	int rows = matrix->rowCount();
	int cols = matrix->columnCount();

	if (rows < 1 || cols < 1)
		return;

	if (!q->m_surface->seriesList().empty())
		q->m_surface->removeSeries(q->m_surface->seriesList().first());

	auto* dataArray = new QSurfaceDataArray;
	dataArray->reserve(rows);

	const double deltaX = (matrix->xEnd() - matrix->xStart()) / (cols - 1);
	const double deltaY = (matrix->yEnd() - matrix->yStart()) / (rows - 1);

	// Qt Graphs expects: outer loop = rows (Y/depth), inner loop = columns (X)
	for (int row = 0; row < rows; ++row) {
		QSurfaceDataRow dataRow;
		dataRow.resize(cols);
		const double y_val = matrix->yStart() + deltaY * row;

		for (int col = 0; col < cols; ++col) {
			const double x_val = matrix->xStart() + deltaX * col;
			const double z_val = matrix->cell<double>(row, col);
			// Swap y and z for scientific convention (Z vertical)
			dataRow[col].setPosition(QVector3D(x_val, z_val, y_val));
		}

		dataArray->append(dataRow);
	}

	auto* series = new QSurface3DSeries;
	series->dataProxy()->resetArray(*dataArray);

	// Apply plot properties to the series
	series->setDrawMode(static_cast<QSurface3DSeries::DrawFlags>(plot->drawMode()));
	series->setShading(plot->flatShading() ? QSurface3DSeries::Shading::Flat : QSurface3DSeries::Shading::Smooth);

	// Apply color or color map
	const QString& colorMap = plot->colorMap();
	if (colorMap.isEmpty()) {
		series->setBaseColor(plot->color());
		series->setColorStyle(QGraphsTheme::ColorStyle::Uniform);
	} else {
		auto colors = ColorMapsManager::instance()->colors(colorMap);
		if (!colors.isEmpty()) {
			QLinearGradient gradient;
			for (int i = 0; i < colors.size(); ++i) {
				qreal position = static_cast<qreal>(i) / (colors.size() - 1);
				gradient.setColorAt(position, colors[i]);
			}
			series->setBaseGradient(gradient);
			series->setColorStyle(QGraphsTheme::ColorStyle::RangeGradient);
		}
	}

	// Add the series to the Q3DSurface
	q->m_surface->addSeries(series);

	Q_EMIT q->changed();
}

void Surface3DScenePrivate::generateSpreadsheetData() const {
	if (!q->m_surface)
		return;

	// Widget must exist to access seriesList
	if (!q->m_surface->widget())
		return;

	// Remove existing series if any
	if (!q->m_surface->seriesList().empty())
		q->m_surface->removeSeries(q->m_surface->seriesList().first());

	auto plots = q->children<Surface3DPlot>();
	if (plots.isEmpty())
		return;

	auto* plot = plots.first();
	const AbstractColumn* xColumn = plot->xColumn();
	const AbstractColumn* yColumn = plot->yColumn();
	const AbstractColumn* zColumn = plot->zColumn();

	if (!xColumn || !yColumn || !zColumn)
		return;

	int xRowCount = xColumn->availableRowCount();
	int yRowCount = yColumn->availableRowCount();
	int zRowCount = zColumn->availableRowCount();

	if (xRowCount < 1 || yRowCount < 1 || zRowCount < 1 || xRowCount != yRowCount || yRowCount != zRowCount)
		return;

	// Detect grid dimensions by counting unique X and Y values
	// Data is stored as N² rows where each row is one (x,y,z) point on an N×M grid
	QSet<double> uniqueX, uniqueY;
	for (int i = 0; i < xRowCount; ++i) {
		uniqueX.insert(xColumn->valueAt(i));
		uniqueY.insert(yColumn->valueAt(i));
	}

	int numRows = uniqueY.size();
	int numCols = uniqueX.size();

	if (numRows * numCols != xRowCount)
		return;

	auto* dataArray = new QSurfaceDataArray();

	// Sort unique X and Y values to get proper grid order
	QList<double> sortedX = uniqueX.values();
	QList<double> sortedY = uniqueY.values();
	std::sort(sortedX.begin(), sortedX.end());
	std::sort(sortedY.begin(), sortedY.end());

	// Build a map from (x,y) -> z for quick lookup
	QMap<QPair<double, double>, double> dataMap;
	for (int i = 0; i < xRowCount; ++i) {
		double x = xColumn->valueAt(i);
		double y = yColumn->valueAt(i);
		double z = zColumn->valueAt(i);
		dataMap[qMakePair(x, y)] = z;
	}

	// Track min/max for axis ranges
	float minX = std::numeric_limits<float>::max();
	float maxX = std::numeric_limits<float>::lowest();
	float minY = std::numeric_limits<float>::max();
	float maxY = std::numeric_limits<float>::lowest();
	float minZ = std::numeric_limits<float>::max();
	float maxZ = std::numeric_limits<float>::lowest();

	// Build the grid: iterate over sorted Y (rows), then sorted X (columns)
	for (int row = 0; row < numRows; ++row) {
		QSurfaceDataRow dataRow;
		dataRow.resize(numCols);
		double yVal = sortedY[row];

		for (int col = 0; col < numCols; ++col) {
			double xVal = sortedX[col];
			double zVal = dataMap.value(qMakePair(xVal, yVal), 0.0);

			// Swap y and z for scientific convention (Z vertical)
			dataRow[col] = QSurfaceDataItem(QVector3D(xVal, zVal, yVal));

			minX = std::min(minX, (float)xVal);
			maxX = std::max(maxX, (float)xVal);
			minY = std::min(minY, (float)yVal);
			maxY = std::max(maxY, (float)yVal);
			minZ = std::min(minZ, (float)zVal);
			maxZ = std::max(maxZ, (float)zVal);
		}
		dataArray->append(dataRow);
	}

	auto* series = new QSurface3DSeries();
	series->dataProxy()->resetArray(*dataArray);

	// Apply plot properties to the series
	series->setDrawMode(static_cast<QSurface3DSeries::DrawFlags>(plot->drawMode()));
	series->setShading(plot->flatShading() ? QSurface3DSeries::Shading::Flat : QSurface3DSeries::Shading::Smooth);

	// Apply color or color map based on colorType
	if (plot->colorType() == Surface3DPlot::SingleColor) {
		series->setBaseColor(plot->color());
		series->setColorStyle(QGraphsTheme::ColorStyle::Uniform);
	} else {
		const QString& colorMap = plot->colorMap();
		if (!colorMap.isEmpty()) {
			auto colors = ColorMapsManager::instance()->colors(colorMap);
			if (!colors.isEmpty()) {
				QLinearGradient gradient;
				for (int i = 0; i < colors.size(); ++i) {
					qreal position = static_cast<qreal>(i) / (colors.size() - 1);
					gradient.setColorAt(position, colors[i]);
				}
				series->setBaseGradient(gradient);
				series->setColorStyle(QGraphsTheme::ColorStyle::RangeGradient);
			}
		} else {
			// Fallback to solid color if no color map set
			series->setBaseColor(plot->color());
			series->setColorStyle(QGraphsTheme::ColorStyle::Uniform);
		}
	}

	q->m_surface->addSeries(series);

	// Set axis ranges based on data

	// Only set manual ranges if the axes don't have auto-range enabled
	// Otherwise Qt Graphs will auto-calculate them
	auto axes = q->children<Axis3D>();
	for (auto* axis : axes) {
		if (!axis->autoRange()) {
			if (axis->type() == Axis3D::X) {
				q->m_surface->axisX()->setAutoAdjustRange(false);
				q->m_surface->axisX()->setRange(axis->minRange(), axis->maxRange());
			} else if (axis->type() == Axis3D::Y) {
				q->m_surface->axisZ()->setAutoAdjustRange(false);
				q->m_surface->axisZ()->setRange(axis->minRange(), axis->maxRange());
			} else if (axis->type() == Axis3D::Z) {
				q->m_surface->axisY()->setAutoAdjustRange(false);
				q->m_surface->axisY()->setRange(axis->minRange(), axis->maxRange());
			}
		}
	}

	Q_EMIT q->changed();
}

// ##############################################################################
// ##################  Serialization/Deserialization  ###########################
// ##############################################################################

void Surface3DScenePrivate::saveSpreadsheetConfig(QXmlStreamWriter* writer) const {
	writer->writeStartElement("spreadsheet");
	WRITE_COLUMN(xColumn, xColumn);
	WRITE_COLUMN(yColumn, yColumn);
	WRITE_COLUMN(zColumn, zColumn);
	writer->writeEndElement();
}

void Surface3DScenePrivate::saveMatrixConfig(QXmlStreamWriter* writer) const {
	writer->writeStartElement("matrix");
	writer->writeAttribute("matrixPath", matrix ? matrix->path() : QLatin1String(""));
	writer->writeEndElement();
}

bool Surface3DScenePrivate::loadSpreadsheetConfig(XmlStreamReader* reader) {
	const auto& attribs = reader->attributes();
	QString str;
	Surface3DScenePrivate* d = this;
	READ_COLUMN(xColumn);
	READ_COLUMN(yColumn);
	READ_COLUMN(zColumn);

	return true;
}

bool Surface3DScenePrivate::loadMatrixConfig(XmlStreamReader* reader) {
	const auto& attribs = reader->attributes();
	matrixPath = attribs.value("matrixPath").toString();
	return true;
}
void Surface3DScene::save(QXmlStreamWriter* writer) const {
	Q_D(const Surface3DScene);

	writer->writeStartElement("surface3DScene");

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

	writer->writeStartElement("general");
	writer->writeAttribute("color", d->color.name());
	writer->writeAttribute("sourceType", QString::number(d->sourceType));
	writer->writeAttribute("drawMode", QString::number(d->drawMode));
	writer->writeAttribute("flatShading", QString::number(d->flatShading));
	writer->writeAttribute("smooth", QString::number(d->smooth));
	writer->writeAttribute("xRotation", QString::number(d->xRotation));
	writer->writeAttribute("yRotation", QString::number(d->yRotation));
	writer->writeAttribute("theme", QString::number(d->theme));
	writer->writeAttribute("zoomLevel", QString::number(d->zoomLevel));
	writer->writeAttribute("shadowQuality", QString::number(d->shadowQuality));
	writer->writeEndElement(); // End of "general"

	if (!d->xColumnPath.isEmpty()) {
		writer->writeStartElement("column");
		writer->writeAttribute("path", d->xColumnPath);
		writer->writeEndElement(); // End of "column"
	}

	if (!d->yColumnPath.isEmpty()) {
		writer->writeStartElement("column");
		writer->writeAttribute("path", d->yColumnPath);
		writer->writeEndElement(); // End of "column"
	}

	if (!d->zColumnPath.isEmpty()) {
		writer->writeStartElement("column");
		writer->writeAttribute("path", d->zColumnPath);
		writer->writeEndElement(); // End of "column"
	}

	// Save matrix or spreadsheet config based on sourceType
	if (d->sourceType == Surface3DScene::DataSource::DataSource_Matrix) {
		d->saveMatrixConfig(writer);
	} else if (d->sourceType == Surface3DScene::DataSource::DataSource_Spreadsheet) {
		d->saveSpreadsheetConfig(writer);
	}

	// Save all children (axes and plots)
	for (auto* child : children<AbstractAspect>(ChildIndexFlag::IncludeHidden))
		child->save(writer);

	writer->writeEndElement(); // End of "surface3dplot"
}

bool Surface3DScene::load(XmlStreamReader* reader, bool preview) {
	Q_D(Surface3DScene);

	// Reading basic attributes
	if (!readBasicAttributes(reader))
		return false;

	QXmlStreamAttributes attribs;
	QString str;

	while (!reader->atEnd()) {
		reader->readNext();

		if (reader->isEndElement() && reader->name() == QLatin1String("surface3DScene"))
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

			str = attribs.value(QStringLiteral("sourceType")).toString();
			if (!str.isEmpty())
				d->sourceType = static_cast<Surface3DScene::DataSource>(str.toInt());

			str = attribs.value(QStringLiteral("drawMode")).toString();
			if (!str.isEmpty())
				d->drawMode = static_cast<Surface3DScene::DrawMode>(str.toInt());

			READ_INT_VALUE("flatShading", flatShading, bool)
			READ_INT_VALUE("smooth", smooth, bool)
		} else if (reader->name() == QLatin1String("column")) {
			attribs = reader->attributes();

			str = attribs.value(QStringLiteral("path")).toString();
			if (attribs.hasAttribute("xColumn"))
				d->xColumnPath = str;
			else if (attribs.hasAttribute("yColumn"))
				d->yColumnPath = str;
			else if (attribs.hasAttribute("zColumn"))
				d->zColumnPath = str;
		} else if (reader->name() == QLatin1String("matrix")) {
			if (!d->loadMatrixConfig(reader))
				return false;
		} else if (reader->name() == QLatin1String("spreadsheet")) {
			if (!d->loadSpreadsheetConfig(reader))
				return false;
		} else if (!preview && reader->name() == QLatin1String("axis3d")) {
			auto* axis = new Axis3D(QString(), Axis3D::X);
			if (axis->load(reader, preview))
				addChildFast(axis);
			else {
				delete axis;
				return false;
			}
		} else if (reader->name() == QLatin1String("surface3DPlot")) {
			auto* plot = new Surface3DPlot(QString());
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

	// Set up dataColumns if needed
	// d->dataColumns.resize(d->columnPaths.size());  // Adjust based on your implementation

	// Connect axes after all children are loaded
	finalizeLoad();

	return true;
}

// ##############################################################################
// ######################### Context Menu  ######################################
// ##############################################################################

void Surface3DScene::initMenus() {
	m_addNewMenu = new QMenu(i18n("Add New"));
	m_addNewMenu->setIcon(QIcon::fromTheme(QStringLiteral("list-add")));

	auto* action = new QAction(QIcon::fromTheme(QStringLiteral("labplot-3d-plot")), i18n("3D Surface"), this);
	connect(action, &QAction::triggered, this, &Surface3DScene::addPlot);
	m_addNewMenu->addAction(action);

	m_menusInitialized = true;
}

QMenu* Surface3DScene::createContextMenu() {
	if (!m_menusInitialized)
		initMenus();

	QMenu* menu = WorksheetElement::createContextMenu();
	QAction* visibilityAction = this->visibilityAction();

	menu->insertMenu(visibilityAction, m_addNewMenu);
	menu->insertSeparator(visibilityAction);

	return menu;
}

void Surface3DScene::addPlot() {
	auto* plot = new Surface3DPlot(i18n("Surface Plot"));
	addChild(plot);
}
