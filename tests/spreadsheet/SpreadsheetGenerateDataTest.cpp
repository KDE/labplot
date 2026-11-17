/*
	File                 : SpreadsheetGenerateDataTest.cpp
	Project              : LabPlot
	Description          : Tests for the generation of data in spreadsheet
	--------------------------------------------------------------------
	SPDX-FileCopyrightText: 2023 Alexander Semke <alexander.semke@web.de>

	SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "SpreadsheetGenerateDataTest.h"
#include "backend/core/Project.h"
#include "backend/core/column/Column.h"
#include "backend/core/datatypes/DateTime2StringFilter.h"
#include "backend/lib/UndoStack.h"
#include "backend/spreadsheet/Spreadsheet.h"
#include "frontend/spreadsheet/EquidistantValuesDialog.h"
#include "frontend/spreadsheet/ReplicateValuesDialog.h"

#include <QTimeZone>

#include <cmath>

void SpreadsheetGenerateDataTest::initTestCase() {
	CommonMetaTest::initTestCase();
	QLocale::setDefault(QLocale(QLocale::C));
}

// **********************************************************
// **************** Equidistant values **********************
// **********************************************************

// **********************************************************
// ********************* Fixed number ***********************
// **********************************************************

/*!
 * generate equidistant double values, total number of values is fixed.
 */
void SpreadsheetGenerateDataTest::testFixedNumberDouble() {
	Spreadsheet sheet(QStringLiteral("test"), false);
	sheet.setColumnCount(1);
	sheet.setRowCount(1);
	auto* column = sheet.column(0);
	column->setColumnMode(AbstractColumn::ColumnMode::Double);

	EquidistantValuesDialog dlg(&sheet);
	dlg.setColumns(QVector<Column*>{column});
	dlg.setType(EquidistantValuesDialog::Type::FixedNumber);
	dlg.setNumber(5);
	dlg.setFromValue(1);
	dlg.setToValue(5);
	dlg.generate();

	// checks
	QCOMPARE(column->columnMode(), AbstractColumn::ColumnMode::Double);
	QCOMPARE(sheet.rowCount(), 5);
	QCOMPARE(column->rowCount(), 5);
	QCOMPARE(column->valueAt(0), 1.);
	QCOMPARE(column->valueAt(1), 2.);
	QCOMPARE(column->valueAt(2), 3.);
	QCOMPARE(column->valueAt(3), 4.);
	QCOMPARE(column->valueAt(4), 5.);
}

/*!
 * generate equidistant integer values, total number of values is fixed.
 */
void SpreadsheetGenerateDataTest::testFixedNumberInt() {
	Spreadsheet sheet(QStringLiteral("test"), false);
	sheet.setColumnCount(1);
	sheet.setRowCount(1);
	auto* column = sheet.column(0);
	column->setColumnMode(AbstractColumn::ColumnMode::Integer);

	EquidistantValuesDialog dlg(&sheet);
	dlg.setColumns(QVector<Column*>{column});
	dlg.setType(EquidistantValuesDialog::Type::FixedNumber);
	dlg.setNumber(5);
	dlg.setFromValue(1);
	dlg.setToValue(5);
	dlg.generate();

	// checks
	QCOMPARE(column->columnMode(), AbstractColumn::ColumnMode::Integer);
	QCOMPARE(sheet.rowCount(), 5);
	QCOMPARE(column->rowCount(), 5);
	QCOMPARE(column->integerAt(0), 1);
	QCOMPARE(column->integerAt(1), 2);
	QCOMPARE(column->integerAt(2), 3);
	QCOMPARE(column->integerAt(3), 4);
	QCOMPARE(column->integerAt(4), 5);
}

/*!
 * generate equidistant big int values, total number of values is fixed.
 */
void SpreadsheetGenerateDataTest::testFixedNumberBigInt() {
	Spreadsheet sheet(QStringLiteral("test"), false);
	sheet.setColumnCount(1);
	sheet.setRowCount(1);
	auto* column = sheet.column(0);
	column->setColumnMode(AbstractColumn::ColumnMode::BigInt);

	EquidistantValuesDialog dlg(&sheet);
	dlg.setColumns(QVector<Column*>{column});
	dlg.setType(EquidistantValuesDialog::Type::FixedNumber);
	dlg.setNumber(5);
	dlg.setFromValue(1);
	dlg.setToValue(5);
	dlg.generate();

	// checks
	QCOMPARE(column->columnMode(), AbstractColumn::ColumnMode::BigInt);
	QCOMPARE(sheet.rowCount(), 5);
	QCOMPARE(column->rowCount(), 5);
	QCOMPARE(column->bigIntAt(0), 1);
	QCOMPARE(column->bigIntAt(1), 2);
	QCOMPARE(column->bigIntAt(2), 3);
	QCOMPARE(column->bigIntAt(3), 4);
	QCOMPARE(column->bigIntAt(4), 5);
}

/*!
 * generate equidistant DateTime values, total number of values is fixed.
 */
void SpreadsheetGenerateDataTest::testFixedNumberDateTime() {
	Spreadsheet sheet(QStringLiteral("test"), false);
	sheet.setColumnCount(1);
	sheet.setRowCount(1);
	auto* column = sheet.column(0);
	column->setColumnMode(AbstractColumn::ColumnMode::DateTime);

	EquidistantValuesDialog dlg(&sheet);
	dlg.setColumns(QVector<Column*>{column});
	dlg.setType(EquidistantValuesDialog::Type::FixedNumber);
	dlg.setNumber(5);

	auto dateTime = QDateTime::fromString(QStringLiteral("2023-05-01T00:00:00Z"), Qt::ISODate);
	dlg.setFromDateTime(dateTime.toMSecsSinceEpoch());
	dlg.setToDateTime(dateTime.addSecs(4).toMSecsSinceEpoch());
	dlg.generate();

	// checks
	QCOMPARE(column->columnMode(), AbstractColumn::ColumnMode::DateTime);
	QCOMPARE(sheet.rowCount(), 5);
	QCOMPARE(column->rowCount(), 5);
	QCOMPARE(column->dateTimeAt(0), QDateTime::fromString(QStringLiteral("2023-05-01T00:00:00Z"), Qt::ISODate));
	QCOMPARE(column->dateTimeAt(1), QDateTime::fromString(QStringLiteral("2023-05-01T00:00:01Z"), Qt::ISODate));
	QCOMPARE(column->dateTimeAt(2), QDateTime::fromString(QStringLiteral("2023-05-01T00:00:02Z"), Qt::ISODate));
	QCOMPARE(column->dateTimeAt(3), QDateTime::fromString(QStringLiteral("2023-05-01T00:00:03Z"), Qt::ISODate));
	QCOMPARE(column->dateTimeAt(4), QDateTime::fromString(QStringLiteral("2023-05-01T00:00:04Z"), Qt::ISODate));
}

/*!
 * two columns (double and datetime) provided, generate equidistant values for both, total number of values is fixed.
 */
