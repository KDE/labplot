/*
	File                 : ReplicateValuesDialog.cpp
	Project              : LabPlot
	Description          : Dialog for replicating the values in spreadsheet columns
	--------------------------------------------------------------------
	SPDX-FileCopyrightText: 2026 Asish Kumar <officialasishkumar@gmail.com>
	SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "ReplicateValuesDialog.h"
#include "backend/core/Settings.h"
#include "backend/core/column/Column.h"
#include "backend/core/datatypes/DateTime2StringFilter.h"
#include "backend/lib/macros.h"
#include "backend/spreadsheet/Spreadsheet.h"

#include <QDialogButtonBox>
#include <QPushButton>
#include <QWindow>

#include <KLocalization>
#include <KLocalizedString>
#include <KMessageBox>
#include <KWindowConfig>

#include <limits>

/*!
	\class ReplicateValuesDialog
	\brief Dialog for replicating the values in the selected spreadsheet columns.

	Every value is repeated the specified number of times and the resulting sequence of values
	is repeated the specified number of times, e.g. the values a, b, c are replicated to
	a, a, b, b, c, c, a, a, b, b, c, c if each value and the whole sequence are replicated two times.
	The replicated values are written into a new spreadsheet.

	\ingroup frontend
 */
ReplicateValuesDialog::ReplicateValuesDialog(Spreadsheet* s, QWidget* parent)
	: QDialog(parent)
	, m_spreadsheet(s) {
	Q_ASSERT(m_spreadsheet);
	ui.setupUi(this);
	setAttribute(Qt::WA_DeleteOnClose);

	KLocalization::setupSpinBoxFormatString(ui.sbEachValue, ki18ncp("@label:spinbox", "%v time", "%v times"));
	KLocalization::setupSpinBoxFormatString(ui.sbSequence, ki18ncp("@label:spinbox", "%v time", "%v times"));

	QString info = i18n("Number of times every value is repeated, e.g. the values a, b, c replicated two times result in a, a, b, b, c, c.");
	ui.lEachValue->setToolTip(info);
	ui.sbEachValue->setToolTip(info);

	info = i18n("Number of times the whole sequence of values is repeated, e.g. the values a, b, c replicated two times result in a, b, c, a, b, c.");
	ui.lSequence->setToolTip(info);
	ui.sbSequence->setToolTip(info);

	auto* btnBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
	ui.gridLayout->addWidget(btnBox, 3, 0, 1, 2);
	m_okButton = btnBox->button(QDialogButtonBox::Ok);
	m_okButton->setText(i18n("&Replicate"));
	m_okButton->setToolTip(i18n("Replicate the values in the selected spreadsheet columns"));
	setWindowTitle(i18nc("@title:window", "Replicate Values"));

	connect(btnBox->button(QDialogButtonBox::Cancel), &QPushButton::clicked, this, &ReplicateValuesDialog::close);
	connect(m_okButton, &QPushButton::clicked, this, &ReplicateValuesDialog::replicateValues);
	connect(btnBox, &QDialogButtonBox::accepted, this, &ReplicateValuesDialog::accept);
	connect(btnBox, &QDialogButtonBox::rejected, this, &ReplicateValuesDialog::reject);

	// restore saved settings if available
	KConfigGroup conf = Settings::group(QStringLiteral("ReplicateValuesDialog"));
	ui.sbEachValue->setValue(conf.readEntry("EachValue", 2));
	ui.sbSequence->setValue(conf.readEntry("Sequence", 1));

	create(); // ensure there's a window created
	if (conf.exists()) {
		KWindowConfig::restoreWindowSize(windowHandle(), conf);
		resize(windowHandle()->size()); // workaround for QTBUG-40584
	} else
		resize(QSize(300, 0).expandedTo(minimumSize()));
}

ReplicateValuesDialog::~ReplicateValuesDialog() {
	// save the current settings
	KConfigGroup conf = Settings::group(QStringLiteral("ReplicateValuesDialog"));
	conf.writeEntry("EachValue", ui.sbEachValue->value());
	conf.writeEntry("Sequence", ui.sbSequence->value());
	KWindowConfig::saveWindowSize(windowHandle(), conf);
}

void ReplicateValuesDialog::setColumns(const QVector<Column*>& columns) {
	m_columns = columns;

	// resize the dialog to have the minimum height
	layout()->activate();
	resize(QSize(this->width(), 0).expandedTo(minimumSize()));
}

void ReplicateValuesDialog::setEachValueCount(int count) const {
	ui.sbEachValue->setValue(count);
}

void ReplicateValuesDialog::setSequenceCount(int count) const {
	ui.sbSequence->setValue(count);
}

/*!
 * returns \c true if the column \c column has a non-empty value in the row \c row.
 */
