/*
	File                 : ReplicateValuesDialog.h
	Project              : LabPlot
	Description          : Dialog for replicating the values in spreadsheet columns
	--------------------------------------------------------------------
	SPDX-FileCopyrightText: 2026 Asish Kumar <officialasishkumar@gmail.com>
	SPDX-License-Identifier: GPL-2.0-or-later
*/

#ifndef REPLICATEVALUESDIALOG_H
#define REPLICATEVALUESDIALOG_H

#include "ui_replicatevalueswidget.h"
#include <QDialog>

class Column;
class Spreadsheet;
class QPushButton;

class ReplicateValuesDialog : public QDialog {
	Q_OBJECT

public:
	explicit ReplicateValuesDialog(Spreadsheet*, QWidget* parent = nullptr);
	~ReplicateValuesDialog() override;
	void setColumns(const QVector<Column*>&);

private:
	Ui::ReplicateValuesWidget ui;
	QVector<Column*> m_columns;
	Spreadsheet* m_spreadsheet;
	QPushButton* m_okButton;

	static bool hasValue(const Column*, int row);
	static void copyValues(const Column* source, Column* target, const QVector<int>& rows);

	// functions used in the tests
	void setEachValueCount(int) const;
	void setSequenceCount(int) const;

private Q_SLOTS:
	void replicateValues();

	friend class SpreadsheetGenerateDataTest;
};

#endif