void SpreadsheetGenerateDataTest::testFixedNumberDoubleDateTime() {
	Spreadsheet sheet(QStringLiteral("test"), false);
	sheet.setColumnCount(2);
	sheet.setRowCount(1);
	auto* column1 = sheet.column(0);
	column1->setColumnMode(AbstractColumn::ColumnMode::Double);
	auto* column2 = sheet.column(1);
	column2->setColumnMode(AbstractColumn::ColumnMode::DateTime);

	EquidistantValuesDialog dlg(&sheet);
	dlg.setColumns(QVector<Column*>{column1, column2});
	dlg.setType(EquidistantValuesDialog::Type::FixedNumber);
	dlg.setNumber(5);
	dlg.setFromValue(1);
	dlg.setToValue(5);
	auto dateTime = QDateTime::fromString(QStringLiteral("2023-05-01T00:00:00Z"), Qt::ISODate);
	dlg.setFromDateTime(dateTime.toMSecsSinceEpoch());
	dlg.setToDateTime(dateTime.addSecs(4).toMSecsSinceEpoch());
	dlg.generate();

	// checks for the numeric column
	QCOMPARE(column1->columnMode(), AbstractColumn::ColumnMode::Double);
	QCOMPARE(sheet.rowCount(), 5);
	QCOMPARE(column1->rowCount(), 5);
	QCOMPARE(column1->valueAt(0), 1.);
	QCOMPARE(column1->valueAt(1), 2.);
	QCOMPARE(column1->valueAt(2), 3.);
	QCOMPARE(column1->valueAt(3), 4.);
	QCOMPARE(column1->valueAt(4), 5.);

	// checks for the DateTime column
	QCOMPARE(column2->columnMode(), AbstractColumn::ColumnMode::DateTime);
	QCOMPARE(column2->rowCount(), 5);
	QCOMPARE(column2->dateTimeAt(0), QDateTime::fromString(QStringLiteral("2023-05-01T00:00:00Z"), Qt::ISODate));
	QCOMPARE(column2->dateTimeAt(1), QDateTime::fromString(QStringLiteral("2023-05-01T00:00:01Z"), Qt::ISODate));
	QCOMPARE(column2->dateTimeAt(2), QDateTime::fromString(QStringLiteral("2023-05-01T00:00:02Z"), Qt::ISODate));
	QCOMPARE(column2->dateTimeAt(3), QDateTime::fromString(QStringLiteral("2023-05-01T00:00:03Z"), Qt::ISODate));
	QCOMPARE(column2->dateTimeAt(4), QDateTime::fromString(QStringLiteral("2023-05-01T00:00:04Z"), Qt::ISODate));
}

void SpreadsheetGenerateDataTest::testFixedIncrementDoubleDateTimePadding() {
	Spreadsheet sheet(QStringLiteral("test"), false);
	sheet.setColumnCount(2);
	sheet.setRowCount(1);
	auto* numericColumn = sheet.column(0);
	numericColumn->setColumnMode(AbstractColumn::ColumnMode::Double);
	auto* dateTimeColumn = sheet.column(1);
	dateTimeColumn->setColumnMode(AbstractColumn::ColumnMode::DateTime);

	const auto start = QDateTime::fromString(QStringLiteral("2023-05-01T00:00:00Z"), Qt::ISODate);
	EquidistantValuesDialog dlg(&sheet);
	dlg.setColumns(QVector<Column*>{numericColumn, dateTimeColumn});
	dlg.setType(EquidistantValuesDialog::Type::FixedIncrement);
	dlg.setIncrement(2);
	dlg.setFromValue(0);
	dlg.setToValue(4);
	dlg.setIncrementDateTime(1);
	dlg.setIncrementDateTimeUnit(EquidistantValuesDialog::DateTimeUnit::Second);
	dlg.setFromDateTime(start.toMSecsSinceEpoch());
	dlg.setToDateTime(start.addSecs(4).toMSecsSinceEpoch());
	dlg.generate();

	QCOMPARE(sheet.rowCount(), 5);
	QCOMPARE(numericColumn->rowCount(), 5);
	QCOMPARE(numericColumn->valueAt(0), 0.);
	QCOMPARE(numericColumn->valueAt(1), 2.);
	QCOMPARE(numericColumn->valueAt(2), 4.);
	QVERIFY(std::isnan(numericColumn->valueAt(3)));
	QVERIFY(std::isnan(numericColumn->valueAt(4)));
	QCOMPARE(dateTimeColumn->rowCount(), 5);
	QCOMPARE(dateTimeColumn->dateTimeAt(4), start.addSecs(4));
}

// **********************************************************
// ******************** Fixed increment *********************
// **********************************************************

/*!
 * generate equidistant double values, the increment is fixed.
 */
void SpreadsheetGenerateDataTest::testFixedIncrementDouble() {
	Spreadsheet sheet(QStringLiteral("test"), false);
	sheet.setColumnCount(1);
	sheet.setRowCount(1);
	auto* column = sheet.column(0);
	column->setColumnMode(AbstractColumn::ColumnMode::Double);

	EquidistantValuesDialog dlg(&sheet);
	dlg.setColumns(QVector<Column*>{column});
	dlg.setType(EquidistantValuesDialog::Type::FixedIncrement);
	dlg.setIncrement(0.2);
	dlg.setFromValue(1);
	dlg.setToValue(1.8);
	dlg.generate();

	// checks
	QCOMPARE(column->columnMode(), AbstractColumn::ColumnMode::Double);
	QCOMPARE(sheet.rowCount(), 5);
	QCOMPARE(column->rowCount(), 5);
	QCOMPARE(column->valueAt(0), 1.);
	QCOMPARE(column->valueAt(1), 1.2);
	QCOMPARE(column->valueAt(2), 1.4);
	QCOMPARE(column->valueAt(3), 1.6);
	QCOMPARE(column->valueAt(4), 1.8);
}

void SpreadsheetGenerateDataTest::testFixedIncrementDoubleNonDivisible() {
	Spreadsheet sheet(QStringLiteral("test"), false);
	sheet.setColumnCount(1);
	sheet.setRowCount(1);
	auto* column = sheet.column(0);
	column->setColumnMode(AbstractColumn::ColumnMode::Double);

	EquidistantValuesDialog dlg(&sheet);
	dlg.setColumns(QVector<Column*>{column});
	dlg.setType(EquidistantValuesDialog::Type::FixedIncrement);
	dlg.setIncrement(2);
	dlg.setFromValue(0);
	dlg.setToValue(5);
	dlg.generate();

	QCOMPARE(sheet.rowCount(), 3);
	QCOMPARE(column->valueAt(0), 0.);
	QCOMPARE(column->valueAt(1), 2.);
	QCOMPARE(column->valueAt(2), 4.);
}

/*!
 * generate equidistant integer values, the increment is fixed.
 */
