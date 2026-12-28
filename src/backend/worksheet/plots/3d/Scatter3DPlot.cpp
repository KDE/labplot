/***************************************************************************
	File                 : Scatter3DPlot.cpp
	Project              : LabPlot
	Description          : 3D Scatter Plot
	--------------------------------------------------------------------
	SPDX-FileCopyrightText: 2026 Alexander Semke <alexander.semke@web.de>
	SPDX-License-Identifier: GPL-2.0-or-later
***************************************************************************/

#include "Scatter3DPlot.h"
#include "Scatter3DPlotPrivate.h"
#include "backend/core/AbstractColumn.h"

#include <QtGraphs/QScatter3DSeries>

#include <KConfig>

Scatter3DPlot::Scatter3DPlot(const QString& name)
	: WorksheetElement(name, new Scatter3DPlotPrivate(this), AspectType::Scatter3DPlot) {
	Q_D(Scatter3DPlot);
	d->series = new QScatter3DSeries();

	// Initialize series with default style
	d->series->setMesh(QAbstract3DSeries::Mesh::Sphere);
	d->series->setItemSize(d->itemSize);
	QColor c = d->color;
	c.setAlphaF(d->opacity);
	d->series->setBaseColor(c);
}

Scatter3DPlot::~Scatter3DPlot() {
	Q_D(Scatter3DPlot);
	delete d->series;
}

Scatter3DPlotPrivate::Scatter3DPlotPrivate(Scatter3DPlot* plot)
	: WorksheetElementPrivate(plot)
	, q(plot) {
}

QScatter3DSeries* Scatter3DPlot::series() const {
	Q_D(const Scatter3DPlot);
	return d->series;
}

// Accessor implementations
BASIC_D_READER_IMPL(Scatter3DPlot, Scatter3DPlot::PointStyle, pointStyle, pointStyle)
BASIC_D_READER_IMPL(Scatter3DPlot, float, itemSize, itemSize)
BASIC_D_READER_IMPL(Scatter3DPlot, float, opacity, opacity)
BASIC_D_READER_IMPL(Scatter3DPlot, QColor, color, color)

const AbstractColumn* Scatter3DPlot::xColumn() const {
	Q_D(const Scatter3DPlot);
	return d->xColumn;
}

const AbstractColumn* Scatter3DPlot::yColumn() const {
	Q_D(const Scatter3DPlot);
	return d->yColumn;
}

const AbstractColumn* Scatter3DPlot::zColumn() const {
	Q_D(const Scatter3DPlot);
	return d->zColumn;
}

QString Scatter3DPlot::xColumnPath() const {
	Q_D(const Scatter3DPlot);
	return d->xColumnPath;
}

QString Scatter3DPlot::yColumnPath() const {
	Q_D(const Scatter3DPlot);
	return d->yColumnPath;
}

QString Scatter3DPlot::zColumnPath() const {
	Q_D(const Scatter3DPlot);
	return d->zColumnPath;
}

STD_SETTER_CMD_IMPL_F_S(Scatter3DPlot, SetPointStyle, Scatter3DPlot::PointStyle, pointStyle, updatePointStyle)
void Scatter3DPlot::setPointStyle(PointStyle style) {
	Q_D(Scatter3DPlot);
	if (d->pointStyle != style)
		exec(new Scatter3DPlotSetPointStyleCmd(d, style, ki18n("%1: point style changed")));
}

STD_SETTER_CMD_IMPL_F_S(Scatter3DPlot, SetItemSize, float, itemSize, updateItemSize)
void Scatter3DPlot::setItemSize(float size) {
	Q_D(Scatter3DPlot);
	if (d->itemSize != size)
		exec(new Scatter3DPlotSetItemSizeCmd(d, size, ki18n("%1: item size changed")));
}

STD_SETTER_CMD_IMPL_F_S(Scatter3DPlot, SetOpacity, float, opacity, updateOpacity)
void Scatter3DPlot::setOpacity(float opacity) {
	Q_D(Scatter3DPlot);
	if (d->opacity != opacity)
		exec(new Scatter3DPlotSetOpacityCmd(d, opacity, ki18n("%1: opacity changed")));
}

STD_SETTER_CMD_IMPL_F_S(Scatter3DPlot, SetColor, QColor, color, updateColor)
void Scatter3DPlot::setColor(QColor color) {
	Q_D(Scatter3DPlot);
	if (d->color != color)
		exec(new Scatter3DPlotSetColorCmd(d, color, ki18n("%1: color changed")));
}

