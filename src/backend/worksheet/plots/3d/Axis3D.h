/***************************************************************************
	File                 : Axis3D.h
	Project              : LabPlot
	Description          : 3D Axis
	--------------------------------------------------------------------
	SPDX-FileCopyrightText: 2024-2026 Alexander Semke <alexander.semke@web.de>
	SPDX-FileCopyrightText: 2024 Kuntal Bar <barkuntal6@gmail.com>
	SPDX-License-Identifier: GPL-2.0-or-later
***************************************************************************/

#ifndef AXIS3D_H
#define AXIS3D_H

#include "backend/lib/macros.h"
#include <backend/core/AbstractAspect.h>

class QAbstract3DAxis;
class QValue3DAxis;
class QCategory3DAxis;
class Axis3DPrivate;
class AbstractAspect;

class Axis3D : public AbstractAspect {
	Q_OBJECT
public:
	enum Format { Format_Decimal, Format_Scientific, Format_PowerOf10, Format_PowerOf2, Format_PowerOfE, Format_MultiplierOfPi };
	enum Type { X, Y, Z };
	enum AxisType { Value, Category };
	explicit Axis3D(QString name, Axis3D::Type type, Axis3D::AxisType axisType = Value);

	void setRange(float min, float max);
	BASIC_D_ACCESSOR_DECL(float, minRange, MinRange)
	BASIC_D_ACCESSOR_DECL(float, maxRange, MaxRange)
	BASIC_D_ACCESSOR_DECL(bool, autoRange, AutoRange)
	BASIC_D_ACCESSOR_DECL(QString, title, Title)
	BASIC_D_ACCESSOR_DECL(bool, titleVisible, TitleVisible)
	BASIC_D_ACCESSOR_DECL(bool, titleFixed, TitleFixed)
	BASIC_D_ACCESSOR_DECL(float, titleOffset, TitleOffset)
	BASIC_D_ACCESSOR_DECL(bool, labelsVisible, LabelsVisible)
	BASIC_D_ACCESSOR_DECL(float, labelAutoAngle, LabelAutoAngle)
	BASIC_D_ACCESSOR_DECL(bool, reversed, Reversed)
	BASIC_D_ACCESSOR_DECL(qsizetype, segmentCount, SegmentCount)
	BASIC_D_ACCESSOR_DECL(qsizetype, subSegmentCount, SubSegmentCount)
	BASIC_D_ACCESSOR_DECL(Axis3D::Format, axisFormat, AxisFormat)
	BASIC_D_ACCESSOR_DECL(Axis3D::Type, type, Type)
	BASIC_D_ACCESSOR_DECL(Axis3D::AxisType, axisType, AxisType)

	void save(QXmlStreamWriter*) const override;
	bool load(XmlStreamReader*, bool preview) override;

	void applyProperties();

	QAbstract3DAxis* m_axis; // Can be QValue3DAxis or QCategory3DAxis
	QValue3DAxis* valueAxis() const;
	QCategory3DAxis* categoryAxis() const;
	typedef Axis3DPrivate Private;

protected:
	Axis3DPrivate* const d_ptr;
public Q_SLOTS:

private:
	Q_DECLARE_PRIVATE(Axis3D)
Q_SIGNALS:
	void typeChanged(Axis3D::Type);
	void titleChanged(QString);
	void titleVisibleChanged(bool);
	void titleFixedChanged(bool);
	void titleOffsetChanged(float);
	void labelsVisibleChanged(bool);
	void labelAutoAngleChanged(float);
	void reversedChanged(bool);
	void maxRangeChanged(double);
	void minRangeChanged(double);
	void autoRangeChanged(bool);
	void segmentCountChanged(qsizetype);
	void subSegmentCountChanged(qsizetype);
	void axisFormatChanged(Axis3D::Format);
};

#endif // AXIS3D_H