void SpreadsheetGenerateDataTest::testFixedIncrementInt() {
	Spreadsheet sheet(QStringLiteral("test"), false);
	sheet.setColumnCount(1);
	sheet.setRowCount(1);
	auto* column = sheet.column(0);
	column->setColumnMode(AbstractColumn::ColumnMode::Integer);

	EquidistantValuesDialog dlg(&sheet);
	dlg.setColumns(QVector<Column*>{column});
	dlg.setType(EquidistantValuesDialog::Type::FixedIncrement);
	dlg.setIncrement(1);
	dlg.setFromValue(1);
	dlg.setToValue(5);
	dlg.generate();

	// checks
	QCOMPARE(column->columnMode(), AbstractColumn::ColumnMode::Integer);
	QCOMPARE(sheet.rowCount(), 5);
	QCOMPARE(column->rowCount(), 5);
	QCOMPARE(column->integerAt(0), 1);
	QCOMPARE(column->integerAt(1), 2);
	QCOMPARE(column->integerAt(2), 3);
	QCOMPARE(column->integerAt(3), 4);
	QCOMPARE(column->integerAt(4), 5);
}

/*!
 * generate equidistant big int values, the increment is fixed.
 */
void SpreadsheetGenerateDataTest::testFixedIncrementBigInt() {
	Spreadsheet sheet(QStringLiteral("test"), false);
	sheet.setColumnCount(1);
	sheet.setRowCount(1);
	auto* column = sheet.column(0);
	column->setColumnMode(AbstractColumn::ColumnMode::BigInt);

	EquidistantValuesDialog dlg(&sheet);
	dlg.setColumns(QVector<Column*>{column});
	dlg.setType(EquidistantValuesDialog::Type::FixedIncrement);
	dlg.setIncrement(1);
	dlg.setFromValue(1);
	dlg.setToValue(5);
	dlg.generate();

	// checks
	QCOMPARE(column->columnMode(), AbstractColumn::ColumnMode::BigInt);
	QCOMPARE(sheet.rowCount(), 5);
	QCOMPARE(column->rowCount(), 5);
	QCOMPARE(column->bigIntAt(0), 1);
	QCOMPARE(column->bigIntAt(1), 2);
	QCOMPARE(column->bigIntAt(2), 3);
	QCOMPARE(column->bigIntAt(3), 4);
	QCOMPARE(column->bigIntAt(4), 5);
}

/*!
 * generate equidistant DateTime values, the increment is fixed.
 */
void SpreadsheetGenerateDataTest::testFixedIncrementDateTime() {
	Spreadsheet sheet(QStringLiteral("test"), false);
	sheet.setColumnCount(1);
	sheet.setRowCount(1);
	auto* column = sheet.column(0);
	column->setColumnMode(AbstractColumn::ColumnMode::DateTime);

	EquidistantValuesDialog dlg(&sheet);
	dlg.setColumns(QVector<Column*>{column});
	dlg.setType(EquidistantValuesDialog::Type::FixedIncrement);
	dlg.setIncrementDateTimeUnit(EquidistantValuesDialog::DateTimeUnit::Year);
	auto dateTime = QDateTime::fromString(QStringLiteral("2023-05-01T00:00:00Z"), Qt::ISODate);
	dlg.setFromDateTime(dateTime.toMSecsSinceEpoch());
	dlg.setToDateTime(dateTime.addYears(4).toMSecsSinceEpoch());
	dlg.generate();

	// checks
	QCOMPARE(column->columnMode(), AbstractColumn::ColumnMode::DateTime);
	QCOMPARE(sheet.rowCount(), 5);
	QCOMPARE(column->rowCount(), 5);
	QCOMPARE(column->dateTimeAt(0).date().year(), 2023);
	QCOMPARE(column->dateTimeAt(1).date().year(), 2024);
	QCOMPARE(column->dateTimeAt(2).date().year(), 2025);
	QCOMPARE(column->dateTimeAt(3).date().year(), 2026);
	QCOMPARE(column->dateTimeAt(4).date().year(), 2027);
}

void SpreadsheetGenerateDataTest::testFixedIncrementDateTimeUnits() {
	const auto start = QDateTime::fromString(QStringLiteral("2023-05-01T00:00:00.000Z"), Qt::ISODate);
	const QVector<EquidistantValuesDialog::DateTimeUnit> units{
		EquidistantValuesDialog::DateTimeUnit::Year,
		EquidistantValuesDialog::DateTimeUnit::Month,
		EquidistantValuesDialog::DateTimeUnit::Day,
		EquidistantValuesDialog::DateTimeUnit::Hour,
		EquidistantValuesDialog::DateTimeUnit::Minute,
		EquidistantValuesDialog::DateTimeUnit::Second,
		EquidistantValuesDialog::DateTimeUnit::Millisecond,
	};

	for (const auto unit : units) {
		Spreadsheet sheet(QStringLiteral("test"), false);
		sheet.setColumnCount(1);
		sheet.setRowCount(1);
		auto* column = sheet.column(0);
		column->setColumnMode(AbstractColumn::ColumnMode::DateTime);

		EquidistantValuesDialog dlg(&sheet);
		dlg.setColumns(QVector<Column*>{column});
		dlg.setType(EquidistantValuesDialog::Type::FixedIncrement);
		dlg.setIncrementDateTime(2);
		dlg.setIncrementDateTimeUnit(unit);
		dlg.setFromDateTime(start.toMSecsSinceEpoch());
		QDateTime end;
		switch (unit) {
		case EquidistantValuesDialog::DateTimeUnit::Year:
			end = start.addYears(2);
			break;
		case EquidistantValuesDialog::DateTimeUnit::Month:
			end = start.addMonths(2);
			break;
		case EquidistantValuesDialog::DateTimeUnit::Day:
			end = start.addDays(2);
			break;
		case EquidistantValuesDialog::DateTimeUnit::Hour:
			end = start.addSecs(2 * 60 * 60);
			break;
		case EquidistantValuesDialog::DateTimeUnit::Minute:
			end = start.addSecs(2 * 60);
			break;
		case EquidistantValuesDialog::DateTimeUnit::Second:
			end = start.addSecs(2);
			break;
		case EquidistantValuesDialog::DateTimeUnit::Millisecond:
			end = start.addMSecs(2);
			break;
		}
		dlg.setToDateTime(end.toMSecsSinceEpoch());
		dlg.generate();

		QCOMPARE(column->rowCount(), 2);
		QCOMPARE(column->dateTimeAt(0), start);
		QCOMPARE(column->dateTimeAt(1), end);
	}
}

void SpreadsheetGenerateDataTest::testForcedDateTimeMode() {
	Spreadsheet sheet(QStringLiteral("test"), false);
	sheet.setColumnCount(1);
	sheet.setRowCount(1);
	auto* column = sheet.column(0);
	column->setColumnMode(AbstractColumn::ColumnMode::Integer);

	const auto start = QDateTime::fromString(QStringLiteral("2023-05-01T00:00:00Z"), Qt::ISODate);
	EquidistantValuesDialog dlg(&sheet, nullptr, true);
	dlg.setColumns(QVector<Column*>{column});
	dlg.setType(EquidistantValuesDialog::Type::FixedNumber);
	dlg.setNumber(2);
	dlg.setFromDateTime(start.toMSecsSinceEpoch());
	dlg.setToDateTime(start.addDays(1).toMSecsSinceEpoch());
	dlg.generate();

	QCOMPARE(column->columnMode(), AbstractColumn::ColumnMode::DateTime);
	QCOMPARE(column->rowCount(), 2);
	QCOMPARE(column->dateTimeAt(0), start);
	QCOMPARE(column->dateTimeAt(1), start.addDays(1));
}

