/***************************************************************************
	File                 : Axis3D.cpp
	Project              : LabPlot
	Description          : 3D Axis
	--------------------------------------------------------------------
	SPDX-FileCopyrightText: 2025-2026 Alexander Semke <alexander.semke@web.de>
	SPDX-FileCopyrightText: 2025 Kuntal Bar <barkuntal6@gmail.com>
	SPDX-License-Identifier: GPL-2.0-or-later
***************************************************************************/

#include "Axis3D.h"
#include "backend/lib/XmlStreamReader.h"
#include "backend/lib/commandtemplates.h"
#include "backend/lib/macros.h"
#include "backend/worksheet/plots/3d/Axis3DPrivate.h"

#include <QXmlStreamWriter>
#include <QtGraphs/QCategory3DAxis>
#include <QtGraphs/QValue3DAxis>

class Axis3DPrivate;
Axis3D::Axis3D(QString name, Type type, AxisType axisType)
	: AbstractAspect(name, AspectType::Axis3D)
	, m_axis(axisType == Category ? static_cast<QAbstract3DAxis*>(new QCategory3DAxis()) : static_cast<QAbstract3DAxis*>(new QValue3DAxis()))
	, d_ptr(new Axis3DPrivate(this)) {
	Q_D(Axis3D);
	d->axisType = axisType;
	setType(type);
	m_axis->setTitleVisible(true);
	if (type == Axis3D::Type::X)
		m_axis->setTitle(QLatin1String("X"));
	if (type == Axis3D::Type::Y)
		m_axis->setTitle(QLatin1String("Y"));
	if (type == Axis3D::Type::Z)
		m_axis->setTitle(QLatin1String("Z"));

	// Connect to Qt Graphs axis signals to sync auto-calculated ranges back to our object
	// Only for value axes - category axes don't have numeric ranges
	if (auto* valueAxis = this->valueAxis()) {
		connect(valueAxis, &QValue3DAxis::minChanged, this, [this](float min) {
			Q_D(Axis3D);
			if (d->autoRange && d->minRange != min) {
				d->minRange = min;
				Q_EMIT minRangeChanged(min);
			}
		});
		connect(valueAxis, &QValue3DAxis::maxChanged, this, [this](float max) {
			Q_D(Axis3D);
			if (d->autoRange && d->maxRange != max) {
				d->maxRange = max;
				Q_EMIT maxRangeChanged(max);
			}
		});
	}
}

QValue3DAxis* Axis3D::valueAxis() const {
	return qobject_cast<QValue3DAxis*>(m_axis);
}

QCategory3DAxis* Axis3D::categoryAxis() const {
	return qobject_cast<QCategory3DAxis*>(m_axis);
}

void Axis3D::setRange(float min, float max) {
	setMinRange(min);
	setMaxRange(max);
}
void Axis3D::save(QXmlStreamWriter* writer) const {
	Q_D(const Axis3D);

	writer->writeStartElement(QStringLiteral("axis3d"));
	writeBasicAttributes(writer);

	writer->writeStartElement(QStringLiteral("general"));
	writer->writeAttribute(QStringLiteral("axisType"), QString::number(d->axisType));
	writer->writeAttribute(QStringLiteral("type"), QString::number(d->type));
	writer->writeAttribute(QStringLiteral("title"), d->title);
	writer->writeAttribute(QStringLiteral("titleVisible"), QString::number(d->titleVisible));
	writer->writeAttribute(QStringLiteral("titleFixed"), QString::number(d->titleFixed));
	writer->writeAttribute(QStringLiteral("titleOffset"), QString::number(d->titleOffset));
	writer->writeAttribute(QStringLiteral("labelsVisible"), QString::number(d->labelsVisible));
	writer->writeAttribute(QStringLiteral("labelAutoAngle"), QString::number(d->labelAutoAngle));
	writer->writeAttribute(QStringLiteral("reversed"), QString::number(d->reversed));
	writer->writeAttribute(QStringLiteral("minRange"), QString::number(d->minRange));
	writer->writeAttribute(QStringLiteral("maxRange"), QString::number(d->maxRange));
	writer->writeAttribute(QStringLiteral("autoRange"), QString::number(d->autoRange));
	writer->writeAttribute(QStringLiteral("segmentCount"), QString::number(d->segmentCount));
	writer->writeAttribute(QStringLiteral("subSegmentCount"), QString::number(d->subSegmentCount));
	writer->writeEndElement();

	writer->writeEndElement();
}

