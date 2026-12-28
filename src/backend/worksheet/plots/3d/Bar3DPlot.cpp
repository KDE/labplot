/***************************************************************************
	File                 : Bar3DPlot.cpp
	Project              : LabPlot
	Description          : 3D Bar Plot
	--------------------------------------------------------------------
	SPDX-FileCopyrightText: 2026 Alexander Semke <alexander.semke@web.de>
	SPDX-License-Identifier: GPL-2.0-or-later
***************************************************************************/

#include "Bar3DPlot.h"
#include "Bar3DPlotPrivate.h"
#include "backend/core/AbstractColumn.h"

#include <KConfig>
#include <QtGraphs/QBar3DSeries>

Bar3DPlot::Bar3DPlot(const QString& name)
	: WorksheetElement(name, new Bar3DPlotPrivate(this), AspectType::Bar3DPlot) {
	// Series are created on-demand per column in recalc
}

Bar3DPlot::~Bar3DPlot() {
	// Don't delete series - Qt parent (m_bar) owns them after addSeries()
}

Bar3DPlotPrivate::Bar3DPlotPrivate(Bar3DPlot* plot)
	: WorksheetElementPrivate(plot)
	, q(plot) {
}

QVector<QBar3DSeries*> Bar3DPlot::seriesList() const {
	Q_D(const Bar3DPlot);
	return d->seriesList;
}

void Bar3DPlot::clearSeriesList() {
	Q_D(Bar3DPlot);
	d->seriesList.clear();
}

void Bar3DPlot::addSeries(QBar3DSeries* series) {
	Q_D(Bar3DPlot);
	d->seriesList.append(series);
}

QVector<QColor> Bar3DPlot::colors() const {
	Q_D(const Bar3DPlot);
	return d->colors;
}

void Bar3DPlot::setColors(const QVector<QColor>& colors) {
	Q_D(Bar3DPlot);
	d->colors = colors;
	// Apply to existing series
	for (int i = 0; i < qMin(d->seriesList.size(), colors.size()); ++i) {
		if (d->seriesList[i])
			d->seriesList[i]->setBaseColor(colors[i]);
	}
}

QVector<const AbstractColumn*> Bar3DPlot::dataColumns() const {
	Q_D(const Bar3DPlot);
	return d->dataColumns;
}

QVector<QString> Bar3DPlot::dataColumnPaths() const {
	Q_D(const Bar3DPlot);
	return d->columnPaths;
}

void Bar3DPlot::setDataColumns(const QVector<const AbstractColumn*>& columns) {
	Q_D(Bar3DPlot);
	if (d->dataColumns != columns) {
		d->dataColumns = columns;
		// Update stored paths for saving
		d->columnPaths.clear();
		for (const auto* col : columns) {
			if (col)
				d->columnPaths << col->path();
			else
				d->columnPaths << QString();
		}
		// Initialize colors if needed
		while (d->colors.size() < columns.size()) {
			// Cycle through some default colors
			static const QVector<QColor> defaultColors = {Qt::blue, Qt::red, Qt::green, Qt::yellow, Qt::cyan, Qt::magenta};
			d->colors << defaultColors[d->colors.size() % defaultColors.size()];
		}
		Q_EMIT dataColumnsChanged(columns);
	}
}

void Bar3DPlot::loadThemeConfig(const KConfig& config) {
	Q_UNUSED(config)
}

void Bar3DPlot::saveThemeConfig(const KConfig& config) {
	Q_UNUSED(config)
}

void Bar3DPlot::handleResize(double horizontalRatio, double verticalRatio, bool pageResize) {
	Q_UNUSED(horizontalRatio)
	Q_UNUSED(verticalRatio)
	Q_UNUSED(pageResize)
}

void Bar3DPlot::retransform() {
}

void Bar3DPlot::save(QXmlStreamWriter* writer) const {
	Q_D(const Bar3DPlot);

	writer->writeStartElement("bar3DPlot");
	writeBasicAttributes(writer);

	writer->writeStartElement("general");
	writer->writeAttribute("visible", QString::number(d->isVisible()));
	writer->writeEndElement();

	// Save data columns with their colors
	for (int i = 0; i < d->dataColumns.size(); ++i) {
		const auto* column = d->dataColumns[i];
		if (column) {
			writer->writeStartElement("datacolumn");
			writer->writeAttribute("path", column->path());
			if (i < d->colors.size())
				writer->writeAttribute("color", d->colors[i].name());
			writer->writeEndElement();
		}
	}

	writer->writeEndElement();
}

bool Bar3DPlot::load(XmlStreamReader* reader, bool preview) {
	Q_D(Bar3DPlot);

	if (!readBasicAttributes(reader))
		return false;

	QXmlStreamAttributes attribs;
	QString str;

	while (!reader->atEnd()) {
		reader->readNext();
		if (reader->isEndElement() && reader->name() == QLatin1String("bar3DPlot"))
			break;

		if (!reader->isStartElement())
			continue;

		if (reader->name() == QLatin1String("general")) {
			attribs = reader->attributes();
			str = attribs.value(QStringLiteral("visible")).toString();
			if (!str.isEmpty())
				d->setVisible(str.toInt());
		} else if (reader->name() == QLatin1String("datacolumn")) {
			attribs = reader->attributes();
			str = attribs.value(QStringLiteral("path")).toString();
			if (!str.isEmpty())
				d->columnPaths << str;

			// Load color for this column
			str = attribs.value(QStringLiteral("color")).toString();
			if (!str.isEmpty()) {
				QColor color;
				color.setNamedColor(str);
				d->colors << color;
			} else {
				// Default color if not saved
				d->colors << Qt::blue;
			}
		}
	}

	d->dataColumns.resize(d->columnPaths.size());
	// Ensure colors vector matches columns size
	while (d->colors.size() < d->columnPaths.size())
		d->colors << Qt::blue;
	// Column pointers will be restored by Project::restorePointers

	return true;
}