// **********************************************************
// **************** Fixed number and increment **************
// **********************************************************

/*!
 * generate equidistant double values, total number of values and the increment are fixed.
 */
void SpreadsheetGenerateDataTest::testFixedNumberIncrementDouble() {
	Spreadsheet sheet(QStringLiteral("test"), false);
	sheet.setColumnCount(1);
	sheet.setRowCount(1);
	auto* column = sheet.column(0);
	column->setColumnMode(AbstractColumn::ColumnMode::Double);

	EquidistantValuesDialog dlg(&sheet);
	dlg.setColumns(QVector<Column*>{column});
	dlg.setType(EquidistantValuesDialog::Type::FixedNumberIncrement);
	dlg.setNumber(5);
	dlg.setIncrement(10);
	dlg.setFromValue(0.);
	// dlg.setToValue(5);
	dlg.generate();

	// checks
	QCOMPARE(column->columnMode(), AbstractColumn::ColumnMode::Double);
	QCOMPARE(sheet.rowCount(), 5);
	QCOMPARE(column->rowCount(), 5);
	QCOMPARE(column->valueAt(0), 0.);
	QCOMPARE(column->valueAt(1), 10.);
	QCOMPARE(column->valueAt(2), 20.);
	QCOMPARE(column->valueAt(3), 30.);
	QCOMPARE(column->valueAt(4), 40.);
}

/*!
 * generate equidistant integer values, the increment is fixed.
 */
void SpreadsheetGenerateDataTest::testFixedNumberIncrementInt() {
	Spreadsheet sheet(QStringLiteral("test"), false);
	sheet.setColumnCount(1);
	sheet.setRowCount(1);
	auto* column = sheet.column(0);
	column->setColumnMode(AbstractColumn::ColumnMode::Integer);

	EquidistantValuesDialog dlg(&sheet);
	dlg.setColumns(QVector<Column*>{column});
	dlg.setType(EquidistantValuesDialog::Type::FixedNumberIncrement);
	dlg.setNumber(5);
	dlg.setIncrement(1);
	dlg.setFromValue(1);
	dlg.generate();

	// checks
	QCOMPARE(column->columnMode(), AbstractColumn::ColumnMode::Integer);
	QCOMPARE(sheet.rowCount(), 5);
	QCOMPARE(column->rowCount(), 5);
	QCOMPARE(column->integerAt(0), 1);
	QCOMPARE(column->integerAt(1), 2);
	QCOMPARE(column->integerAt(2), 3);
	QCOMPARE(column->integerAt(3), 4);
	QCOMPARE(column->integerAt(4), 5);
}

/*!
 * generate equidistant big int values, the increment is fixed.
 */
void SpreadsheetGenerateDataTest::testFixedNumberIncrementBigInt() {
	Spreadsheet sheet(QStringLiteral("test"), false);
	sheet.setColumnCount(1);
	sheet.setRowCount(1);
	auto* column = sheet.column(0);
	column->setColumnMode(AbstractColumn::ColumnMode::BigInt);

	EquidistantValuesDialog dlg(&sheet);
	dlg.setColumns(QVector<Column*>{column});
	dlg.setType(EquidistantValuesDialog::Type::FixedNumberIncrement);
	dlg.setNumber(5);
	dlg.setIncrement(1);
	dlg.setFromValue(1);
	dlg.generate();

	// checks
	QCOMPARE(column->columnMode(), AbstractColumn::ColumnMode::BigInt);
	QCOMPARE(sheet.rowCount(), 5);
	QCOMPARE(column->rowCount(), 5);
	QCOMPARE(column->bigIntAt(0), 1);
	QCOMPARE(column->bigIntAt(1), 2);
	QCOMPARE(column->bigIntAt(2), 3);
	QCOMPARE(column->bigIntAt(3), 4);
	QCOMPARE(column->bigIntAt(4), 5);
}

/*!
 * generate equidistant DateTime values, the increment is fixed.
 */
void SpreadsheetGenerateDataTest::testFixedNumberIncrementDateTime() {
	Spreadsheet sheet(QStringLiteral("test"), false);
	sheet.setColumnCount(1);
	sheet.setRowCount(1);
	auto* column = sheet.column(0);
	column->setColumnMode(AbstractColumn::ColumnMode::DateTime);

	EquidistantValuesDialog dlg(&sheet);
	dlg.setColumns(QVector<Column*>{column});
	dlg.setType(EquidistantValuesDialog::Type::FixedNumberIncrement);
	dlg.setNumber(5);
	dlg.setIncrementDateTime(1);
	dlg.setIncrementDateTimeUnit(EquidistantValuesDialog::DateTimeUnit::Year);
	auto dateTime = QDateTime::fromString(QStringLiteral("2023-05-01T00:00:00Z"), Qt::ISODate);
	dlg.setFromDateTime(dateTime.toMSecsSinceEpoch());
	dlg.generate();

	// checks
	QCOMPARE(column->columnMode(), AbstractColumn::ColumnMode::DateTime);
	QCOMPARE(sheet.rowCount(), 5);
	QCOMPARE(column->rowCount(), 5);
	QCOMPARE(column->dateTimeAt(0).date().year(), 2023);
	QCOMPARE(column->dateTimeAt(1).date().year(), 2024);
	QCOMPARE(column->dateTimeAt(2).date().year(), 2025);
	QCOMPARE(column->dateTimeAt(3).date().year(), 2026);
	QCOMPARE(column->dateTimeAt(4).date().year(), 2027);
}

