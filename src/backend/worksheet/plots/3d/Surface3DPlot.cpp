/***************************************************************************
	File                 : Surface3DPlot.cpp
	Project              : LabPlot
	Description          : 3D Surface Plot
	--------------------------------------------------------------------
	SPDX-FileCopyrightText: 2026 Alexander Semke <alexander.semke@web.de>
	SPDX-License-Identifier: GPL-2.0-or-later
***************************************************************************/

#include "Surface3DPlot.h"
#include "Surface3DPlotPrivate.h"
#include "backend/core/AbstractColumn.h"
#include "backend/lib/commandtemplates.h"
#include "backend/matrix/Matrix.h"
#include "tools/ColorMapsManager.h"

#include <KConfig>
#include <KLocalizedString>
#include <QtGraphs/QSurface3DSeries>

Surface3DPlot::Surface3DPlot(const QString& name)
	: WorksheetElement(name, new Surface3DPlotPrivate(this), AspectType::Surface3DPlot) {
	Q_D(Surface3DPlot);
	d->series = new QSurface3DSeries();
}

Surface3DPlot::~Surface3DPlot() {
	Q_D(Surface3DPlot);
	delete d->series;
}

Surface3DPlotPrivate::Surface3DPlotPrivate(Surface3DPlot* plot)
	: WorksheetElementPrivate(plot)
	, q(plot) {
}

QSurface3DSeries* Surface3DPlot::series() const {
	Q_D(const Surface3DPlot);
	return d->series;
}

// Accessor implementations
BASIC_D_READER_IMPL(Surface3DPlot, Surface3DPlot::DrawMode, drawMode, drawMode)
BASIC_D_READER_IMPL(Surface3DPlot, Surface3DPlot::DataSource, dataSource, dataSource)
BASIC_D_READER_IMPL(Surface3DPlot, Surface3DPlot::ColorType, colorType, colorType)
BASIC_D_READER_IMPL(Surface3DPlot, bool, flatShading, flatShading)
BASIC_D_READER_IMPL(Surface3DPlot, bool, smooth, smooth)
BASIC_D_READER_IMPL(Surface3DPlot, QColor, color, color)
BASIC_D_READER_IMPL(Surface3DPlot, QString, colorMap, colorMap)

const AbstractColumn* Surface3DPlot::xColumn() const {
	Q_D(const Surface3DPlot);
	return d->xColumn;
}

const AbstractColumn* Surface3DPlot::yColumn() const {
	Q_D(const Surface3DPlot);
	return d->yColumn;
}

const AbstractColumn* Surface3DPlot::zColumn() const {
	Q_D(const Surface3DPlot);
	return d->zColumn;
}

QString Surface3DPlot::xColumnPath() const {
	Q_D(const Surface3DPlot);
	return d->xColumnPath;
}

QString Surface3DPlot::yColumnPath() const {
	Q_D(const Surface3DPlot);
	return d->yColumnPath;
}

QString Surface3DPlot::zColumnPath() const {
	Q_D(const Surface3DPlot);
	return d->zColumnPath;
}

const Matrix* Surface3DPlot::matrix() const {
	Q_D(const Surface3DPlot);
	return d->matrix;
}

QString Surface3DPlot::matrixPath() const {
	Q_D(const Surface3DPlot);
	return d->matrixPath;
}

// Setters with undo/redo support
STD_SETTER_CMD_IMPL_F_S(Surface3DPlot, SetDrawMode, Surface3DPlot::DrawMode, drawMode, updateDrawMode)
void Surface3DPlot::setDrawMode(DrawMode mode) {
	Q_D(Surface3DPlot);
	if (d->drawMode != mode)
		exec(new Surface3DPlotSetDrawModeCmd(d, mode, ki18n("%1: draw mode changed")));
}

STD_SETTER_CMD_IMPL_S(Surface3DPlot, SetColorType, Surface3DPlot::ColorType, colorType)
void Surface3DPlot::setColorType(ColorType type) {
	Q_D(Surface3DPlot);
	if (d->colorType != type)
		exec(new Surface3DPlotSetColorTypeCmd(d, type, ki18n("%1: color type changed")));
}

STD_SETTER_CMD_IMPL_F_S(Surface3DPlot, SetFlatShading, bool, flatShading, updateFlatShading)
void Surface3DPlot::setFlatShading(bool enable) {
	Q_D(Surface3DPlot);
	if (d->flatShading != enable)
		exec(new Surface3DPlotSetFlatShadingCmd(d, enable, ki18n("%1: flat shading changed")));
}