bool Axis3D::load(XmlStreamReader* reader, bool /* preview */) {
	Q_D(Axis3D);

	if (!readBasicAttributes(reader))
		return false;

	QXmlStreamAttributes attribs;
	QString str;

	while (!reader->atEnd()) {
		reader->readNext();
		if (reader->isEndElement() && reader->name() == QLatin1String("axis3d"))
			break;

		if (!reader->isStartElement())
			continue;

		if (reader->name() == QLatin1String("general")) {
			attribs = reader->attributes();

			str = attribs.value(QStringLiteral("axisType")).toString();
			if (!str.isEmpty())
				d->axisType = static_cast<Axis3D::AxisType>(str.toInt());

			str = attribs.value(QStringLiteral("type")).toString();
			if (!str.isEmpty())
				d->type = static_cast<Axis3D::Type>(str.toInt());

			READ_STRING_VALUE("title", title);

			READ_INT_VALUE("titleVisible", titleVisible, bool);
			READ_INT_VALUE("titleFixed", titleFixed, bool);
			READ_DOUBLE_VALUE("titleOffset", titleOffset);
			READ_INT_VALUE("labelsVisible", labelsVisible, bool);
			READ_DOUBLE_VALUE("labelAutoAngle", labelAutoAngle);
			READ_INT_VALUE("reversed", reversed, bool);

			str = attribs.value(QStringLiteral("minRange")).toString();
			if (!str.isEmpty())
				d->minRange = str.toFloat();

			str = attribs.value(QStringLiteral("maxRange")).toString();
			if (!str.isEmpty())
				d->maxRange = str.toFloat();

			str = attribs.value(QStringLiteral("autoRange")).toString();
			if (!str.isEmpty())
				d->autoRange = str.toInt();

			str = attribs.value(QStringLiteral("segmentCount")).toString();
			if (!str.isEmpty())
				d->segmentCount = str.toInt();

			str = attribs.value(QStringLiteral("subSegmentCount")).toString();
			if (!str.isEmpty())
				d->subSegmentCount = str.toInt();
		}
	}

	return true;
}

void Axis3D::applyProperties() {
	Q_D(Axis3D);
	d->updateTitle();
	d->updateTitleVisible();
	d->updateTitleFixed();
	d->updateTitleOffset();
	d->updateLabelsVisible();
	d->updateLabelAutoAngle();
	d->updateReversed();
	d->updateSegmentCount();
	d->updateSubSegmentCount();
	d->updateFormat();
	d->updateAutoRange();
	// Only set manual ranges when autoRange is false
	if (!d->autoRange) {
		d->updateMinRange();
		d->updateMaxRange();
	}
}

// ##############################################################################
// ##########################  getter methods  ##################################
// ##############################################################################

BASIC_SHARED_D_READER_IMPL(Axis3D, Axis3D::Format, axisFormat, axisFormat);
BASIC_SHARED_D_READER_IMPL(Axis3D, QString, title, title);
BASIC_SHARED_D_READER_IMPL(Axis3D, bool, titleVisible, titleVisible);
BASIC_SHARED_D_READER_IMPL(Axis3D, bool, titleFixed, titleFixed);
BASIC_SHARED_D_READER_IMPL(Axis3D, float, titleOffset, titleOffset);
BASIC_SHARED_D_READER_IMPL(Axis3D, bool, labelsVisible, labelsVisible);
BASIC_SHARED_D_READER_IMPL(Axis3D, float, labelAutoAngle, labelAutoAngle);
BASIC_SHARED_D_READER_IMPL(Axis3D, bool, reversed, reversed);
BASIC_SHARED_D_READER_IMPL(Axis3D, float, minRange, minRange);
BASIC_SHARED_D_READER_IMPL(Axis3D, float, maxRange, maxRange);
BASIC_SHARED_D_READER_IMPL(Axis3D, bool, autoRange, autoRange);
BASIC_SHARED_D_READER_IMPL(Axis3D, qsizetype, subSegmentCount, subSegmentCount);
BASIC_SHARED_D_READER_IMPL(Axis3D, qsizetype, segmentCount, segmentCount);
BASIC_SHARED_D_READER_IMPL(Axis3D, Axis3D::Type, type, type);
BASIC_SHARED_D_READER_IMPL(Axis3D, Axis3D::AxisType, axisType, axisType);