void SpreadsheetGenerateDataTest::testFixedNumberIncrementDateTimeUnits() {
	const auto start = QDateTime::fromString(QStringLiteral("2023-05-01T00:00:00.000Z"), Qt::ISODate);
	const QVector<EquidistantValuesDialog::DateTimeUnit> units{
		EquidistantValuesDialog::DateTimeUnit::Year,
		EquidistantValuesDialog::DateTimeUnit::Month,
		EquidistantValuesDialog::DateTimeUnit::Day,
		EquidistantValuesDialog::DateTimeUnit::Hour,
		EquidistantValuesDialog::DateTimeUnit::Minute,
		EquidistantValuesDialog::DateTimeUnit::Second,
		EquidistantValuesDialog::DateTimeUnit::Millisecond,
	};

	for (const auto unit : units) {
		Spreadsheet sheet(QStringLiteral("test"), false);
		sheet.setColumnCount(1);
		sheet.setRowCount(1);
		auto* column = sheet.column(0);
		column->setColumnMode(AbstractColumn::ColumnMode::DateTime);

		EquidistantValuesDialog dlg(&sheet);
		dlg.setColumns(QVector<Column*>{column});
		dlg.setType(EquidistantValuesDialog::Type::FixedNumberIncrement);
		dlg.setNumber(3);
		dlg.setIncrementDateTime(2);
		dlg.setIncrementDateTimeUnit(unit);
		dlg.setFromDateTime(start.toMSecsSinceEpoch());
		dlg.generate();

		QDateTime expectedMiddle;
		QDateTime expectedEnd;
		switch (unit) {
		case EquidistantValuesDialog::DateTimeUnit::Year:
			expectedMiddle = start.addYears(2);
			expectedEnd = start.addYears(4);
			break;
		case EquidistantValuesDialog::DateTimeUnit::Month:
			expectedMiddle = start.addMonths(2);
			expectedEnd = start.addMonths(4);
			break;
		case EquidistantValuesDialog::DateTimeUnit::Day:
			expectedMiddle = start.addDays(2);
			expectedEnd = start.addDays(4);
			break;
		case EquidistantValuesDialog::DateTimeUnit::Hour:
			expectedMiddle = start.addSecs(2 * 60 * 60);
			expectedEnd = start.addSecs(4 * 60 * 60);
			break;
		case EquidistantValuesDialog::DateTimeUnit::Minute:
			expectedMiddle = start.addSecs(2 * 60);
			expectedEnd = start.addSecs(4 * 60);
			break;
		case EquidistantValuesDialog::DateTimeUnit::Second:
			expectedMiddle = start.addSecs(2);
			expectedEnd = start.addSecs(4);
			break;
		case EquidistantValuesDialog::DateTimeUnit::Millisecond:
			expectedMiddle = start.addMSecs(2);
			expectedEnd = start.addMSecs(4);
			break;
		}

		QCOMPARE(column->rowCount(), 3);
		QCOMPARE(column->dateTimeAt(0), start);
		QCOMPARE(column->dateTimeAt(1), expectedMiddle);
		QCOMPARE(column->dateTimeAt(2), expectedEnd);
	}
}

// **********************************************************
// ***************** Column mode conversion *****************
// **********************************************************

/*!
 * generate equidistant big int values, total number of values is fixed, the initial int column mode needs to be adjusted.
 */
void SpreadsheetGenerateDataTest::testFixedNumberIntToBigInt() {
	Spreadsheet sheet(QStringLiteral("test"), false);
	sheet.setColumnCount(1);
	sheet.setRowCount(1);
	auto* column = sheet.column(0);
	column->setColumnMode(AbstractColumn::ColumnMode::Integer);

	EquidistantValuesDialog dlg(&sheet);
	dlg.setColumns(QVector<Column*>{column});
	dlg.setType(EquidistantValuesDialog::Type::FixedNumber);
	dlg.setNumber(5);
	dlg.setFromValue(2147483647.);
	dlg.setToValue(2147483651.);
	dlg.generate();

	// checks
	QCOMPARE(column->columnMode(), AbstractColumn::ColumnMode::BigInt);
	QCOMPARE(sheet.rowCount(), 5);
	QCOMPARE(column->rowCount(), 5);
	QCOMPARE(column->bigIntAt(0), 2147483647);
	QCOMPARE(column->bigIntAt(1), 2147483648);
	QCOMPARE(column->bigIntAt(2), 2147483649);
	QCOMPARE(column->bigIntAt(3), 2147483650);
	QCOMPARE(column->bigIntAt(4), 2147483651);
}

/*!
 * generate equidistant double values, total number of values is fixed, the initial int column mode needs to be adjusted.
 */
void SpreadsheetGenerateDataTest::testFixedNumberIntToDouble() {
	Spreadsheet sheet(QStringLiteral("test"), false);
	sheet.setColumnCount(1);
	sheet.setRowCount(1);
	auto* column = sheet.column(0);
	column->setColumnMode(AbstractColumn::ColumnMode::Integer);

	EquidistantValuesDialog dlg(&sheet);
	dlg.setColumns(QVector<Column*>{column});
	dlg.setType(EquidistantValuesDialog::Type::FixedNumber);
	dlg.setNumber(5);
	dlg.setFromValue(1);
	dlg.setToValue(1.8);
	dlg.generate();

	// checks
	QCOMPARE(column->columnMode(), AbstractColumn::ColumnMode::Double);
	QCOMPARE(sheet.rowCount(), 5);
	QCOMPARE(column->rowCount(), 5);
	QCOMPARE(column->valueAt(0), 1.);
	QCOMPARE(column->valueAt(1), 1.2);
	QCOMPARE(column->valueAt(2), 1.4);
	QCOMPARE(column->valueAt(3), 1.6);
	QCOMPARE(column->valueAt(4), 1.8);
}

/*!
 * generate equidistant double values, total number of values is fixed, the initial big int column mode needs to be adjusted.
 */
void SpreadsheetGenerateDataTest::testFixedNumberBigIntToDouble() {
	Spreadsheet sheet(QStringLiteral("test"), false);
	sheet.setColumnCount(1);
	sheet.setRowCount(1);
	auto* column = sheet.column(0);
	column->setColumnMode(AbstractColumn::ColumnMode::BigInt);

	EquidistantValuesDialog dlg(&sheet);
	dlg.setColumns(QVector<Column*>{column});
	dlg.setType(EquidistantValuesDialog::Type::FixedNumber);
	dlg.setNumber(5);
	dlg.setFromValue(1);
	dlg.setToValue(1.8);
	dlg.generate();

	// checks
	QCOMPARE(column->columnMode(), AbstractColumn::ColumnMode::Double);
	QCOMPARE(sheet.rowCount(), 5);
	QCOMPARE(column->rowCount(), 5);
	QCOMPARE(column->valueAt(0), 1.);
	QCOMPARE(column->valueAt(1), 1.2);
	QCOMPARE(column->valueAt(2), 1.4);
	QCOMPARE(column->valueAt(3), 1.6);
	QCOMPARE(column->valueAt(4), 1.8);
}

void SpreadsheetGenerateDataTest::testFixedNumberNegativeFractional() {
	Spreadsheet sheet(QStringLiteral("test"), false);
	sheet.setColumnCount(1);
	sheet.setRowCount(1);
	auto* column = sheet.column(0);
	column->setColumnMode(AbstractColumn::ColumnMode::Integer);

	EquidistantValuesDialog dlg(&sheet);
	dlg.setColumns(QVector<Column*>{column});
	dlg.setType(EquidistantValuesDialog::Type::FixedNumber);
	dlg.setNumber(3);
	dlg.setFromValue(-2.5);
	dlg.setToValue(-1.5);
	dlg.generate();

	QCOMPARE(column->columnMode(), AbstractColumn::ColumnMode::Double);
	QCOMPARE(column->valueAt(0), -2.5);
	QCOMPARE(column->valueAt(1), -2.0);
	QCOMPARE(column->valueAt(2), -1.5);
}

// **********************************************************
// ******************* Replicate values *********************
// **********************************************************

/*!
 * replicate every value and the whole sequence of values, the example from #652.
 */
