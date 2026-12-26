/*
	File                 : AxisTest.h
	Project              : LabPlot
	Description          : Tests for Axis methods
	--------------------------------------------------------------------
	SPDX-FileCopyrightText: 2022 Martin Marmsoler <martin.marmsoler@gmail.com>
	SPDX-FileCopyrightText: 2022-2025 Alexander Semke <alexander.semke@web.de>

	SPDX-License-Identifier: GPL-2.0-or-later
*/

#ifndef AXISTEST_H
#define AXISTEST_H

#include "../../CommonMetaTest.h"

class AxisTest : public CommonMetaTest {
	Q_OBJECT

private Q_SLOTS:
	void axisLine();
	void minorTicksAutoNumberEnableDisable();
	void majorTicksStartValue();
	void TestSetCoordinateSystem();
	void TestSetRange();
	void TestAddingHorizontalAxis();
	void TestAddingVerticalAxis();
	void tickLabelRepresentationAutomatic();
	void tickLabelRepresentationManual();
	void setAxisColor(); // Set color of all elements
	void setTitleColor();
	void setMajorTickColor();
	void setMinorTickColor();
	void setLineColor();
	void setTickLabelColor();

	void automaticTicNumberUpdateDockMajorTicks();
	void automaticTicNumberUpdateDockMinorTicks();
	void tickSpacingUpdateDockMajorTicks();

	void testComputeMajorTickStart();

	void columnLabelValues();
	void columnLabelValuesMaxValues();
	void columnLabelValuesMoreTicksThanLabels();

	void customTextLabels();
	void customTextLabelsMoreTicksThanLabels();

	void dateTime();
	void dateTimeSpacing();
	void dateTimeSpacingOffsetNonZero();
	void dateTimeSpacingStartValueNonZero();

	void numeric();
	void numericSpacing();
	void numericSpacingOffsetNonZero();
	void numericSpacingStartValueNonZero();
	void numericSpacingLastTickAtRangeEnd();

	void customColumnNumeric();
	void customColumnNumericMaxValues();
	void customColumnNumericMaxValuesLimitedRange();
	void customColumnNumericMaxValuesLimitedRangeNotCompleteRange();
	void customColumnNonMonotonicColumnValues();
	void customColumnDateTime();

	void autoScaleLog10();
	void autoScaleLog102();
	void autoScaleLog102Vertical();

	void colorBar();

	void colorBarPlacement_data();
	void colorBarPlacement();
	void customCoordinateSystem();
	void colorBarSaveLoad_data();
	void colorBarSaveLoad();
	void colorBarDock();
	void colorBarGeometryDock_data();
	void colorBarGeometryDock();

	void autoDataRangeUpdate();

	void scaleOffsetText();

	void effectiveLabelsFont();
	void effectiveLabelsFontTickDistance();
	void effectiveLabelsFontOrientation();
	void effectiveLabelsFontPlotEdge();
	void titlePlotEdge();
};

#endif // AXISTEST_H
