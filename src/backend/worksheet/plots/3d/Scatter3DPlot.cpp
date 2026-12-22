#include "Scatter3DPlot.h"
#include "Scatter3DPlotPrivate.h"
#include "backend/core/AbstractColumn.h"

#include <KConfig>
#include <QtGraphs/QScatter3DSeries>

Scatter3DPlot::Scatter3DPlot(const QString& name)
	: WorksheetElement(name, new Scatter3DPlotPrivate(this), AspectType::Scatter3DPlot) {
	Q_D(Scatter3DPlot);
	d->series = new QScatter3DSeries();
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

void Scatter3DPlot::setPointStyle(PointStyle style) {
	Q_D(Scatter3DPlot);
	if (d->pointStyle != style) {
		d->pointStyle = style;
		Q_EMIT pointStyleChanged(style);
	}
}

void Scatter3DPlot::setColor(QColor color) {
	Q_D(Scatter3DPlot);
	if (d->color != color) {
		d->color = color;
		Q_EMIT colorChanged(color);
	}
}

void Scatter3DPlot::setXColumn(const AbstractColumn* column) {
	Q_D(Scatter3DPlot);
	if (d->xColumn != column) {
		d->xColumn = column;
		Q_EMIT xColumnChanged(column);
	}
}

void Scatter3DPlot::setYColumn(const AbstractColumn* column) {
	Q_D(Scatter3DPlot);
	if (d->yColumn != column) {
		d->yColumn = column;
		Q_EMIT yColumnChanged(column);
	}
}

void Scatter3DPlot::setZColumn(const AbstractColumn* column) {
	Q_D(Scatter3DPlot);
	if (d->zColumn != column) {
		d->zColumn = column;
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
}

void Scatter3DPlot::save(QXmlStreamWriter* writer) const {
	Q_D(const Scatter3DPlot);

	writer->writeStartElement("scatter3DPlot");
	writeBasicAttributes(writer);

	writer->writeStartElement("general");
	writer->writeAttribute("pointStyle", QString::number(static_cast<int>(d->pointStyle)));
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

bool Scatter3DPlot::load(XmlStreamReader* reader, bool preview) {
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

			str = attribs.value(QStringLiteral("pointStyle")).toString();
			if (!str.isEmpty())
				d->pointStyle = static_cast<Scatter3DPlot::PointStyle>(str.toInt());

			str = attribs.value(QStringLiteral("color")).toString();
			if (!str.isEmpty())
				d->color.setNamedColor(str);

			// Read column paths - will be resolved by Project.cpp
			d->xColumnPath = attribs.value(QStringLiteral("xColumn")).toString();
			d->yColumnPath = attribs.value(QStringLiteral("yColumn")).toString();
			d->zColumnPath = attribs.value(QStringLiteral("zColumn")).toString();
		}
	}

	return true;
}