// ##############################################################################
// #################  setter methods and undo commands ##########################
// ##############################################################################
void Axis3D::setType(Axis3D::Type type) {
	Q_D(Axis3D);
	if (d->type != type)
		d->type = type;
}
STD_SETTER_CMD_IMPL_F_S(Axis3D, SetTitle, QString, title, updateTitle)
void Axis3D::setTitle(QString title) {
	Q_D(Axis3D);
	if (title != d->title)
		exec(new Axis3DSetTitleCmd(d, title, ki18n("%1: Axis3D title changed")));
}
STD_SETTER_CMD_IMPL_F_S(Axis3D, SetTitleVisible, bool, titleVisible, updateTitleVisible)
void Axis3D::setTitleVisible(bool visible) {
	Q_D(Axis3D);
	if (visible != d->titleVisible)
		exec(new Axis3DSetTitleVisibleCmd(d, visible, ki18n("%1: Axis3D title visibility changed")));
}
STD_SETTER_CMD_IMPL_F_S(Axis3D, SetTitleFixed, bool, titleFixed, updateTitleFixed)
void Axis3D::setTitleFixed(bool fixed) {
	Q_D(Axis3D);
	if (fixed != d->titleFixed)
		exec(new Axis3DSetTitleFixedCmd(d, fixed, ki18n("%1: Axis3D title fixed changed")));
}
STD_SETTER_CMD_IMPL_F_S(Axis3D, SetTitleOffset, float, titleOffset, updateTitleOffset)
void Axis3D::setTitleOffset(float offset) {
	Q_D(Axis3D);
	if (offset != d->titleOffset)
		exec(new Axis3DSetTitleOffsetCmd(d, offset, ki18n("%1: Axis3D title offset changed")));
}
STD_SETTER_CMD_IMPL_F_S(Axis3D, SetLabelsVisible, bool, labelsVisible, updateLabelsVisible)
void Axis3D::setLabelsVisible(bool visible) {
	Q_D(Axis3D);
	if (visible != d->labelsVisible)
		exec(new Axis3DSetLabelsVisibleCmd(d, visible, ki18n("%1: Axis3D labels visibility changed")));
}
STD_SETTER_CMD_IMPL_F_S(Axis3D, SetLabelAutoAngle, float, labelAutoAngle, updateLabelAutoAngle)
void Axis3D::setLabelAutoAngle(float angle) {
	Q_D(Axis3D);
	if (angle != d->labelAutoAngle)
		exec(new Axis3DSetLabelAutoAngleCmd(d, angle, ki18n("%1: Axis3D label auto angle changed")));
}
STD_SETTER_CMD_IMPL_F_S(Axis3D, SetReversed, bool, reversed, updateReversed)
void Axis3D::setReversed(bool reversed) {
	Q_D(Axis3D);
	if (reversed != d->reversed)
		exec(new Axis3DSetReversedCmd(d, reversed, ki18n("%1: Axis3D reversed changed")));
}
STD_SETTER_CMD_IMPL_F_S(Axis3D, SetMaxRange, float, maxRange, updateMaxRange)
void Axis3D::setMaxRange(float max) {
	Q_D(Axis3D);
	if (max != d->maxRange)
		exec(new Axis3DSetMaxRangeCmd(d, max, ki18n("%1: Axis3D max range changed")));
}
STD_SETTER_CMD_IMPL_F_S(Axis3D, SetMinRange, float, minRange, updateMinRange)
void Axis3D::setMinRange(float min) {
	Q_D(Axis3D);
	if (min != d->minRange)
		exec(new Axis3DSetMinRangeCmd(d, min, ki18n("%1: Axis3D min range changed")));
}
STD_SETTER_CMD_IMPL_F_S(Axis3D, SetAutoRange, bool, autoRange, updateAutoRange)
void Axis3D::setAutoRange(bool enabled) {
	Q_D(Axis3D);
	if (enabled != d->autoRange)
		exec(new Axis3DSetAutoRangeCmd(d, enabled, ki18n("%1: Axis3D auto range changed")));
}
STD_SETTER_CMD_IMPL_F_S(Axis3D, SetSegmentCount, qsizetype, segmentCount, updateSegmentCount)
void Axis3D::setSegmentCount(qsizetype count) {
	Q_D(Axis3D);
	if (count != d->segmentCount)
		exec(new Axis3DSetSegmentCountCmd(d, count, ki18n("%1 Axis3D segment count changed")));
}