void SpreadsheetGenerateDataTest::testReplicateValues() {
	Project project;
	auto* sheet = new Spreadsheet(QStringLiteral("test"), false);
	project.addChild(sheet);
	sheet->setColumnCount(1);
	sheet->setRowCount(3);
	auto* column = sheet->column(0);
	column->setName(QStringLiteral("Category"));
	column->setColumnMode(AbstractColumn::ColumnMode::Text);
	column->setPlotDesignation(AbstractColumn::PlotDesignation::X);
	column->setText({QStringLiteral("a"), QStringLiteral("b"), QStringLiteral("c")});

	ReplicateValuesDialog dlg(sheet);
	dlg.setColumns(QVector<Column*>{column});
	dlg.setEachValueCount(2);
	dlg.setSequenceCount(3);
	dlg.replicateValues();

	// checks
	// the source data is not modified
	QCOMPARE(sheet->rowCount(), 3);
	QCOMPARE(column->textAt(0), QStringLiteral("a"));
	QCOMPARE(column->textAt(1), QStringLiteral("b"));
	QCOMPARE(column->textAt(2), QStringLiteral("c"));

	// a new spreadsheet with the replicated values was created
	const auto& sheets = project.children<Spreadsheet>();
	QCOMPARE(sheets.count(), 2);
	auto* targetSheet = sheets.at(1);
	QCOMPARE(targetSheet->name(), QStringLiteral("Replicate of test"));
	QCOMPARE(targetSheet->columnCount(), 1);
	QCOMPARE(targetSheet->rowCount(), 18);

	auto* targetColumn = targetSheet->column(0);
	QCOMPARE(targetColumn->name(), QStringLiteral("Category"));
	QCOMPARE(targetColumn->columnMode(), AbstractColumn::ColumnMode::Text);
	QCOMPARE(targetColumn->plotDesignation(), AbstractColumn::PlotDesignation::X);

	const QStringList expected{QStringLiteral("a"),
							   QStringLiteral("a"),
							   QStringLiteral("b"),
							   QStringLiteral("b"),
							   QStringLiteral("c"),
							   QStringLiteral("c"),
							   QStringLiteral("a"),
							   QStringLiteral("a"),
							   QStringLiteral("b"),
							   QStringLiteral("b"),
							   QStringLiteral("c"),
							   QStringLiteral("c"),
							   QStringLiteral("a"),
							   QStringLiteral("a"),
							   QStringLiteral("b"),
							   QStringLiteral("b"),
							   QStringLiteral("c"),
							   QStringLiteral("c")};
	for (int i = 0; i < expected.size(); ++i)
		QCOMPARE(targetColumn->textAt(i), expected.at(i));
}

/*!
 * replicate several columns of different types and lengths. The rows stay aligned across the columns,
 * empty values are replicated as empty values and the empty rows at the end of the columns are not replicated.
 */
void SpreadsheetGenerateDataTest::testReplicateValuesMultipleColumns() {
	Project project;
	auto* sheet = new Spreadsheet(QStringLiteral("test"), false);
	project.addChild(sheet);
	sheet->setColumnCount(4);
	sheet->setRowCount(10);

	auto* doubleColumn = sheet->column(0);
	doubleColumn->setColumnMode(AbstractColumn::ColumnMode::Double);
	doubleColumn->setValueAt(0, 1.5);
	doubleColumn->setValueAt(2, 3.5);

	auto* integerColumn = sheet->column(1);
	integerColumn->setColumnMode(AbstractColumn::ColumnMode::Integer);
	integerColumn->setIntegerAt(0, 1);
	integerColumn->setIntegerAt(1, 2);
	integerColumn->setValid(1, false); // empty value in the second row

	auto* textColumn = sheet->column(2);
	textColumn->setColumnMode(AbstractColumn::ColumnMode::Text);
	textColumn->setTextAt(1, QStringLiteral("b"));

	auto* dateTimeColumn = sheet->column(3);
	dateTimeColumn->setColumnMode(AbstractColumn::ColumnMode::DateTime);
	static_cast<DateTime2StringFilter*>(dateTimeColumn->outputFilter())->setFormat(QStringLiteral("yyyy-MM-dd hh:mm"));
	const auto dateTime = QDateTime(QDate(2026, 1, 1), QTime(12, 0), QTimeZone::UTC);
	dateTimeColumn->setDateTimeAt(0, dateTime);

	ReplicateValuesDialog dlg(sheet);
	dlg.setColumns(QVector<Column*>{doubleColumn, integerColumn, textColumn, dateTimeColumn});
	dlg.setEachValueCount(1);
	dlg.setSequenceCount(2);
	dlg.replicateValues();

	// checks
	const auto& sheets = project.children<Spreadsheet>();
	QCOMPARE(sheets.count(), 2);
	auto* targetSheet = sheets.at(1);
	QCOMPARE(targetSheet->columnCount(), 4);
	QCOMPARE(targetSheet->rowCount(), 6); // three rows with values replicated two times

	// double
	auto* targetColumn = targetSheet->column(0);
	QCOMPARE(targetColumn->columnMode(), AbstractColumn::ColumnMode::Double);
	for (int sequence = 0; sequence < 2; ++sequence) {
		QCOMPARE(targetColumn->valueAt(3 * sequence), 1.5);
		QVERIFY(std::isnan(targetColumn->valueAt(3 * sequence + 1)));
		QCOMPARE(targetColumn->valueAt(3 * sequence + 2), 3.5);
	}

	// integer
	targetColumn = targetSheet->column(1);
	QCOMPARE(targetColumn->columnMode(), AbstractColumn::ColumnMode::Integer);
	for (int sequence = 0; sequence < 2; ++sequence) {
		QCOMPARE(targetColumn->integerAt(3 * sequence), 1);
		QVERIFY(targetColumn->isValid(3 * sequence));
		QVERIFY(!targetColumn->isValid(3 * sequence + 1));
		QVERIFY(!targetColumn->isValid(3 * sequence + 2));
	}

	// text
	targetColumn = targetSheet->column(2);
	QCOMPARE(targetColumn->columnMode(), AbstractColumn::ColumnMode::Text);
	for (int sequence = 0; sequence < 2; ++sequence) {
		QVERIFY(targetColumn->textAt(3 * sequence).isEmpty());
		QCOMPARE(targetColumn->textAt(3 * sequence + 1), QStringLiteral("b"));
		QVERIFY(targetColumn->textAt(3 * sequence + 2).isEmpty());
	}

	// date-time
	targetColumn = targetSheet->column(3);
	QCOMPARE(targetColumn->columnMode(), AbstractColumn::ColumnMode::DateTime);
	QCOMPARE(static_cast<DateTime2StringFilter*>(targetColumn->outputFilter())->format(), QStringLiteral("yyyy-MM-dd hh:mm"));
	for (int sequence = 0; sequence < 2; ++sequence) {
		QCOMPARE(targetColumn->dateTimeAt(3 * sequence), dateTime);
		QVERIFY(!targetColumn->dateTimeAt(3 * sequence + 1).isValid());
		QVERIFY(!targetColumn->dateTimeAt(3 * sequence + 2).isValid());
	}
}

