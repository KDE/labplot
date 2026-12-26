/*
	File                 : PlotDataDialog.h
	Project              : LabPlot
	Description          : Dialog for generating plots for the spreadsheet data
	--------------------------------------------------------------------
	SPDX-FileCopyrightText: 2017-2026 Alexander Semke <alexander.semke@web.de>
	SPDX-License-Identifier: GPL-2.0-or-later
*/

#ifndef PLOTDATADIALOG_H
#define PLOTDATADIALOG_H

#include "backend/matrix/Matrix.h"
#include "backend/core/AbstractColumn.h"
#include "backend/nsl/nsl_sf_stats.h"
#include "backend/worksheet/plots/cartesian/XYAnalysisCurve.h"

namespace Ui {
class PlotDataWidget;
}

#include <QDialog>

class AbstractAspect;
class AspectTreeModel;
class CartesianPlot;
class Column;
class TreeViewComboBox;
class Worksheet;

class QActionGroup;
class QComboBox;

class PlotDataDialog : public QDialog {
	Q_OBJECT

	friend class CartesianPlotTest;

public:
	explicit PlotDataDialog(AbstractAspect*, Plot::PlotType = Plot::PlotType::Line, QWidget* parent = nullptr);
	~PlotDataDialog() override;

	void setSelectedMatrix(Matrix* matrix);
	void setSelectedColumns(QVector<Column*>);
	void setAnalysisAction(XYAnalysisCurve::AnalysisAction);
	void setFitDistribution(nsl_sf_stats_distribution);

private:
	Ui::PlotDataWidget* ui;
	QPushButton* m_okButton;
	AbstractAspect* m_parentAspect;
	TreeViewComboBox* cbExistingPlots;
	TreeViewComboBox* cbExistingWorksheets;
	Matrix* m_matrix{nullptr};
	QVector<Column*> m_columns;
	QVector<Column*> m_selectedColumns;
	QVector<QComboBox*> m_columnComboBoxes;
	AspectTreeModel* m_plotsModel;
	AspectTreeModel* m_worksheetsModel;
	AbstractAspect* m_lastAddedCurve{nullptr};
	Column* m_tickLabelsColumn{nullptr};
	Plot::PlotType m_plotType;
	bool m_basicPlotType{false};

	XYAnalysisCurve::AnalysisAction m_analysisAction{XYAnalysisCurve::AnalysisAction::Differentiation};
	bool m_analysisMode{false};

	nsl_sf_stats_distribution m_fitDistribution{nsl_sf_stats_gaussian};
	bool m_fitDistributionMode{false};

	struct ErrorColumns {
		Column* symmetric{nullptr};
		Column* plus{nullptr};
		Column* minus{nullptr};
	};
	ErrorColumns findErrorColumns(const Column* dataColumn,
								  AbstractColumn::PlotDesignation symmetricDesignation,
								  AbstractColumn::PlotDesignation plusDesignation,
								  AbstractColumn::PlotDesignation minusDesignation) const;

	void processColumnsForXYCurve(const QStringList& columnNames, const QString& xColumnName);
	void processColumnsForHistogram();

	void addCurvesToPlot(CartesianPlot*);
	void addCurvesToPlots(Worksheet*);
	void addCurvesToWorksheets(AbstractAspect*);

	void addCurve(const QString& name, Column* xColumn, Column* yColumn, CartesianPlot*);
	void addSingleSourceColumnPlot(const Column* column, CartesianPlot*);
	void addMultiSourceColumnsPlot(const QVector<const AbstractColumn*>&, CartesianPlot*);

	Column* columnFromComboBox(const QComboBox*) const;
	void populateColumnComboBox(QComboBox*) const;
	AbstractAspect* determineParentFolder() const;
	void adjustWorksheetSize(Worksheet*) const;
	void setAxesTitles(CartesianPlot*, const QString& yColumnName = QString()) const;
	void adjustPadding(CartesianPlot*, const QString& yColumnName, bool firstColumn = false, bool lastColumn = false) const;

	void adjustNewPlotsPadding(const Worksheet*, const QVector<CartesianPlot*>& existingPlots = {}) const;

	void setAxesColumnLabels(CartesianPlot*, const Column*);

	bool plotMatrixSource() { return m_matrix != nullptr; };

private Q_SLOTS:
	void plot();
	void curvePlacementChanged();
	void plotPlacementChanged();
	void checkOkButton();
	void plotSpreadsheet();
	void plotMatrix();
};

#endif