STD_SETTER_CMD_IMPL_F_S(Axis3D, SetSubSegmentCount, qsizetype, subSegmentCount, updateSubSegmentCount)
void Axis3D::setSubSegmentCount(qsizetype count) {
	Q_D(Axis3D);
	if (count != d->subSegmentCount)
		exec(new Axis3DSetSubSegmentCountCmd(d, count, ki18n("%1 Axis3D sub segment count changed")));
}
STD_SETTER_CMD_IMPL_F_S(Axis3D, SetFormat, Axis3D::Format, axisFormat, updateFormat)
void Axis3D::setAxisFormat(Axis3D::Format format) {
	Q_D(Axis3D);
	if (format != d->axisFormat)
		exec(new Axis3DSetFormatCmd(d, format, ki18n("%1: Axis3D format Changed")));
}
// #####################################################################
// ################### Private implementation ##########################
// #####################################################################
Axis3DPrivate::Axis3DPrivate(Axis3D* owner)
	: q(owner)
	, axisFormat(Axis3D::Format_Decimal)
	, minRange(0)
	, maxRange(5)
	, segmentCount(10)
	, subSegmentCount(10)
	, titleVisible(true)
	, titleFixed(true)
	, titleOffset(0.0f)
	, labelsVisible(true)
	, labelAutoAngle(0.0f)
	, reversed(false) {
}
QString Axis3DPrivate::formatToString(Axis3D::Format format) {
	switch (format) {
	case Axis3D::Format_Decimal:
		return QStringLiteral("%.2f"); // Decimal format with 2 decimal places
	case Axis3D::Format_Scientific:
		return QStringLiteral("%.1e"); // Scientific notation with 1 decimal place
	case Axis3D::Format_PowerOf10:
		return QStringLiteral("10^%.2f"); // Custom format for Power of 10 (may need special handling)
	case Axis3D::Format_PowerOf2:
		return QStringLiteral("2^%.2f"); // Custom format for Power of 2 (may need special handling)
	case Axis3D::Format_PowerOfE:
		return QStringLiteral("e^%.2f"); // Custom format for Power of E (may need special handling)
	case Axis3D::Format_MultiplierOfPi:
		return QStringLiteral("%.2fPi"); // Custom format for Pi (may need special handling)
	default:
		return QStringLiteral("%.2f"); // Default to Decimal format
	}
}
QString Axis3DPrivate::name() const {
	return q->parentAspect()->name();
}

void Axis3DPrivate::updateTitle() {
	q->m_axis->setTitle(title);
	WorksheetElement* element = static_cast<WorksheetElement*>(q->parentAspect());
	if (element)
		element->changed();
}

void Axis3DPrivate::updateTitleVisible() {
	q->m_axis->setTitleVisible(titleVisible);
	WorksheetElement* element = static_cast<WorksheetElement*>(q->parentAspect());
	if (element)
		element->changed();
}

void Axis3DPrivate::updateTitleFixed() {
	q->m_axis->setTitleFixed(titleFixed);
	WorksheetElement* element = static_cast<WorksheetElement*>(q->parentAspect());
	if (element)
		element->changed();
}

void Axis3DPrivate::updateTitleOffset() {
	q->m_axis->setTitleOffset(titleOffset);
	WorksheetElement* element = static_cast<WorksheetElement*>(q->parentAspect());
	if (element)
		element->changed();
}

void Axis3DPrivate::updateLabelsVisible() {
	q->m_axis->setLabelsVisible(labelsVisible);
	WorksheetElement* element = static_cast<WorksheetElement*>(q->parentAspect());
	if (element)
		element->changed();
}

void Axis3DPrivate::updateLabelAutoAngle() {
	q->m_axis->setLabelAutoAngle(labelAutoAngle);
	WorksheetElement* element = static_cast<WorksheetElement*>(q->parentAspect());
	if (element)
		element->changed();
}

void Axis3DPrivate::updateReversed() {
	if (auto* valueAxis = q->valueAxis()) {
		valueAxis->setReversed(reversed);
		WorksheetElement* element = static_cast<WorksheetElement*>(q->parentAspect());
		if (element)
			element->changed();
	}
}

void Axis3DPrivate::updateMaxRange() {
	if (auto* valueAxis = q->valueAxis()) {
		valueAxis->setMax(maxRange);
		WorksheetElement* element = static_cast<WorksheetElement*>(q->parentAspect());
		if (element)
			element->changed();
	}
}

void Axis3DPrivate::updateMinRange() {
	if (auto* valueAxis = q->valueAxis()) {
		valueAxis->setMin(minRange);
		WorksheetElement* element = static_cast<WorksheetElement*>(q->parentAspect());
		if (element)
			element->changed();
	}
}

void Axis3DPrivate::updateAutoRange() {
	q->m_axis->setAutoAdjustRange(autoRange);
	WorksheetElement* element = static_cast<WorksheetElement*>(q->parentAspect());
	if (element)
		element->changed();
	Q_EMIT q->autoRangeChanged(autoRange);
}

void Axis3DPrivate::updateSegmentCount() {
	if (auto* valueAxis = q->valueAxis()) {
		valueAxis->setSegmentCount(static_cast<int>(segmentCount));
		WorksheetElement* element = static_cast<WorksheetElement*>(q->parentAspect());
		if (element)
			element->changed();
	}
}

void Axis3DPrivate::updateSubSegmentCount() {
	if (auto* valueAxis = q->valueAxis()) {
		valueAxis->setSubSegmentCount(static_cast<int>(subSegmentCount));
		WorksheetElement* element = static_cast<WorksheetElement*>(q->parentAspect());
		if (element)
			element->changed();
	}
}

void Axis3DPrivate::updateFormat() {
	if (auto* valueAxis = q->valueAxis()) {
		valueAxis->setLabelFormat(formatToString(axisFormat));
		WorksheetElement* element = static_cast<WorksheetElement*>(q->parentAspect());
		if (element)
			element->changed();
	}
}