/*!
 * the creation of the spreadsheet with the replicated values can be undone and redone.
 */
void SpreadsheetGenerateDataTest::testReplicateValuesUndoRedo() {
	Project project;
	auto* sheet = new Spreadsheet(QStringLiteral("test"), false);
	project.addChild(sheet);
	sheet->setColumnCount(1);
	sheet->setRowCount(2);
	auto* column = sheet->column(0);
	column->setColumnMode(AbstractColumn::ColumnMode::Integer);
	column->setIntegers({1, 2});

	ReplicateValuesDialog dlg(sheet);
	dlg.setColumns(QVector<Column*>{column});
	dlg.setEachValueCount(3);
	dlg.setSequenceCount(1);
	dlg.replicateValues();

	QCOMPARE(project.children<Spreadsheet>().count(), 2);

	project.undoStack()->undo();
	QCOMPARE(project.children<Spreadsheet>().count(), 1);

	project.undoStack()->redo();
	const auto& sheets = project.children<Spreadsheet>();
	QCOMPARE(sheets.count(), 2);
	auto* targetColumn = sheets.at(1)->column(0);
	QCOMPARE(targetColumn->rowCount(), 6);
	const QVector<int> expected{1, 1, 1, 2, 2, 2};
	for (int i = 0; i < expected.size(); ++i)
		QCOMPARE(targetColumn->integerAt(i), expected.at(i));
}

// **********************************************************
// ********************* Rank values ************************
// **********************************************************

/*!
 * creates a double column with the values 10, 30, 20, 20, empty, 40 in \c sheet
 */
static Column* createRankTestColumn(Spreadsheet& sheet) {
	sheet.setColumnCount(1);
	sheet.setRowCount(6);
	auto* column = sheet.column(0);
	column->setName(QStringLiteral("x"));
	column->setColumnMode(AbstractColumn::ColumnMode::Double);
	column->setValues({10., 30., 20., 20., NAN, 40.});
	return column;
}

/*!
 * rank the values in \c column of \c sheet in ascending order with the method \c ties for ties
 * and return the column with the ranks
 */
Column* SpreadsheetGenerateDataTest::rankValues(Spreadsheet& sheet, Column* column, RankValuesDialog::Ties ties) {
	RankValuesDialog dlg(&sheet);
	dlg.setColumns(QVector<Column*>{column});
	dlg.setOrder(RankValuesDialog::Order::Ascending);
	dlg.setTies(ties);
	dlg.generate();

	// the column with the ranks is inserted right to the source column
	return sheet.column(sheet.indexOfChild<Column>(column) + 1);
}

/*!
 * rank the values, equal values get the average of their ranks.
 */
void SpreadsheetGenerateDataTest::testRankAverage() {
	Spreadsheet sheet(QStringLiteral("test"), false);
	auto* column = createRankTestColumn(sheet);
	auto* rankColumn = rankValues(sheet, column, RankValuesDialog::Ties::Average);

	// checks
	QCOMPARE(sheet.columnCount(), 2);
	QCOMPARE(rankColumn->name(), QStringLiteral("Rank of x"));
	QCOMPARE(rankColumn->columnMode(), AbstractColumn::ColumnMode::Double);
	QCOMPARE(rankColumn->rowCount(), 6);
	QCOMPARE(rankColumn->valueAt(0), 1.);
	QCOMPARE(rankColumn->valueAt(1), 4.);
	QCOMPARE(rankColumn->valueAt(2), 2.5);
	QCOMPARE(rankColumn->valueAt(3), 2.5);
	QVERIFY(std::isnan(rankColumn->valueAt(4)));
	QCOMPARE(rankColumn->valueAt(5), 5.);

	// the source column is not modified
	QCOMPARE(sheet.column(0), column);
	QCOMPARE(column->valueAt(0), 10.);
	QCOMPARE(column->valueAt(1), 30.);
}

/*!
 * rank the values, equal values get the smallest of their ranks.
 */
void SpreadsheetGenerateDataTest::testRankMinimum() {
	Spreadsheet sheet(QStringLiteral("test"), false);
	auto* column = createRankTestColumn(sheet);
	auto* rankColumn = rankValues(sheet, column, RankValuesDialog::Ties::Minimum);

	// checks
	QCOMPARE(rankColumn->valueAt(0), 1.);
	QCOMPARE(rankColumn->valueAt(1), 4.);
	QCOMPARE(rankColumn->valueAt(2), 2.);
	QCOMPARE(rankColumn->valueAt(3), 2.);
	QVERIFY(std::isnan(rankColumn->valueAt(4)));
	QCOMPARE(rankColumn->valueAt(5), 5.);
}

/*!
 * rank the values, equal values get the largest of their ranks.
 */
void SpreadsheetGenerateDataTest::testRankMaximum() {
	Spreadsheet sheet(QStringLiteral("test"), false);
	auto* column = createRankTestColumn(sheet);
	auto* rankColumn = rankValues(sheet, column, RankValuesDialog::Ties::Maximum);

	// checks
	QCOMPARE(rankColumn->valueAt(0), 1.);
	QCOMPARE(rankColumn->valueAt(1), 4.);
	QCOMPARE(rankColumn->valueAt(2), 3.);
	QCOMPARE(rankColumn->valueAt(3), 3.);
	QVERIFY(std::isnan(rankColumn->valueAt(4)));
	QCOMPARE(rankColumn->valueAt(5), 5.);
}

/*!
 * rank the values, equal values get the same rank and there are no gaps between the ranks.
 */
void SpreadsheetGenerateDataTest::testRankDense() {
	Spreadsheet sheet(QStringLiteral("test"), false);
	auto* column = createRankTestColumn(sheet);
	auto* rankColumn = rankValues(sheet, column, RankValuesDialog::Ties::Dense);

	// checks
	QCOMPARE(rankColumn->valueAt(0), 1.);
	QCOMPARE(rankColumn->valueAt(1), 3.);
	QCOMPARE(rankColumn->valueAt(2), 2.);
	QCOMPARE(rankColumn->valueAt(3), 2.);
	QVERIFY(std::isnan(rankColumn->valueAt(4)));
	QCOMPARE(rankColumn->valueAt(5), 4.);
}

/*!
 * rank the values, equal values get consecutive ranks in the order of their appearance.
 */
void SpreadsheetGenerateDataTest::testRankFirst() {
	Spreadsheet sheet(QStringLiteral("test"), false);
	auto* column = createRankTestColumn(sheet);
	auto* rankColumn = rankValues(sheet, column, RankValuesDialog::Ties::First);

	// checks
	QCOMPARE(rankColumn->valueAt(0), 1.);
	QCOMPARE(rankColumn->valueAt(1), 4.);
	QCOMPARE(rankColumn->valueAt(2), 2.);
	QCOMPARE(rankColumn->valueAt(3), 3.);
	QVERIFY(std::isnan(rankColumn->valueAt(4)));
	QCOMPARE(rankColumn->valueAt(5), 5.);
}

/*!
 * rank big integer values in descending order, the largest value gets the rank 1.
 */
