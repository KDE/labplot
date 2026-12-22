#include "Surface3DPlot.h"
#include "Surface3DPlotPrivate.h"
#include "backend/core/AbstractColumn.h"
#include "backend/matrix/Matrix.h"

#include <KConfig>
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
BASIC_D_READER_IMPL(Surface3DPlot, bool, flatShading, flatShading)
BASIC_D_READER_IMPL(Surface3DPlot, bool, smooth, smooth)
BASIC_D_READER_IMPL(Surface3DPlot, QColor, color, color)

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

void Surface3DPlot::setDrawMode(DrawMode mode) {
	Q_D(Surface3DPlot);
	if (d->drawMode != mode) {
		d->drawMode = mode;
		Q_EMIT drawModeChanged(mode);
	}
}

void Surface3DPlot::setDataSource(DataSource source) {
	Q_D(Surface3DPlot);
	if (d->dataSource != source) {
		d->dataSource = source;
		Q_EMIT sourceTypeChanged(source);
	}
}

void Surface3DPlot::setFlatShading(bool enable) {
	Q_D(Surface3DPlot);
	if (d->flatShading != enable) {
		d->flatShading = enable;
		Q_EMIT flatShadingChanged(enable);
	}
}

void Surface3DPlot::setSmooth(bool enable) {
	Q_D(Surface3DPlot);
	if (d->smooth != enable) {
		d->smooth = enable;
		Q_EMIT smoothChanged(enable);
	}
}

void Surface3DPlot::setColor(QColor color) {
	Q_D(Surface3DPlot);
	if (d->color != color) {
		d->color = color;
		Q_EMIT colorChanged(color);
	}
}

void Surface3DPlot::setXColumn(const AbstractColumn* column) {
	Q_D(Surface3DPlot);
	if (d->xColumn != column) {
		d->xColumn = column;
		Q_EMIT xColumnChanged(column);
	}
}

void Surface3DPlot::setYColumn(const AbstractColumn* column) {
	Q_D(Surface3DPlot);
	if (d->yColumn != column) {
		d->yColumn = column;
		Q_EMIT yColumnChanged(column);
	}
}

void Surface3DPlot::setZColumn(const AbstractColumn* column) {
	Q_D(Surface3DPlot);
	if (d->zColumn != column) {
		d->zColumn = column;
		Q_EMIT zColumnChanged(column);
	}
}

void Surface3DPlot::setMatrix(const Matrix* matrix) {
	Q_D(Surface3DPlot);
	if (d->matrix != matrix) {
		d->matrix = matrix;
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
	writer->writeAttribute("dataSource", QString::number(static_cast<int>(d->dataSource)));
	writer->writeAttribute("drawMode", QString::number(static_cast<int>(d->drawMode)));
	writer->writeAttribute("flatShading", QString::number(d->flatShading));
	writer->writeAttribute("smooth", QString::number(d->smooth));
	writer->writeAttribute("color", d->color.name());

	// Write column paths as attributes
	if (d->xColumn)
		writer->writeAttribute("xColumn", d->xColumn->path());
	if (d->yColumn)
		writer->writeAttribute("yColumn", d->yColumn->path());
	if (d->zColumn)
		writer->writeAttribute("zColumn", d->zColumn->path());

	writer->writeEndElement();

	// TODO: Save matrix reference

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

			str = attribs.value(QStringLiteral("dataSource")).toString();
			if (!str.isEmpty())
				d->dataSource = static_cast<Surface3DPlot::DataSource>(str.toInt());

			str = attribs.value(QStringLiteral("drawMode")).toString();
			if (!str.isEmpty())
				d->drawMode = static_cast<Surface3DPlot::DrawMode>(str.toInt());

			str = attribs.value(QStringLiteral("flatShading")).toString();
			if (!str.isEmpty())
				d->flatShading = str.toInt();

			str = attribs.value(QStringLiteral("smooth")).toString();
			if (!str.isEmpty())
				d->smooth = str.toInt();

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