bool ReplicateValuesDialog::hasValue(const Column* column, int row) {
	if (!column->isValid(row))
		return false;
	return column->columnMode() != AbstractColumn::ColumnMode::Text || !column->textAt(row).isEmpty();
}

/*!
 * copies the values of the column \c source in the rows \c rows into the column \c target,
 * the value of the row rows.at(i) in \c source is written into the row i in \c target.
 */
void ReplicateValuesDialog::copyValues(const Column* source, Column* target, const QVector<int>& rows) {
	const int count = rows.size();
	switch (source->columnMode()) {
	case AbstractColumn::ColumnMode::Double: {
		QVector<double> values(count);
		for (int i = 0; i < count; ++i)
			values[i] = source->valueAt(rows.at(i));
		target->setValues(values);
		break;
	}
	case AbstractColumn::ColumnMode::Integer: {
		QVector<int> values(count);
		for (int i = 0; i < count; ++i)
			values[i] = source->integerAt(rows.at(i));
		target->setIntegers(values);
		break;
	}
	case AbstractColumn::ColumnMode::BigInt: {
		QVector<qint64> values(count);
		for (int i = 0; i < count; ++i)
			values[i] = source->bigIntAt(rows.at(i));
		target->setBigInts(values);
		break;
	}
	case AbstractColumn::ColumnMode::Text: {
		QVector<QString> values(count);
		for (int i = 0; i < count; ++i)
			values[i] = source->textAt(rows.at(i));
		target->setText(values);
		break;
	}
	case AbstractColumn::ColumnMode::DateTime:
	case AbstractColumn::ColumnMode::Month:
	case AbstractColumn::ColumnMode::Day: {
		QVector<QDateTime> values(count);
		for (int i = 0; i < count; ++i)
			values[i] = source->dateTimeAt(rows.at(i));
		target->setDateTimes(values);
		break;
	}
	}

	// the setters above mark all integer values as valid, keep the empty values empty
	if (source->columnMode() == AbstractColumn::ColumnMode::Integer || source->columnMode() == AbstractColumn::ColumnMode::BigInt) {
		for (int i = 0; i < count; ++i) {
			if (!source->isValid(rows.at(i)))
				target->setValid(i, false);
		}
	}
}

void ReplicateValuesDialog::replicateValues() {
	// determine the number of rows to replicate, empty rows at the end of the columns are not replicated
	int rowCount = 0;
	for (const auto* column : std::as_const(m_columns)) {
		for (int row = column->rowCount() - 1; row >= rowCount; --row) {
			if (hasValue(column, row)) {
				rowCount = row + 1;
				break;
			}
		}
	}

	if (rowCount == 0)
		return;

	const int eachValueCount = ui.sbEachValue->value();
	const int sequenceCount = ui.sbSequence->value();
	const qint64 targetRowCount = static_cast<qint64>(rowCount) * eachValueCount * sequenceCount;
	if (targetRowCount > std::numeric_limits<int>::max()) {
		KMessageBox::error(this,
						   i18n("The number of replicated values (%1) is too large. Please reduce the number of replications.", targetRowCount),
						   i18n("Replicate Values"));
		return;
	}

	WAIT_CURSOR_AUTO_RESET;

	// rows of the source values in the order of the replicated values
	QVector<int> rows;
	rows.reserve(targetRowCount);
	for (int sequence = 0; sequence < sequenceCount; ++sequence) {
		for (int row = 0; row < rowCount; ++row) {
			for (int i = 0; i < eachValueCount; ++i)
				rows << row;
		}
	}

	m_spreadsheet->beginMacro(i18n("%1: replicate values", m_spreadsheet->name()));

	// create the target spreadsheet with one column for every selected column
	auto* targetSpreadsheet = new Spreadsheet(i18n("Replicate of %1", m_spreadsheet->name()));
	targetSpreadsheet->setColumnCount(m_columns.count());
	targetSpreadsheet->setRowCount(rows.count());

	for (int i = 0; i < m_columns.count(); ++i) {
		const auto* source = m_columns.at(i);
		auto* target = targetSpreadsheet->column(i);
		target->setName(source->name());
		target->setColumnMode(source->columnMode());
		target->setPlotDesignation(source->plotDesignation());
		if (source->columnMode() == AbstractColumn::ColumnMode::DateTime) {
			const auto* sourceFilter = static_cast<DateTime2StringFilter*>(source->outputFilter());
			static_cast<DateTime2StringFilter*>(target->outputFilter())->setFormat(sourceFilter->format());
		}
		copyValues(source, target, rows);
	}

	m_spreadsheet->parentAspect()->addChild(targetSpreadsheet);
	m_spreadsheet->endMacro();
}