void SpreadsheetGenerateDataTest::testRankDescending() {
	Spreadsheet sheet(QStringLiteral("test"), false);
	sheet.setColumnCount(1);
	sheet.setRowCount(4);
	auto* column = sheet.column(0);
	column->setColumnMode(AbstractColumn::ColumnMode::BigInt);
	column->setBigInts({1, 3000000000, 2, 2});

	RankValuesDialog dlg(&sheet);
	dlg.setColumns(QVector<Column*>{column});
	dlg.setOrder(RankValuesDialog::Order::Descending);
	dlg.setTies(RankValuesDialog::Ties::Average);
	dlg.generate();

	// checks
	auto* rankColumn = sheet.column(1);
	QCOMPARE(rankColumn->valueAt(0), 4.);
	QCOMPARE(rankColumn->valueAt(1), 1.);
	QCOMPARE(rankColumn->valueAt(2), 2.5);
	QCOMPARE(rankColumn->valueAt(3), 2.5);

	// equal values keep the order of their appearance also in the descending order
	dlg.setTies(RankValuesDialog::Ties::First);
	dlg.generate();

	rankColumn = sheet.column(1);
	QCOMPARE(sheet.columnCount(), 3);
	QCOMPARE(rankColumn->valueAt(0), 4.);
	QCOMPARE(rankColumn->valueAt(1), 1.);
	QCOMPARE(rankColumn->valueAt(2), 2.);
	QCOMPARE(rankColumn->valueAt(3), 3.);
}

/*!
 * rank text values alphabetically, empty values are not ranked.
 */
void SpreadsheetGenerateDataTest::testRankText() {
	Spreadsheet sheet(QStringLiteral("test"), false);
	sheet.setColumnCount(1);
	sheet.setRowCount(5);
	auto* column = sheet.column(0);
	column->setColumnMode(AbstractColumn::ColumnMode::Text);
	column->setText({QStringLiteral("b"), QStringLiteral("a"), QString(), QStringLiteral("c"), QStringLiteral("a")});

	auto* rankColumn = rankValues(sheet, column, RankValuesDialog::Ties::Minimum);

	// checks
	QCOMPARE(rankColumn->columnMode(), AbstractColumn::ColumnMode::Double);
	QCOMPARE(rankColumn->valueAt(0), 3.);
	QCOMPARE(rankColumn->valueAt(1), 1.);
	QVERIFY(std::isnan(rankColumn->valueAt(2)));
	QCOMPARE(rankColumn->valueAt(3), 4.);
	QCOMPARE(rankColumn->valueAt(4), 1.);
}

/*!
 * rank datetime values, invalid values are not ranked.
 */
void SpreadsheetGenerateDataTest::testRankDateTime() {
	Spreadsheet sheet(QStringLiteral("test"), false);
	sheet.setColumnCount(1);
	sheet.setRowCount(4);
	auto* column = sheet.column(0);
	column->setColumnMode(AbstractColumn::ColumnMode::DateTime);
	column->setDateTimes({QDateTime(QDate(2024, 5, 1), QTime(12, 0), QTimeZone::utc()),
						  QDateTime(),
						  QDateTime(QDate(2023, 1, 1), QTime(0, 0), QTimeZone::utc()),
						  QDateTime(QDate(2024, 5, 1), QTime(8, 0), QTimeZone::utc())});

	auto* rankColumn = rankValues(sheet, column, RankValuesDialog::Ties::Average);

	// checks
	QCOMPARE(rankColumn->valueAt(0), 3.);
	QVERIFY(std::isnan(rankColumn->valueAt(1)));
	QCOMPARE(rankColumn->valueAt(2), 1.);
	QCOMPARE(rankColumn->valueAt(3), 2.);
}

/*!
 * masked values are not ranked.
 */
void SpreadsheetGenerateDataTest::testRankMasked() {
	Spreadsheet sheet(QStringLiteral("test"), false);
	auto* column = createRankTestColumn(sheet);
	column->setMasked(1); // 30

	auto* rankColumn = rankValues(sheet, column, RankValuesDialog::Ties::Average);

	// checks
	QCOMPARE(rankColumn->valueAt(0), 1.);
	QVERIFY(std::isnan(rankColumn->valueAt(1)));
	QCOMPARE(rankColumn->valueAt(2), 2.5);
	QCOMPARE(rankColumn->valueAt(3), 2.5);
	QVERIFY(std::isnan(rankColumn->valueAt(4)));
	QCOMPARE(rankColumn->valueAt(5), 4.);
}

/*!
 * rank the values in multiple columns, every column with the ranks is inserted right to its source column.
 * Check also undo and redo.
 */
void SpreadsheetGenerateDataTest::testRankMultipleColumns() {
	Project project;
	auto* sheet = new Spreadsheet(QStringLiteral("test"), false);
	project.addChild(sheet);
	sheet->setColumnCount(2);
	sheet->setRowCount(3);

	auto* col1 = sheet->column(0);
	col1->setName(QStringLiteral("x"));
	col1->setColumnMode(AbstractColumn::ColumnMode::Integer);
	col1->setIntegers({3, 1, 2});

	auto* col2 = sheet->column(1);
	col2->setName(QStringLiteral("y"));
	col2->setValues({0.5, 0.7, 0.1});

	RankValuesDialog dlg(sheet);
	dlg.setColumns(QVector<Column*>{col1, col2});
	dlg.setOrder(RankValuesDialog::Order::Ascending);
	dlg.setTies(RankValuesDialog::Ties::Average);
	dlg.generate();

	// checks
	const auto checkRanks = [sheet]() {
		QCOMPARE(sheet->columnCount(), 4);
		QCOMPARE(sheet->column(0)->name(), QStringLiteral("x"));
		QCOMPARE(sheet->column(1)->name(), QStringLiteral("Rank of x"));
		QCOMPARE(sheet->column(2)->name(), QStringLiteral("y"));
		QCOMPARE(sheet->column(3)->name(), QStringLiteral("Rank of y"));

		const auto* rankColumn1 = sheet->column(1);
		QCOMPARE(rankColumn1->rowCount(), 3);
		QCOMPARE(rankColumn1->valueAt(0), 3.);
		QCOMPARE(rankColumn1->valueAt(1), 1.);
		QCOMPARE(rankColumn1->valueAt(2), 2.);

		const auto* rankColumn2 = sheet->column(3);
		QCOMPARE(rankColumn2->rowCount(), 3);
		QCOMPARE(rankColumn2->valueAt(0), 2.);
		QCOMPARE(rankColumn2->valueAt(1), 3.);
		QCOMPARE(rankColumn2->valueAt(2), 1.);
	};
	checkRanks();

	// undo, the columns with the ranks are removed in one single step
	project.undoStack()->undo();
	QCOMPARE(sheet->columnCount(), 2);
	QCOMPARE(sheet->column(0), col1);
	QCOMPARE(sheet->column(1), col2);

	// redo
	project.undoStack()->redo();
	checkRanks();
}

QTEST_MAIN(SpreadsheetGenerateDataTest)