STD_SETTER_CMD_IMPL_F_S(Surface3DPlot, SetSmooth, bool, smooth, updateSmooth)
void Surface3DPlot::setSmooth(bool enable) {
	Q_D(Surface3DPlot);
	if (d->smooth != enable)
		exec(new Surface3DPlotSetSmoothCmd(d, enable, ki18n("%1: smooth changed")));
}

STD_SETTER_CMD_IMPL_F_S(Surface3DPlot, SetColor, QColor, color, updateColor)
void Surface3DPlot::setColor(QColor color) {
	Q_D(Surface3DPlot);
	if (d->color != color)
		exec(new Surface3DPlotSetColorCmd(d, color, ki18n("%1: color changed")));
}

STD_SETTER_CMD_IMPL_F_S(Surface3DPlot, SetColorMap, QString, colorMap, updateColorMap)
void Surface3DPlot::setColorMap(QString name) {
	Q_D(Surface3DPlot);
	if (d->colorMap != name)
		exec(new Surface3DPlotSetColorMapCmd(d, name, ki18n("%1: color map changed")));
}

void Surface3DPlot::setDataSource(DataSource source) {
	Q_D(Surface3DPlot);
	if (d->dataSource != source) {
		d->dataSource = source;
		Q_EMIT sourceTypeChanged(source);
	}
}

void Surface3DPlot::setXColumn(const AbstractColumn* column) {
	Q_D(Surface3DPlot);
	if (d->xColumn != column) {
		if (d->xColumn)
			disconnect(d->xColumn, nullptr, this, nullptr);

		d->xColumn = column;

		if (column)
			connect(column, &AbstractColumn::dataChanged, this, [this]() {
				retransform();
			});

		retransform();
		Q_EMIT xColumnChanged(column);
	}
}

void Surface3DPlot::setYColumn(const AbstractColumn* column) {
	Q_D(Surface3DPlot);
	if (d->yColumn != column) {
		if (d->yColumn)
			disconnect(d->yColumn, nullptr, this, nullptr);

		d->yColumn = column;

		if (column)
			connect(column, &AbstractColumn::dataChanged, this, [this]() {
				retransform();
			});

		retransform();
		Q_EMIT yColumnChanged(column);
	}
}

void Surface3DPlot::setZColumn(const AbstractColumn* column) {
	Q_D(Surface3DPlot);
	if (d->zColumn != column) {
		if (d->zColumn)
			disconnect(d->zColumn, nullptr, this, nullptr);

		d->zColumn = column;

		if (column)
			connect(column, &AbstractColumn::dataChanged, this, [this]() {
				retransform();
			});

		retransform();
		Q_EMIT zColumnChanged(column);
	}
}

void Surface3DPlot::setMatrix(const Matrix* matrix) {
	Q_D(Surface3DPlot);
	if (d->matrix != matrix) {
		if (d->matrix)
			disconnect(d->matrix, nullptr, this, nullptr);

		d->matrix = matrix;

		if (matrix)
			connect(matrix, &Matrix::dataChanged, this, [this]() {
				retransform();
			});

		retransform();
		Q_EMIT matrixChanged(matrix);
	}
}

void Surface3DPlot::loadThemeConfig(const KConfig& config) {
	Q_UNUSED(config)
}

void Surface3DPlot::saveThemeConfig(const KConfig& config) {
	Q_UNUSED(config)
}

void Surface3DPlot::handleResize(double horizontalRatio, double verticalRatio, bool pageResize) {
	Q_UNUSED(horizontalRatio)
	Q_UNUSED(verticalRatio)
	Q_UNUSED(pageResize)
}

void Surface3DPlot::retransform() {
}

void Surface3DPlot::save(QXmlStreamWriter* writer) const {
	Q_D(const Surface3DPlot);

	writer->writeStartElement("surface3DPlot");
	writeBasicAttributes(writer);

	writer->writeStartElement("general");
	writer->writeAttribute("visible", QString::number(d->isVisible()));
	writer->writeAttribute("dataSource", QString::number(static_cast<int>(d->dataSource)));
	writer->writeAttribute("drawMode", QString::number(static_cast<int>(d->drawMode)));
	writer->writeAttribute("colorType", QString::number(static_cast<int>(d->colorType)));
	writer->writeAttribute("flatShading", QString::number(d->flatShading));
	writer->writeAttribute("smooth", QString::number(d->smooth));
	writer->writeAttribute("color", d->color.name());
	writer->writeAttribute("colorMap", d->colorMap);

	// Write column paths as attributes
	if (d->xColumn)
		writer->writeAttribute("xColumn", d->xColumn->path());
	if (d->yColumn)
		writer->writeAttribute("yColumn", d->yColumn->path());
	if (d->zColumn)
		writer->writeAttribute("zColumn", d->zColumn->path());

	// Write matrix path
	if (d->matrix)
		writer->writeAttribute("matrix", d->matrix->path());

	writer->writeEndElement();

	writer->writeEndElement();
}