void Scatter3DPlot::setXColumn(const AbstractColumn* column) {
	Q_D(Scatter3DPlot);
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

void Scatter3DPlot::setYColumn(const AbstractColumn* column) {
	Q_D(Scatter3DPlot);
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

void Scatter3DPlot::setZColumn(const AbstractColumn* column) {
	Q_D(Scatter3DPlot);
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

void Scatter3DPlot::loadThemeConfig(const KConfig& config) {
	Q_UNUSED(config)
}

void Scatter3DPlot::saveThemeConfig(const KConfig& config) {
	Q_UNUSED(config)
}

void Scatter3DPlot::handleResize(double horizontalRatio, double verticalRatio, bool pageResize) {
	Q_UNUSED(horizontalRatio)
	Q_UNUSED(verticalRatio)
	Q_UNUSED(pageResize)
}

void Scatter3DPlot::retransform() {
	Q_D(Scatter3DPlot);

	const AbstractColumn* xCol = d->xColumn;
	const AbstractColumn* yCol = d->yColumn;
	const AbstractColumn* zCol = d->zColumn;

	if (!xCol || !yCol || !zCol)
		return;

	const int numPoints = std::min(xCol->availableRowCount(), std::min(yCol->availableRowCount(), zCol->availableRowCount()));

	QScatterDataArray* data = new QScatterDataArray;
	if (numPoints == 0) {
		// Clear the plot when there's no data
		d->series->dataProxy()->resetArray(*data);
		return;
	}

	data->resize(numPoints);

	QScatterDataItem* ptrToDataArray = &data->first();
	for (int i = 0; i < numPoints; ++i) {
		const float x = static_cast<float>(xCol->valueAt(i));
		const float y = static_cast<float>(yCol->valueAt(i));
		const float z = static_cast<float>(zCol->valueAt(i));

		// Qt Graphs: X=horizontal, Y=vertical, Z=depth
		// Scientific: X=horizontal, Y=depth, Z=vertical
		// So we swap y and z in the data
		ptrToDataArray->setPosition(QVector3D(x, z, y)); // (x, z_data→Y_axis, y_data→Z_axis)
		++ptrToDataArray;
	}

	d->series->dataProxy()->resetArray(*data);
}

void Scatter3DPlotPrivate::updatePointStyle() {
	switch (pointStyle) {
	case Scatter3DPlot::Sphere:
		series->setMesh(QAbstract3DSeries::Mesh::Sphere);
		break;
	case Scatter3DPlot::Cube:
		series->setMesh(QAbstract3DSeries::Mesh::Cube);
		break;
	case Scatter3DPlot::Cone:
		series->setMesh(QAbstract3DSeries::Mesh::Cone);
		break;
	case Scatter3DPlot::Pyramid:
		series->setMesh(QAbstract3DSeries::Mesh::Pyramid);
		break;
	}
	Q_EMIT q->pointStyleChanged(pointStyle);
}

void Scatter3DPlotPrivate::updateItemSize() {
	series->setItemSize(itemSize);
	Q_EMIT q->itemSizeChanged(itemSize);
}

void Scatter3DPlotPrivate::updateOpacity() {
	// Apply opacity to color's alpha channel
	QColor c = color;
	c.setAlphaF(opacity);
	series->setBaseColor(c);
	Q_EMIT q->opacityChanged(opacity);
}

void Scatter3DPlotPrivate::updateColor() {
	// Apply with current opacity
	QColor c = color;
	c.setAlphaF(opacity);
	series->setBaseColor(c);
	Q_EMIT q->colorChanged(color);
}

void Scatter3DPlot::save(QXmlStreamWriter* writer) const {
	Q_D(const Scatter3DPlot);

	writer->writeStartElement("scatter3DPlot");
	writeBasicAttributes(writer);

	writer->writeStartElement("general");
	writer->writeAttribute("visible", QString::number(d->isVisible()));
	writer->writeAttribute("pointStyle", QString::number(static_cast<int>(d->pointStyle)));
	writer->writeAttribute("itemSize", QString::number(d->itemSize));
	writer->writeAttribute("opacity", QString::number(d->opacity));
	writer->writeAttribute("color", d->color.name());

	// Write column paths as attributes
	if (d->xColumn)
		writer->writeAttribute("xColumn", d->xColumn->path());
	if (d->yColumn)
		writer->writeAttribute("yColumn", d->yColumn->path());
	if (d->zColumn)
		writer->writeAttribute("zColumn", d->zColumn->path());

	writer->writeEndElement();

	writer->writeEndElement();
}

bool Scatter3DPlot::load(XmlStreamReader* reader, bool /* preview */) {
	Q_D(Scatter3DPlot);

	if (!readBasicAttributes(reader))
		return false;

	QXmlStreamAttributes attribs;
	QString str;

	while (!reader->atEnd()) {
		reader->readNext();
		if (reader->isEndElement() && reader->name() == QLatin1String("scatter3DPlot"))
			break;

		if (!reader->isStartElement())
			continue;

		if (reader->name() == QLatin1String("general")) {
			attribs = reader->attributes();

			str = attribs.value(QStringLiteral("visible")).toString();
			if (!str.isEmpty())
				d->setVisible(str.toInt());

			str = attribs.value(QStringLiteral("pointStyle")).toString();
			if (!str.isEmpty())
				d->pointStyle = static_cast<Scatter3DPlot::PointStyle>(str.toInt());

			str = attribs.value(QStringLiteral("itemSize")).toString();
			if (!str.isEmpty())
				d->itemSize = str.toFloat();

			str = attribs.value(QStringLiteral("opacity")).toString();
			if (!str.isEmpty())
				d->opacity = str.toFloat();

			str = attribs.value(QStringLiteral("color")).toString();
			if (!str.isEmpty())
				d->color.setNamedColor(str);

			// Read column paths - will be resolved by Project.cpp
			d->xColumnPath = attribs.value(QStringLiteral("xColumn")).toString();
			d->yColumnPath = attribs.value(QStringLiteral("yColumn")).toString();
			d->zColumnPath = attribs.value(QStringLiteral("zColumn")).toString();
		}
	}

	// Apply loaded properties to series
	switch (d->pointStyle) {
	case Sphere:
		d->series->setMesh(QAbstract3DSeries::Mesh::Sphere);
		break;
	case Cube:
		d->series->setMesh(QAbstract3DSeries::Mesh::Cube);
		break;
	case Cone:
		d->series->setMesh(QAbstract3DSeries::Mesh::Cone);
		break;
	case Pyramid:
		d->series->setMesh(QAbstract3DSeries::Mesh::Pyramid);
		break;
	}
	d->series->setItemSize(d->itemSize);
	QColor c = d->color;
	c.setAlphaF(d->opacity);
	d->series->setBaseColor(c);

	return true;
}
