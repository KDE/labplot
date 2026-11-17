/*
	File                 : RankValuesDialog.cpp
	Project              : LabPlot
	Description          : Dialog for ranking the values in spreadsheet columns
	--------------------------------------------------------------------
	SPDX-FileCopyrightText: 2026 Asish Kumar <officialasishkumar@gmail.com>
	SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "RankValuesDialog.h"
#include "backend/core/Settings.h"
#include "backend/core/column/Column.h"
#include "backend/lib/macros.h"
#include "backend/spreadsheet/Spreadsheet.h"

#include <QDialogButtonBox>
#include <QPushButton>
#include <QWindow>

#include <KLocalizedString>
#include <KWindowConfig>

#include <algorithm>
#include <cmath>

/*!
	\class RankValuesDialog
	\brief Dialog for ranking the values in the selected spreadsheet columns.

	For every selected column a new column with the ranks of its values is inserted right to it.
	Empty and masked values are not ranked, the rank is left empty for them.

	\ingroup frontend
 */
RankValuesDialog::RankValuesDialog(Spreadsheet* s, QWidget* parent)
	: QDialog(parent)
	, m_spreadsheet(s) {
	Q_ASSERT(m_spreadsheet);
	ui.setupUi(this);
	setAttribute(Qt::WA_DeleteOnClose);

	ui.cbOrder->addItem(i18n("Ascending"), static_cast<int>(Order::Ascending));
	ui.cbOrder->addItem(i18n("Descending"), static_cast<int>(Order::Descending));

	QString info = i18n(
		"Order in which the ranks are assigned:"
		"<ul>"
		"<li>Ascending - the smallest value gets the rank 1.</li>"
		"<li>Descending - the largest value gets the rank 1.</li>"
		"</ul>"
		"Text values are ranked alphabetically.");
	ui.lOrder->setToolTip(info);
	ui.cbOrder->setToolTip(info);

	ui.cbTies->addItem(i18n("Average"), static_cast<int>(Ties::Average));
	ui.cbTies->addItem(i18n("Minimum"), static_cast<int>(Ties::Minimum));
	ui.cbTies->addItem(i18n("Maximum"), static_cast<int>(Ties::Maximum));
	ui.cbTies->addItem(i18n("Dense"), static_cast<int>(Ties::Dense));
	ui.cbTies->addItem(i18n("In Order of Appearance"), static_cast<int>(Ties::First));

	info = i18n(
		"Ranks assigned to equal values (ties), shown for the values 10, 20, 20 and 30:"
		"<ul>"
		"<li>Average - the average of the ranks of the equal values: 1, 2.5, 2.5, 4.</li>"
		"<li>Minimum - the smallest of the ranks of the equal values: 1, 2, 2, 4.</li>"
		"<li>Maximum - the largest of the ranks of the equal values: 1, 3, 3, 4.</li>"
		"<li>Dense - like Minimum, but the next different value gets the next rank: 1, 2, 2, 3.</li>"
		"<li>In Order of Appearance - equal values get consecutive ranks in the order they appear in the column: 1, 2, 3, 4.</li>"
		"</ul>");
	ui.lTies->setToolTip(info);
	ui.cbTies->setToolTip(info);

	auto* btnBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
	ui.gridLayout->addWidget(btnBox, 3, 0, 1, 2);
	m_okButton = btnBox->button(QDialogButtonBox::Ok);
	m_okButton->setText(i18n("&Rank"));
	m_okButton->setToolTip(i18n("Rank the values in the selected spreadsheet columns"));
	setWindowTitle(i18nc("@title:window", "Rank Values"));

	connect(btnBox->button(QDialogButtonBox::Cancel), &QPushButton::clicked, this, &RankValuesDialog::close);
	connect(m_okButton, &QPushButton::clicked, this, &RankValuesDialog::generate);
	connect(btnBox, &QDialogButtonBox::accepted, this, &RankValuesDialog::accept);
	connect(btnBox, &QDialogButtonBox::rejected, this, &RankValuesDialog::reject);

	// restore saved settings if available
	KConfigGroup conf = Settings::group(QStringLiteral("RankValuesDialog"));
	setOrder(static_cast<Order>(conf.readEntry("Order", static_cast<int>(Order::Ascending))));
	setTies(static_cast<Ties>(conf.readEntry("Ties", static_cast<int>(Ties::Average))));

	create(); // ensure there's a window created
	if (conf.exists()) {
		KWindowConfig::restoreWindowSize(windowHandle(), conf);
		resize(windowHandle()->size()); // workaround for QTBUG-40584
	} else
		resize(QSize(300, 0).expandedTo(minimumSize()));
}

