/*
	File                 : RankValuesDialog.h
	Project              : LabPlot
	Description          : Dialog for ranking the values in spreadsheet columns
	--------------------------------------------------------------------
	SPDX-FileCopyrightText: 2026 Asish Kumar <officialasishkumar@gmail.com>
	SPDX-License-Identifier: GPL-2.0-or-later
*/

#ifndef RANKVALUESDIALOG_H
#define RANKVALUESDIALOG_H

#include "ui_rankvalueswidget.h"
#include <QDialog>

class Column;
class Spreadsheet;
class QPushButton;

class RankValuesDialog : public QDialog {
	Q_OBJECT

public:
	enum class Order { Ascending, Descending };
	enum class Ties { Average, Minimum, Maximum, Dense, First };

	explicit RankValuesDialog(Spreadsheet*, QWidget* parent = nullptr);
	~RankValuesDialog() override;
	void setColumns(const QVector<Column*>&);

private:
	Ui::RankValuesWidget ui;
	QVector<Column*> m_columns;
	Spreadsheet* m_spreadsheet;
	QPushButton* m_okButton;

	template<typename T>
	static void calculateRanks(const Column*, T (Column::*value)(int) const, Order, Ties, QVector<double>& ranks);

	// functions used in the tests
	void setOrder(Order) const;
	void setTies(Ties) const;

private Q_SLOTS:
	void generate();

	friend class SpreadsheetGenerateDataTest;
};

#endif
