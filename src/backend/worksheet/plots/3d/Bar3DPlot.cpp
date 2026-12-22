#include "Bar3DPlot.h"
#include "Bar3DPlotPrivate.h"
#include "backend/core/AbstractColumn.h"

#include <KConfig>
#include <QtGraphs/QBar3DSeries>

Bar3DPlot::Bar3DPlot(const QString& name)
	: WorksheetElement(name, new Bar3DPlotPrivate(this), AspectType::Bar3DPlot) {
	Q_D(Bar3DPlot);
	d->series = new QBar3DSeries();
}

Bar3DPlot::~Bar3DPlot() {
	Q_D(Bar3DPlot);
	delete d->series;
}

Bar3DPlotPrivate::Bar3DPlotPrivate(Bar3DPlot* plot)
	: WorksheetElementPrivate(plot)
	, q(plot) {
}

QBar3DSeries* Bar3DPlot::series() const {
	Q_D(const Bar3DPlot);
	return d->series;
}

// Accessor implementations
BASIC_D_READER_IMPL(Bar3DPlot, QColor, color, color)

void Bar3DPlot::setColor(QColor color) {
	Q_D(Bar3DPlot);
	if (d->color != color) {
		d->color = color;
		Q_EMIT colorChanged(color);
	}
}

QVector<const AbstractColumn*> Bar3DPlot::dataColumns() const {
	Q_D(const Bar3DPlot);
	return d->dataColumns;
}

QVector<QString> Bar3DPlot::dataColumnPaths() const {
	Q_D(const Bar3DPlot);
	QVector<QString> paths;
	for (const auto* column : d->dataColumns) {
		if (column)
			paths << column->path();
		else
			paths << QString();
	}
	return paths;
}

void Bar3DPlot::setDataColumns(const QVector<const AbstractColumn*>& columns) {
	Q_D(Bar3DPlot);
	if (d->dataColumns != columns) {
		d->dataColumns = columns;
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
	writer->writeAttribute("color", d->color.name());
	writer->writeEndElement();

	// Save data columns
	for (const auto& column : d->dataColumns) {
		if (column) {
			writer->writeStartElement("datacolumn");
			writer->writeAttribute("path", column->path());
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
	QVector<QString> columnPaths;

	while (!reader->atEnd()) {
		reader->readNext();
		if (reader->isEndElement() && reader->name() == QLatin1String("bar3DPlot"))
			break;

		if (!reader->isStartElement())
			continue;

		if (reader->name() == QLatin1String("general")) {
			attribs = reader->attributes();

			str = attribs.value(QStringLiteral("color")).toString();
			if (!str.isEmpty())
				d->color.setNamedColor(str);
		} else if (reader->name() == QLatin1String("datacolumn")) {
			attribs = reader->attributes();
			str = attribs.value(QStringLiteral("path")).toString();
			if (!str.isEmpty())
				columnPaths << str;
		}
	}

	d->dataColumns.resize(columnPaths.size());
	// Column paths will be resolved later

	return true;
}