RankValuesDialog::~RankValuesDialog() {
	// save the current settings
	KConfigGroup conf = Settings::group(QStringLiteral("RankValuesDialog"));
	conf.writeEntry("Order", ui.cbOrder->currentData().toInt());
	conf.writeEntry("Ties", ui.cbTies->currentData().toInt());
	KWindowConfig::saveWindowSize(windowHandle(), conf);
}

void RankValuesDialog::setColumns(const QVector<Column*>& columns) {
	m_columns = columns;

	// resize the dialog to have the minimum height
	layout()->activate();
	resize(QSize(this->width(), 0).expandedTo(minimumSize()));
}

void RankValuesDialog::setOrder(Order order) const {
	const int index = ui.cbOrder->findData(static_cast<int>(order));
	ui.cbOrder->setCurrentIndex(index != -1 ? index : 0);
}

void RankValuesDialog::setTies(Ties ties) const {
	const int index = ui.cbTies->findData(static_cast<int>(ties));
	ui.cbTies->setCurrentIndex(index != -1 ? index : 0);
}

/*!
 * determines the ranks of the values in \c column, the values are read with the getter function \c value.
 * The ranks are written into \c ranks at the positions of the corresponding rows,
 * empty and masked values are not ranked and their ranks are not modified.
 */
template<typename T>
void RankValuesDialog::calculateRanks(const Column* column, T (Column::*value)(int) const, Order order, Ties ties, QVector<double>& ranks) {
	// collect the valid values together with their rows
	const int rowCount = std::min(column->rowCount(), static_cast<int>(ranks.size()));
	const bool text = (column->columnMode() == AbstractColumn::ColumnMode::Text);
	QVector<std::pair<T, int>> values;
	values.reserve(rowCount);
	for (int row = 0; row < rowCount; ++row) {
		if (!column->isValid(row) || column->isMasked(row) || (text && column->textAt(row).isEmpty()))
			continue;
		values.append(std::make_pair((column->*value)(row), row));
	}

	// sort the values, equal values keep the order of their appearance in the column
	const bool ascending = (order == Order::Ascending);
	const auto compare = [ascending](const std::pair<T, int>& a, const std::pair<T, int>& b) {
		return ascending ? a.first < b.first : b.first < a.first;
	};
	std::stable_sort(values.begin(), values.end(), compare);

	// assign the ranks, values at the positions [first, last) in the sorted vector are equal
	const int count = values.size();
	int denseRank = 0;
	for (int first = 0; first < count;) {
		int last = first + 1;
		while (last < count && !compare(values.at(first), values.at(last)))
			++last;

		++denseRank;
		for (int i = first; i < last; ++i) {
			double rankValue = 0.;
			switch (ties) {
			case Ties::Average:
				rankValue = (first + 1 + last) / 2.;
				break;
			case Ties::Minimum:
				rankValue = first + 1;
				break;
			case Ties::Maximum:
				rankValue = last;
				break;
			case Ties::Dense:
				rankValue = denseRank;
				break;
			case Ties::First:
				rankValue = i + 1;
				break;
			}
			ranks[values.at(i).second] = rankValue;
		}

		first = last;
	}
}

void RankValuesDialog::generate() {
	WAIT_CURSOR_AUTO_RESET;
	const auto order = static_cast<Order>(ui.cbOrder->currentData().toInt());
	const auto ties = static_cast<Ties>(ui.cbTies->currentData().toInt());
	const int rowCount = m_spreadsheet->rowCount();

	m_spreadsheet->beginMacro(i18n("%1: rank values", m_spreadsheet->name()));

	for (const auto* column : std::as_const(m_columns)) {
		QVector<double> ranks(rowCount, NAN);
		switch (column->columnMode()) {
		case AbstractColumn::ColumnMode::Double:
			calculateRanks<double>(column, &Column::valueAt, order, ties, ranks);
			break;
		case AbstractColumn::ColumnMode::Integer:
			calculateRanks<int>(column, &Column::integerAt, order, ties, ranks);
			break;
		case AbstractColumn::ColumnMode::BigInt:
			calculateRanks<qint64>(column, &Column::bigIntAt, order, ties, ranks);
			break;
		case AbstractColumn::ColumnMode::Text:
			calculateRanks<QString>(column, &Column::textAt, order, ties, ranks);
			break;
		case AbstractColumn::ColumnMode::DateTime:
		case AbstractColumn::ColumnMode::Month:
		case AbstractColumn::ColumnMode::Day:
			calculateRanks<QDateTime>(column, &Column::dateTimeAt, order, ties, ranks);
			break;
		}

		// insert the column with the ranks right to the source column
		const int index = m_spreadsheet->indexOfChild<Column>(column) + 1;
		m_spreadsheet->insertColumns(index, 1);
		auto* rankColumn = m_spreadsheet->column(index);
		rankColumn->setName(i18n("Rank of %1", column->name()));
		rankColumn->setValues(ranks);
	}

	m_spreadsheet->endMacro();
}