bool Surface3DPlot::load(XmlStreamReader* reader, bool preview) {
	Q_D(Surface3DPlot);

	if (!readBasicAttributes(reader))
		return false;

	QXmlStreamAttributes attribs;
	QString str;

	while (!reader->atEnd()) {
		reader->readNext();
		if (reader->isEndElement() && reader->name() == QLatin1String("surface3DPlot"))
			break;

		if (!reader->isStartElement())
			continue;

		if (reader->name() == QLatin1String("general")) {
			attribs = reader->attributes();

			str = attribs.value(QStringLiteral("visible")).toString();
			if (!str.isEmpty())
				d->setVisible(str.toInt());

			str = attribs.value(QStringLiteral("dataSource")).toString();
			if (!str.isEmpty())
				d->dataSource = static_cast<Surface3DPlot::DataSource>(str.toInt());

			str = attribs.value(QStringLiteral("drawMode")).toString();
			if (!str.isEmpty())
				d->drawMode = static_cast<Surface3DPlot::DrawMode>(str.toInt());

			str = attribs.value(QStringLiteral("colorType")).toString();
			if (!str.isEmpty())
				d->colorType = static_cast<Surface3DPlot::ColorType>(str.toInt());

			str = attribs.value(QStringLiteral("flatShading")).toString();
			if (!str.isEmpty())
				d->flatShading = str.toInt();

			str = attribs.value(QStringLiteral("smooth")).toString();
			if (!str.isEmpty())
				d->smooth = str.toInt();

			str = attribs.value(QStringLiteral("color")).toString();
			if (!str.isEmpty())
				d->color.setNamedColor(str);

			str = attribs.value(QStringLiteral("colorMap")).toString();
			if (!str.isEmpty())
				d->colorMap = str;

			// Read column paths - will be resolved by Project.cpp
			d->xColumnPath = attribs.value(QStringLiteral("xColumn")).toString();
			d->yColumnPath = attribs.value(QStringLiteral("yColumn")).toString();
			d->zColumnPath = attribs.value(QStringLiteral("zColumn")).toString();

			// Read matrix path - will be resolved by Project.cpp
			d->matrixPath = attribs.value(QStringLiteral("matrix")).toString();
		}
	}

	return true;
}

// ##############################################################################
// ################### Private implementation ##########################
// ##############################################################################

void Surface3DPlotPrivate::updateDrawMode() {
	QSurface3DSeries::DrawFlags flags;
	switch (drawMode) {
	case Surface3DPlot::DrawWireframe:
		flags = QSurface3DSeries::DrawWireframe;
		break;
	case Surface3DPlot::DrawSurface:
		flags = QSurface3DSeries::DrawSurface;
		break;
	case Surface3DPlot::DrawWireframeSurface:
		flags = QSurface3DSeries::DrawWireframe | QSurface3DSeries::DrawSurface;
		break;
	}
	series->setDrawMode(flags);
	Q_EMIT q->drawModeChanged(drawMode);
}

void Surface3DPlotPrivate::updateColor() {
	series->setBaseColor(color);
	Q_EMIT q->colorChanged(color);
}

void Surface3DPlotPrivate::updateColorMap() {
	// If color map is set, use gradient; otherwise use solid color
	if (colorMap.isEmpty()) {
		series->setBaseColor(color);
	} else {
		// Get colors from ColorMapsManager and create gradient
		auto colors = ColorMapsManager::instance()->colors(colorMap);
		if (!colors.isEmpty()) {
			QLinearGradient gradient;
			gradient.setCoordinateMode(QGradient::ObjectMode);

			// Distribute colors evenly across the gradient
			for (int i = 0; i < colors.size(); ++i) {
				qreal position = static_cast<qreal>(i) / (colors.size() - 1);
				gradient.setColorAt(position, colors[i]);
			}

			series->setBaseGradient(gradient);
		}
	}
	Q_EMIT q->colorMapChanged(colorMap);
}

void Surface3DPlotPrivate::updateFlatShading() {
	series->setShading(flatShading ? QSurface3DSeries::Shading::Flat : QSurface3DSeries::Shading::Smooth);
	Q_EMIT q->flatShadingChanged(flatShading);
}

void Surface3DPlotPrivate::updateSmooth() {
	series->setShading(smooth ? QSurface3DSeries::Shading::Smooth : QSurface3DSeries::Shading::Flat);
	Q_EMIT q->smoothChanged(smooth);
}
