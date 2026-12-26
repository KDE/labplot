/*
	File                 : PlotDataDialog.cpp
	Project              : LabPlot
	Description          : Dialog for generating plots for the spreadsheet data
	--------------------------------------------------------------------
	SPDX-FileCopyrightText: 2017-2026 Alexander Semke <alexander.semke@web.de>
	SPDX-FileCopyrightText: 2022 Stefan Gerlach <stefan.gerlach@uni.kn>
	SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "PlotDataDialog.h"
#include "backend/core/AspectTreeModel.h"
#include "backend/core/Project.h"
#include "backend/core/Settings.h"
#include "backend/core/column/Column.h"
#include "backend/spreadsheet/Spreadsheet.h"
#include "backend/worksheet/Line.h"
#include "backend/worksheet/TextLabel.h"
#include "backend/worksheet/Worksheet.h"
#include "backend/worksheet/plots/cartesian/Axis.h"
#include "backend/worksheet/plots/cartesian/plots.h"
#include "frontend/widgets/TreeViewComboBox.h"

#ifdef HAVE_MQTT
#include "backend/datasources/MQTTTopic.h"
#endif

#include <QDialogButtonBox>
#include <QPushButton>
#include <QWindow>

#include <KConfigGroup>
#include <KWindowConfig>

#include "ui_plotdatawidget.h"

namespace {
enum class CurvePlacement {
	Undefined = 0, // Downward compatibility
	AllInOnePlotArea = 1,
	AllInOwnPlotArea = 2,
};

enum class PlotPlacement {
	Undefined = 0, // Downward compatibility
	ExistingPlotArea = 1,
	ExistingWorksheetNewPlot = 2,
	NewWorksheet = 3,
	NewWorksheets = 4
};
}

/*!
	\class PlotDataDialog
	\brief Dialog for generating plots for the spreadsheet data.

	\ingroup frontend
 */
PlotDataDialog::PlotDataDialog(AbstractAspect* parentAspect, Plot::PlotType type, QWidget* parent)
	: QDialog(parent)
	, ui(new Ui::PlotDataWidget())
	, m_parentAspect(parentAspect)
	, m_plotsModel(new AspectTreeModel(m_parentAspect->project()))
	, m_worksheetsModel(new AspectTreeModel(m_parentAspect->project()))
	, m_plotType(type) {
	setAttribute(Qt::WA_DeleteOnClose);
	setWindowTitle(i18nc("@title:window", "Plot Spreadsheet Data"));
	setWindowIcon(QIcon::fromTheme(QStringLiteral("office-chart-line")));

	m_basicPlotType = (m_plotType == Plot::PlotType::Line || m_plotType == Plot::PlotType::LineHorizontalStep || m_plotType == Plot::PlotType::LineVerticalStep
			|| m_plotType == Plot::PlotType::LineSpline || m_plotType == Plot::PlotType::Scatter || m_plotType == Plot::PlotType::ScatterYError
			|| m_plotType == Plot::PlotType::ScatterXYError || m_plotType == Plot::PlotType::LineSymbol || m_plotType == Plot::PlotType::LineSymbol2PointSegment
			|| m_plotType == Plot::PlotType::LineSymbol3PointSegment);

	auto* mainWidget = new QWidget(this);
	ui->setupUi(mainWidget);

	auto* buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
	m_okButton = buttonBox->button(QDialogButtonBox::Ok);
	m_okButton->setDefault(true);
	m_okButton->setToolTip(i18n("Plot the selected data"));
	m_okButton->setText(i18n("&Plot"));

	auto* layout = new QVBoxLayout(this);
	layout->addWidget(mainWidget);
	layout->addWidget(buttonBox);
	setLayout(layout);

	// create combox boxes for the existing plots and worksheets
	auto* gridLayout = dynamic_cast<QGridLayout*>(ui->gbPlotPlacement->layout());
	cbExistingPlots = new TreeViewComboBox(ui->gbPlotPlacement);
	cbExistingPlots->setMinimumWidth(250); // TODO: use proper sizeHint in TreeViewComboBox
	gridLayout->addWidget(cbExistingPlots, 0, 1, 1, 1);

	cbExistingWorksheets = new TreeViewComboBox(ui->gbPlotPlacement);
	cbExistingWorksheets->setSizePolicy(QSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred));
	gridLayout->addWidget(cbExistingWorksheets, 1, 1, 1, 1);

	cbExistingPlots->setTopLevelClasses({AspectType::Folder, AspectType::Worksheet, AspectType::CartesianPlot});
	m_plotsModel->setSelectableAspects({AspectType::CartesianPlot});
	cbExistingPlots->setModel(m_plotsModel);

	// select the first available plot, if available
	auto plots = m_parentAspect->project()->children<CartesianPlot>(AbstractAspect::ChildIndexFlag::Recursive);
	if (!plots.isEmpty()) {
		const auto* plot = plots.first();
		cbExistingPlots->setCurrentModelIndex(m_plotsModel->modelIndexOfAspect(plot));
	}

	cbExistingWorksheets->setTopLevelClasses({AspectType::Folder, AspectType::Worksheet});
	m_worksheetsModel->setSelectableAspects({AspectType::Worksheet});
	cbExistingWorksheets->setModel(m_worksheetsModel);

	// select the first available worksheet, if available
	auto worksheets = m_parentAspect->project()->children<Worksheet>(AbstractAspect::ChildIndexFlag::Recursive);
	if (!worksheets.isEmpty()) {
		const auto* worksheet = worksheets.first();
		cbExistingWorksheets->setCurrentModelIndex(m_worksheetsModel->modelIndexOfAspect(worksheet));
	}

	// in the grid layout of the scroll area we have on default one row for the x-column,
	// one row for the separating line and one line for the y-column.
	// set the height of this default content as the minimal size of the scroll area.
	gridLayout = dynamic_cast<QGridLayout*>(ui->scrollAreaColumns->widget()->layout());
	int height = 2 * ui->cbXColumn->height() + ui->line->height() + 2 * gridLayout->verticalSpacing() + gridLayout->contentsMargins().top()
		+ gridLayout->contentsMargins().bottom();
	ui->scrollAreaColumns->setMinimumSize(0, height);

	// hide the check box for creation of original data, only shown if analysis curves are to be created
	ui->spacer->changeSize(0, 0);
	ui->chkCreateDataCurve->hide();

	// SIGNALs/SLOTs
	connect(buttonBox, &QDialogButtonBox::accepted, this, [=, this]() {
		hide();
		plot();
	});
	connect(buttonBox, &QDialogButtonBox::rejected, this, &PlotDataDialog::reject);
	connect(buttonBox, &QDialogButtonBox::accepted, this, &PlotDataDialog::accept);
	connect(ui->rbCurvePlacementAllInOnePlotArea, &QRadioButton::toggled, this, &PlotDataDialog::curvePlacementChanged);
	connect(ui->rbCurvePlacementAllInOwnPlotArea, &QRadioButton::toggled, this, &PlotDataDialog::curvePlacementChanged);
	connect(ui->rbPlotPlacementExistingPlotArea, &QRadioButton::toggled, this, &PlotDataDialog::plotPlacementChanged);
	connect(ui->rbPlotPlacementExistingWorksheet, &QRadioButton::toggled, this, &PlotDataDialog::plotPlacementChanged);
	connect(ui->rbPlotPlacementNewWorksheet, &QRadioButton::toggled, this, &PlotDataDialog::plotPlacementChanged);
	connect(cbExistingPlots, &TreeViewComboBox::currentModelIndexChanged, this, &PlotDataDialog::checkOkButton);
	connect(cbExistingWorksheets, &TreeViewComboBox::currentModelIndexChanged, this, &PlotDataDialog::checkOkButton);

	// restore saved settings if available
	create(); // ensure there's a window created
	KConfigGroup conf = Settings::group(QStringLiteral("PlotDataDialog"));
	ui->rbPlotPlacementNewWorksheet->setChecked(true); // default, because this can be always the case
	if (conf.exists()) {
		auto curvePlacement = static_cast<CurvePlacement>(conf.readEntry("CurvePlacement", (int)CurvePlacement::AllInOnePlotArea));
		switch (curvePlacement) {
		case CurvePlacement::AllInOwnPlotArea:
			ui->rbCurvePlacementAllInOwnPlotArea->setChecked(true);
			break;
		case CurvePlacement::AllInOnePlotArea: // fall through
		case CurvePlacement::Undefined:
			ui->rbCurvePlacementAllInOnePlotArea->setChecked(true);
			break;
		}

		auto plotPlacement = static_cast<PlotPlacement>(conf.readEntry("PlotPlacement", (int)PlotPlacement::NewWorksheet));
		if (plotPlacement == PlotPlacement::Undefined)
			plotPlacement = PlotPlacement::NewWorksheet; // downward compatibility

		if (plotPlacement == PlotPlacement::ExistingPlotArea && !plots.isEmpty())
			ui->rbPlotPlacementExistingPlotArea->setChecked(true);
		else if (plotPlacement == PlotPlacement::ExistingWorksheetNewPlot && !worksheets.isEmpty())
			ui->rbPlotPlacementExistingWorksheet->setChecked(true);
		else if (plotPlacement == PlotPlacement::NewWorksheet)
			ui->rbPlotPlacementNewWorksheet->setChecked(true);
		else
			ui->rbPlotPlacementNewWorksheets->setChecked(true);

		curvePlacementChanged(); // call this to enable/disable widgets according to the loaded settings

		KWindowConfig::restoreWindowSize(windowHandle(), conf);
		resize(windowHandle()->size()); // workaround for QTBUG-40584
	} else
		resize(QSize(0, 0).expandedTo(minimumSize()));
}

PlotDataDialog::~PlotDataDialog() {
	// save current settings
	KConfigGroup conf = Settings::group(QStringLiteral("PlotDataDialog"));
	auto curvePlacement = CurvePlacement::AllInOnePlotArea;
	if (ui->rbCurvePlacementAllInOnePlotArea->isChecked())
		curvePlacement = CurvePlacement::AllInOnePlotArea;
	else // (ui->rbCurvePlacementAllInOwnPlotArea->isChecked())
		curvePlacement = CurvePlacement::AllInOwnPlotArea;
	conf.writeEntry("CurvePlacement", (int)curvePlacement);

	auto plotAreaPlacement = PlotPlacement::NewWorksheet;
	if (ui->rbPlotPlacementExistingPlotArea->isChecked())
		plotAreaPlacement = PlotPlacement::ExistingPlotArea;
	else if (ui->rbPlotPlacementExistingWorksheet->isChecked())
		plotAreaPlacement = PlotPlacement::ExistingWorksheetNewPlot;
	else if (ui->rbPlotPlacementNewWorksheet->isChecked())
		plotAreaPlacement = PlotPlacement::NewWorksheet;
	else
		plotAreaPlacement = PlotPlacement::NewWorksheets;
	conf.writeEntry("PlotPlacement", (int)plotAreaPlacement);

	KWindowConfig::saveWindowSize(windowHandle(), conf);

	delete m_plotsModel;
	delete m_worksheetsModel;
	delete ui;
}

void PlotDataDialog::setAnalysisAction(XYAnalysisCurve::AnalysisAction action) {
	m_analysisAction = action;
	m_analysisMode = true;
	ui->spacer->changeSize(0, 40);
	ui->chkCreateDataCurve->show();
}

void PlotDataDialog::setFitDistribution(nsl_sf_stats_distribution distribution) {
	m_fitDistribution = distribution;
	m_fitDistributionMode = true;
}

void PlotDataDialog::setSelectedMatrix(Matrix* matrix) {
	m_matrix = matrix;

	ui->gbCurvePlacement->setVisible(false);

	ui->lYColumn->setVisible(false);
	ui->cbYColumn->setVisible(false);

	ui->lXColumn->setText(i18n("Matrix:"));
	ui->cbXColumn->addItem(m_matrix->name(), QVariant::fromValue(static_cast<void*>(m_matrix)));
	ui->cbXColumn->setEnabled(false); // No possibility to change because we have only one matrix
}

void PlotDataDialog::setSelectedColumns(QVector<Column*> selectedColumns) {
	m_selectedColumns = selectedColumns;

	// for bar plots and lollipop plots, extract the first text column to use as tick labels on the x-axis
	if (m_plotType == Plot::PlotType::BarPlot || m_plotType == Plot::PlotType::LollipopPlot) {
		for (auto* col : selectedColumns) {
			if (col->columnMode() == AbstractColumn::ColumnMode::Text) {
				m_tickLabelsColumn = col;
				break;
			}
		}
	}

	// skip error and non-plottable columns
	for (auto* col : selectedColumns) {
		if ((col->plotDesignation() == AbstractColumn::PlotDesignation::X || col->plotDesignation() == AbstractColumn::PlotDesignation::Y
			 || col->plotDesignation() == AbstractColumn::PlotDesignation::NoDesignation)
			&& col->isPlottable())
			m_columns << col;
	}

	// disable everything if the spreadsheet doesn't have any columns to plot
	if (m_columns.isEmpty()) {
		ui->gbCurvePlacement->setEnabled(false);
		ui->gbPlotPlacement->setEnabled(false);
		return;
	}

	// determine the column names
	// and the name of the first column having "X" as the plot designation (relevant for xy-curves only)
	QStringList columnNames;
	QString xColumnName;
	for (const Column* column : m_columns) {
		columnNames << column->name();
		if (m_basicPlotType && xColumnName.isEmpty() && column->plotDesignation() == AbstractColumn::PlotDesignation::X)
			xColumnName = column->name();
	}

	if (m_basicPlotType && xColumnName.isEmpty()) {
		// no X-column was selected -> look for the first non-selected X-column left to the first selected column
		const auto& columns = m_parentAspect->children<Column>();
		int index = columns.indexOf(selectedColumns.first()) - 1;
		for (int i = index; i >= 0; --i) {
			auto* column = columns.at(i);
			if (column->plotDesignation() == AbstractColumn::PlotDesignation::X && column->isPlottable()) {
				xColumnName = column->name();
				m_columns.prepend(column);
				columnNames.prepend(xColumnName);
				break;
			}
		}

		if (xColumnName.isEmpty()) {
			// no X-column was found left to the first selected column -> look right to the last selected column
			index = columns.indexOf(selectedColumns.last()) + 1;
			for (int i = index; i < columns.count(); ++i) {
				auto* column = columns.at(i);
				if (column->plotDesignation() == AbstractColumn::PlotDesignation::X && column->isPlottable()) {
					xColumnName = column->name();
					m_columns.prepend(column);
					columnNames.prepend(xColumnName);
					break;
				}
			}
		}
	}

	if (m_basicPlotType && !m_fitDistributionMode)
		processColumnsForXYCurve(columnNames, xColumnName);
	else
		processColumnsForHistogram();

	// resize the scroll area to show five ComboBoxes at maximum without showing the scroll bars
	int size = m_columnComboBoxes.size() >= 5 ? 5 : m_columnComboBoxes.size();
	int height = size * ui->cbXColumn->height();
	auto* layout = dynamic_cast<QGridLayout*>(ui->scrollAreaColumns->widget()->layout());
	if (layout) {
		height += (size + 1) * layout->verticalSpacing();
		if (m_basicPlotType)
			height += layout->verticalSpacing(); // one more spacing for the separating line
	}
	ui->scrollAreaColumns->setMinimumSize(ui->scrollAreaColumns->width(), height);

	plotPlacementChanged();
}

void PlotDataDialog::processColumnsForXYCurve(const QStringList& columnNames, const QString& xColumnName) {
	m_columnComboBoxes << ui->cbXColumn;
	m_columnComboBoxes << ui->cbYColumn;

	// ui-widget only has one combobox for the y-data -> add additional comboboxes dynamically if required
	if (m_columns.size() > 2) {
		auto* gridLayout = dynamic_cast<QGridLayout*>(ui->scrollAreaColumns->widget()->layout());
		for (int i = 2; i < m_columns.size(); ++i) {
			QLabel* label = new QLabel(i18n("Y-data"));
			auto* comboBox = new QComboBox();
			gridLayout->addWidget(label, i + 1, 0, 1, 1);
			gridLayout->addWidget(comboBox, i + 1, 2, 1, 1);
			m_columnComboBoxes << comboBox;
		}
	} else {
		// two columns provided, only one curve is possible -> hide the curve placement options
		ui->rbCurvePlacementAllInOnePlotArea->setChecked(true);
		ui->gbCurvePlacement->hide();
		ui->gbPlotPlacement->setTitle(i18n("Add Plot to"));
	}

	// show all selected/available columns in the data comboboxes.
	// the columns are attached to the items as data (in addition to the column names) since
	// column names alone are not guaranteed to be unique, e.g. when plotting columns
	// coming from different spreadsheets that happen to have columns with identical names.
	for (auto* const comboBox : m_columnComboBoxes)
		populateColumnComboBox(comboBox);

	if (!xColumnName.isEmpty()) {
		// show in the X-data combobox the first column having X as the plot designation
		const int xColumnIndex = columnNames.indexOf(xColumnName);
		ui->cbXColumn->setCurrentIndex(xColumnIndex);

		// for the remaining columns, show them in the comboboxes for the Y-data
		// Note: columns with error designations are automatically bound to curves in addCurve()
		int yColumnIndex = 1; // the index of the first Y-data comboBox in m_columnComboBoxes
		for (int i = 0; i < columnNames.size(); ++i) {
			if (i != xColumnIndex) {
				QComboBox* comboBox = m_columnComboBoxes[yColumnIndex];
				comboBox->setCurrentIndex(i);
				yColumnIndex++;
			}
		}
	} else {
		// no column with "x plot designation" is selected, simply show all columns in the order they were selected.
		// first selected column will serve as the x-column.
		for (int i = 0; i < columnNames.size(); ++i)
			m_columnComboBoxes[i]->setCurrentIndex(i);
	}
}

/*!
 * processes columns for cases where one single column
 * is required per "plot" (histogram, boxplot, etc.)
 * */
void PlotDataDialog::processColumnsForHistogram() {
	ui->line->hide();
	ui->spacer->changeSize(0, 0);
	ui->chkCreateDataCurve->hide();

	// for bar/lollipop plots with a text column, show it in the X combobox as "Labels"
	if (m_tickLabelsColumn && (m_plotType == Plot::PlotType::BarPlot || m_plotType == Plot::PlotType::LollipopPlot)) {
		ui->lXColumn->setText(i18n("Labels"));
		ui->cbXColumn->addItem(m_tickLabelsColumn->name());
		ui->cbXColumn->setCurrentIndex(0);
		ui->cbXColumn->setEnabled(false);
		// cbXColumn is not added to m_columnComboBoxes — it's the labels column, not data
	} else {
		// use the already available cbXColumn combo box as the first data column
		ui->lXColumn->setText(i18n("Data"));
		m_columnComboBoxes << ui->cbXColumn;
		populateColumnComboBox(ui->cbXColumn);
		ui->cbXColumn->setCurrentIndex(0);
	}

	if (m_columns.size() == 1 && !m_tickLabelsColumn) {
		// one column provided, only one histogram is possible
		//-> hide the curve placement options and the scroll areas for further columns
		ui->lYColumn->hide();
		ui->cbYColumn->hide();
		ui->rbCurvePlacementAllInOnePlotArea->setChecked(true);
		ui->gbCurvePlacement->hide();
		ui->gbPlotPlacement->setTitle(i18n("Add Plot to"));
		ui->scrollAreaColumns->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	} else if (m_columns.size() == 1 && m_tickLabelsColumn) {
		// one data column + tick labels column: one plot, but show the data combobox
		ui->lYColumn->setText(i18n("Data"));
		m_columnComboBoxes << ui->cbYColumn;
		populateColumnComboBox(ui->cbYColumn);
		ui->cbYColumn->setCurrentIndex(0);
		ui->rbCurvePlacementAllInOnePlotArea->setChecked(true);
		ui->gbCurvePlacement->hide();
		ui->gbPlotPlacement->setTitle(i18n("Add Plot to"));
		ui->scrollAreaColumns->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	} else {
		const int firstDataIndex = m_tickLabelsColumn ? 0 : 1;
		ui->gbPlotPlacement->setTitle(i18n("Add Plots to"));
		ui->scrollAreaColumns->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);

		// use the already available cbYColumn combo box
		ui->lYColumn->setText(i18n("Data"));
		m_columnComboBoxes << ui->cbYColumn;
		populateColumnComboBox(ui->cbYColumn);
		ui->cbYColumn->setCurrentIndex(firstDataIndex);

		// add a ComboBox for every further column to be plotted
		auto* gridLayout = dynamic_cast<QGridLayout*>(ui->scrollAreaColumns->widget()->layout());
		const int rowOffset = m_tickLabelsColumn ? 2 : 1; // row 0: X/Labels, row 1: line, row 2: Y/first data
		for (int i = firstDataIndex + 1; i < m_columns.size(); ++i) {
			auto* label = new QLabel(i18n("Data"));
			auto* comboBox = new QComboBox();
			gridLayout->addWidget(label, i + rowOffset, 0, 1, 1);
			gridLayout->addWidget(comboBox, i + rowOffset, 2, 1, 1);
			populateColumnComboBox(comboBox);
			comboBox->setCurrentIndex(i);
			m_columnComboBoxes << comboBox;
		}
	}
}

void PlotDataDialog::plot() {
	WAIT_CURSOR_AUTO_RESET;
	if (plotMatrixSource())
		plotMatrix();
	else
		plotSpreadsheet();
}

void PlotDataDialog::plotMatrix() {
	m_parentAspect->project()->setSuppressAspectAddedSignal(true);

	auto add_plot = [this](CartesianPlot* plot) {
		switch (m_plotType) {
		case Plot::PlotType::Heatmap: {
			auto* heatmap = new Heatmap(m_matrix->name());
			heatmap->setSuppressRetransform(true);
			heatmap->setDataSource(Heatmap::DataSource::Matrix);
			heatmap->setMatrix(m_matrix);
			heatmap->setSuppressRetransform(false);
			plot->addHeatmap(heatmap);
		}
		default: {}
		}
	};

	if (ui->rbPlotPlacementExistingPlotArea->isChecked()) {
		// add curves to an existing plot
		auto* plot = static_cast<CartesianPlot*>(cbExistingPlots->currentAspect());
		plot->beginMacro(i18n("Plot Area - %1", m_parentAspect->name()));
		add_plot(plot);
		plot->endMacro();
	} else if (ui->rbPlotPlacementExistingWorksheet->isChecked()) {
		// add curves to a new plot in an existing worksheet
		auto* worksheet = static_cast<Worksheet*>(cbExistingWorksheets->currentAspect());
		const auto& existingPlots = worksheet->children<CartesianPlot>();
		worksheet->beginMacro(i18n("Worksheet - %1", m_parentAspect->name()));

		auto* plot = new CartesianPlot(i18n("Plot Area - %1", m_parentAspect->name()));
		plot->setType(CartesianPlot::Type::FourAxes);
		worksheet->addChild(plot);
		add_plot(plot);
		setAxesTitles(plot);

		adjustNewPlotsPadding(worksheet, existingPlots);
		worksheet->endMacro();
	} else if (ui->rbPlotPlacementNewWorksheet->isChecked()) { // add curves to a new plot in a new worksheet
		// determine the parent folder first where the worksheet will be added as a child
		auto* parent = determineParentFolder();
		parent->beginMacro(i18n("Plot data from %1", m_parentAspect->name()));
		auto* worksheet = new Worksheet(i18n("Worksheet - %1", m_parentAspect->name()));
		parent->addChild(worksheet);

		auto* plot = new CartesianPlot(i18n("Plot Area - %1", m_parentAspect->name()));
		plot->setType(CartesianPlot::Type::FourAxes);
		worksheet->addChild(plot);
		add_plot(plot);
		setAxesTitles(plot);
		adjustNewPlotsPadding(worksheet);

		parent->endMacro();
	} else if (ui->rbPlotPlacementNewWorksheets->isChecked()) { // add curves to a new plot in a new worksheet for each of them
		// determine the parent folder first where the new worksheets will be added as children
		auto* parent = determineParentFolder();

		parent->beginMacro(i18n("Plot data from %1", m_parentAspect->name()));
		addCurvesToWorksheets(parent);
		parent->endMacro();
	}

	// if new curves are created via this dialog, select the parent plot
	m_parentAspect->project()->setSuppressAspectAddedSignal(false);
	QString path = m_matrix->parentAspect()->path();
	Q_EMIT m_parentAspect->project()->requestNavigateTo(path);

}

void PlotDataDialog::plotSpreadsheet() {
	m_parentAspect->project()->setSuppressAspectAddedSignal(true);
	m_lastAddedCurve = nullptr;

	if (ui->rbPlotPlacementExistingPlotArea->isChecked()) {
		// add curves to an existing plot
		auto* plot = static_cast<CartesianPlot*>(cbExistingPlots->currentAspect());
		plot->beginMacro(i18n("Plot Area - %1", m_parentAspect->name()));
		addCurvesToPlot(plot);
		plot->endMacro();
	} else if (ui->rbPlotPlacementExistingWorksheet->isChecked()) {
		// add curves to a new plot in an existing worksheet
		auto* worksheet = static_cast<Worksheet*>(cbExistingWorksheets->currentAspect());
		const auto& existingPlots = worksheet->children<CartesianPlot>();
		worksheet->beginMacro(i18n("Worksheet - %1", m_parentAspect->name()));

		if (ui->rbCurvePlacementAllInOnePlotArea->isChecked()) {
			// all curves in one plot
			auto* plot = new CartesianPlot(i18n("Plot Area - %1", m_parentAspect->name()));
			plot->setType(CartesianPlot::Type::FourAxes);
			worksheet->addChild(plot);
			if (m_columnComboBoxes.count() == 2)
				setAxesColumnLabels(plot, columnFromComboBox(m_columnComboBoxes.at(1)));

			addCurvesToPlot(plot);
			setAxesTitles(plot);
		} else {
			// one plot per curve
			addCurvesToPlots(worksheet);
		}
		adjustNewPlotsPadding(worksheet, existingPlots);
		worksheet->endMacro();
	} else if (ui->rbPlotPlacementNewWorksheet->isChecked()) { // add curves to a new plot in a new worksheet
		// determine the parent folder first where the worksheet will be added as a child
		auto* parent = determineParentFolder();
		parent->beginMacro(i18n("Plot data from %1", m_parentAspect->name()));
		auto* worksheet = new Worksheet(i18n("Worksheet - %1", m_parentAspect->name()));
		parent->addChild(worksheet);

		if (ui->rbCurvePlacementAllInOnePlotArea->isChecked()) {
			// all curves in one plot
			auto* plot = new CartesianPlot(i18n("Plot Area - %1", m_parentAspect->name()));
			plot->setType(CartesianPlot::Type::FourAxes);
			worksheet->addChild(plot);
			if (m_columnComboBoxes.count() == 2)
				setAxesColumnLabels(plot, columnFromComboBox(m_columnComboBoxes.at(1)));
			addCurvesToPlot(plot);
			setAxesTitles(plot);
		} else {
			// one plot per curve
			addCurvesToPlots(worksheet);
		}

		// when creating a new worksheet with many plots it can happen the place available for the data in the plot
		// is small and the result created here doesn't look nice. To avoid this and as a quick a dirty workaround,
		// we increase the size of the worksheet so the plots have a certain minimal size.
		// TODO:
		// A more sophisticated and better logic would require further adjustments for properties like plot area
		// paddings, the font size of axis ticks and title labels, etc. Also, this logic should be applied maybe if
		// we add plots to an already created worksheet.
		adjustWorksheetSize(worksheet);
		adjustNewPlotsPadding(worksheet);

		parent->endMacro();
	} else if (ui->rbPlotPlacementNewWorksheets->isChecked()) { // add curves to a new plot in a new worksheet for each of them
		// determine the parent folder first where the new worksheets will be added as children
		auto* parent = determineParentFolder();

		parent->beginMacro(i18n("Plot data from %1", m_parentAspect->name()));
		addCurvesToWorksheets(parent);
		parent->endMacro();
	}

	// if new curves are created via this dialog, select the parent plot of the last added curve in the project explorer.
	// if a custom fit is being done, select the last created fit curve independent of the number of created curves.
	m_parentAspect->project()->setSuppressAspectAddedSignal(false);
	if (m_lastAddedCurve) {
		QString path;
		if (!m_analysisMode) {
			path = m_lastAddedCurve->parentAspect()->path();
		} else {
			if (m_analysisAction == XYAnalysisCurve::AnalysisAction::FitCustom)
				path = m_lastAddedCurve->path();
			else
				path = m_lastAddedCurve->parentAspect()->path();
		}

		Q_EMIT m_parentAspect->project()->requestNavigateTo(path);
	}
}

Column* PlotDataDialog::columnFromComboBox(const QComboBox* comboBox) const {
	return static_cast<Column*>(comboBox->currentData().value<void*>());
}

/*!
 * determines the parent folder where new worksheet(s) created by this dialog should be added as children.
 */
AbstractAspect* PlotDataDialog::determineParentFolder() const {
	auto* parent = m_parentAspect->parentAspect();
	if (!parent) {
		// m_parentAspect doesn't have a parent, e.g. it's the top level project itself
		// (used when plotting columns coming from different spreadsheets) -> add the new
		// worksheet(s) as a child of m_parentAspect directly.
		return m_parentAspect;
	}

	if (parent->type() == AspectType::Spreadsheet || parent->type() == AspectType::Workbook)
		parent = parent->parentAspect();
	else if (parent->type() == AspectType::DatapickerCurve)
		parent = parent->parentAspect()->parentAspect();
#ifdef HAVE_MQTT
	else if (dynamic_cast<MQTTTopic*>(m_parentAspect))
		parent = m_parentAspect->project();
#endif
	return parent;
}

/*!
 * populates \c comboBox with the names of all selected columns in \c m_columns.
 * the column pointer is attached to every item as data since column names alone
 * are not guaranteed to be unique, e.g. when plotting columns coming from
 * different spreadsheets that happen to have columns with identical names.
 */
void PlotDataDialog::populateColumnComboBox(QComboBox* comboBox) const {
	for (auto* column : m_columns)
		comboBox->addItem(column->name(), QVariant::fromValue(static_cast<void*>(column)));
}

/*!
 * * for the selected columns in this dialog, creates a curve in the already existing plot \c plot.
 */
void PlotDataDialog::addCurvesToPlot(CartesianPlot* plot) {
	QApplication::processEvents(QEventLoop::AllEvents, 100);
	switch (m_plotType) {
	case Plot::PlotType::Line:
	case Plot::PlotType::LineHorizontalStep:
	case Plot::PlotType::LineVerticalStep:
	case Plot::PlotType::LineSpline:
	case Plot::PlotType::Scatter:
	case Plot::PlotType::ScatterYError:
	case Plot::PlotType::ScatterXYError:
	case Plot::PlotType::LineSymbol:
	case Plot::PlotType::LineSymbol2PointSegment:
	case Plot::PlotType::LineSymbol3PointSegment:
	case Plot::PlotType::Formula: {
		Column* xColumn = columnFromComboBox(ui->cbXColumn);
		for (auto* comboBox : m_columnComboBoxes) {
			const QString& name = comboBox->currentText();
			Column* yColumn = columnFromComboBox(comboBox);

			// if only one column was selected, allow to use this column for x and for y.
			// otherwise, don't assign xColumn to y
			if (yColumn == xColumn) {
				if (m_columns.size() == 1) {
					addCurve(name, xColumn, yColumn, plot);
					break;
				} else
					continue;
			}

			addCurve(name, xColumn, yColumn, plot);
		}
		break;
	}
	case Plot::PlotType::Heatmap: {
		Column* xColumn = columnFromComboBox(ui->cbXColumn);
		for (auto* comboBox : m_columnComboBoxes) {
			const QString& name = comboBox->currentText();
			Column* yColumn = columnFromComboBox(comboBox);

			const auto create_heatmap = [plot](const QString& name, AbstractColumn* xColumn, AbstractColumn* yColumn) {
				auto* heatmap = new Heatmap(name);
				heatmap->setSuppressRetransform(true);
				heatmap->setDataSource(Heatmap::DataSource::Spreadsheet);
				heatmap->setXColumn(xColumn);
				heatmap->setYColumn(yColumn);
				heatmap->setSuppressRetransform(false);
				plot->addChild(heatmap);
			};

		   // if only one column was selected, allow to use this column for x and for y.
		   // otherwise, don't assign xColumn to y
			if (yColumn == xColumn) {
				if (m_columns.size() == 1) {
					create_heatmap(name, xColumn, yColumn);
					break;
				} else
					continue;
			}

			create_heatmap(name, xColumn, yColumn);
		}
	}
	case Plot::PlotType::Histogram:
	case Plot::PlotType::KDEPlot:
	case Plot::PlotType::QQPlot:
	case Plot::PlotType::ProcessBehaviorChart:
	case Plot::PlotType::RunChart:
	case Plot::PlotType::ParetoChart: {
		for (auto* comboBox : m_columnComboBoxes) {
			const auto* column = columnFromComboBox(comboBox);
			addSingleSourceColumnPlot(column, plot);
		}
		break;
	}
	case Plot::PlotType::BoxPlot:
	case Plot::PlotType::BarPlot:
	case Plot::PlotType::LollipopPlot: {
		QVector<const AbstractColumn*> columns;
		for (auto* comboBox : m_columnComboBoxes)
			columns << columnFromComboBox(comboBox);

		addMultiSourceColumnsPlot(columns, plot);
		break;
	}
	}

	// TODO: check if it really needs to update all ranges
	plot->dataChanged(-1, -1);
}

/*!
 * for the selected columns in this dialog, creates a plot and a curve in the already existing worksheet \c worksheet.
 */
void PlotDataDialog::addCurvesToPlots(Worksheet* worksheet) {
	QApplication::processEvents(QEventLoop::AllEvents, 100);
	worksheet->setSuppressLayoutUpdate(true);

	switch (m_plotType) {
	case Plot::PlotType::Line:
	case Plot::PlotType::LineHorizontalStep:
	case Plot::PlotType::LineVerticalStep:
	case Plot::PlotType::LineSpline:
	case Plot::PlotType::Scatter:
	case Plot::PlotType::ScatterYError:
	case Plot::PlotType::ScatterXYError:
	case Plot::PlotType::LineSymbol:
	case Plot::PlotType::LineSymbol2PointSegment:
	case Plot::PlotType::LineSymbol3PointSegment:
	case Plot::PlotType::Formula: {
		auto* xColumn = columnFromComboBox(ui->cbXColumn);
		for (auto* comboBox : m_columnComboBoxes) {
			const QString& name = comboBox->currentText();
			auto* yColumn = columnFromComboBox(comboBox);
			if (yColumn == xColumn)
				continue;

			auto* plot = new CartesianPlot(i18n("Plot Area %1", name));
			plot->setType(CartesianPlot::Type::FourAxes);
			worksheet->addChild(plot);
			setAxesColumnLabels(plot, yColumn);
			addCurve(name, xColumn, yColumn, plot);
			plot->scaleAuto(-1, -1);
			plot->retransform();

			// adjust padding and axis titles
			const bool first = (comboBox == m_columnComboBoxes.at(1));
			const bool last = (comboBox == m_columnComboBoxes.last());
			adjustPadding(plot, name, first, last);
		}
		break;
	}
	case Plot::PlotType::Histogram:
	case Plot::PlotType::KDEPlot:
	case Plot::PlotType::QQPlot:
	case Plot::PlotType::ProcessBehaviorChart:
	case Plot::PlotType::RunChart:
	case Plot::PlotType::ParetoChart: {
		for (auto* comboBox : m_columnComboBoxes) {
			const auto& name = comboBox->currentText();
			const auto* column = columnFromComboBox(comboBox);

			auto* plot = new CartesianPlot(i18n("Plot Area %1", name));
			plot->setType(CartesianPlot::Type::FourAxes);
			worksheet->addChild(plot);
			addSingleSourceColumnPlot(column, plot);
			plot->scaleAuto(-1, -1);
			plot->retransform();

			// adjust padding and axis titles
			const bool first = (comboBox == m_columnComboBoxes.first());
			const bool last = (comboBox == m_columnComboBoxes.last());
			adjustPadding(plot, name, first, last);
		}
		break;
	}
	case Plot::PlotType::BoxPlot:
	case Plot::PlotType::BarPlot:
	case Plot::PlotType::LollipopPlot: {
		for (auto* comboBox : m_columnComboBoxes) {
			const QString& name = comboBox->currentText();
			auto* column = columnFromComboBox(comboBox);

			auto* plot = new CartesianPlot(i18n("Plot Area %1", name));
			plot->setType(CartesianPlot::Type::FourAxes);
			worksheet->addChild(plot);
			addMultiSourceColumnsPlot(QVector<const AbstractColumn*>{column}, plot);
			plot->scaleAuto(-1, -1);
			plot->retransform();

			// adjust padding and axis titles
			const bool first = (comboBox == m_columnComboBoxes.first());
			const bool last = (comboBox == m_columnComboBoxes.last());
			adjustPadding(plot, name, first, last);
		}
		break;
	}
	}

	worksheet->setSuppressLayoutUpdate(false);
	worksheet->updateLayout();
}

/*!
 * for the selected columns in this dialog, creates a plot area and a curve with the plot area being placed in a new worksheet under \c parent.
 */
void PlotDataDialog::addCurvesToWorksheets(AbstractAspect* parent) {
	QApplication::processEvents(QEventLoop::AllEvents, 100);

	switch (m_plotType) {
	case Plot::PlotType::Line:
	case Plot::PlotType::LineHorizontalStep:
	case Plot::PlotType::LineVerticalStep:
	case Plot::PlotType::LineSpline:
	case Plot::PlotType::Scatter:
	case Plot::PlotType::ScatterYError:
	case Plot::PlotType::ScatterXYError:
	case Plot::PlotType::LineSymbol:
	case Plot::PlotType::LineSymbol2PointSegment:
	case Plot::PlotType::LineSymbol3PointSegment:
	case Plot::PlotType::Formula: {
		Column* xColumn = columnFromComboBox(ui->cbXColumn);
		for (auto* comboBox : m_columnComboBoxes) {
			const QString& name = comboBox->currentText();
			Column* yColumn = columnFromComboBox(comboBox);
			if (yColumn == xColumn)
				continue;

			auto* worksheet = new Worksheet(i18n("Worksheet - %1", name));
			parent->addChild(worksheet);

			auto* plot = new CartesianPlot(i18n("Plot Area %1", name));
			plot->setType(CartesianPlot::Type::FourAxes);
			worksheet->addChild(plot);
			setAxesColumnLabels(plot, yColumn);
			addCurve(name, xColumn, yColumn, plot);
			plot->scaleAuto(-1, -1);
			plot->retransform();
			setAxesTitles(plot, name);
			adjustNewPlotsPadding(worksheet);
		}
		break;
	}
	case Plot::PlotType::Histogram:
	case Plot::PlotType::KDEPlot:
	case Plot::PlotType::QQPlot:
	case Plot::PlotType::ProcessBehaviorChart:
	case Plot::PlotType::RunChart:
	case Plot::PlotType::ParetoChart: {
		for (auto* comboBox : m_columnComboBoxes) {
			const QString& name = comboBox->currentText();
			const auto* column = columnFromComboBox(comboBox);

			auto* worksheet = new Worksheet(i18n("Worksheet - %1", name));
			parent->addChild(worksheet);

			auto* plot = new CartesianPlot(i18n("Plot Area %1", name));
			plot->setType(CartesianPlot::Type::FourAxes);
			setAxesTitles(plot, name);
			worksheet->addChild(plot);
			addSingleSourceColumnPlot(column, plot);
			plot->scaleAuto(-1, -1);
			plot->retransform();
			adjustNewPlotsPadding(worksheet);
		}
		break;
	}
	case Plot::PlotType::BoxPlot:
	case Plot::PlotType::BarPlot:
	case Plot::PlotType::LollipopPlot: {
		for (auto* comboBox : m_columnComboBoxes) {
			const QString& name = comboBox->currentText();
			Column* column = columnFromComboBox(comboBox);

			auto* worksheet = new Worksheet(i18n("Worksheet - %1", name));
			parent->addChild(worksheet);

			auto* plot = new CartesianPlot(i18n("Plot Area %1", name));
			plot->setType(CartesianPlot::Type::FourAxes);
			worksheet->addChild(plot);
			addMultiSourceColumnsPlot(QVector<const AbstractColumn*>{column}, plot);
			plot->scaleAuto(-1, -1);
			plot->retransform();
			setAxesTitles(plot, name);
			adjustNewPlotsPadding(worksheet);
		}
		break;
	}
	}
}

/*!
 * helper function that does the actual creation of the curve and adding it as child to the \c plot.
 */
void PlotDataDialog::addCurve(const QString& name, Column* xColumn, Column* yColumn, CartesianPlot* plot) {
	const auto xErrors = findErrorColumns(xColumn,
										  AbstractColumn::PlotDesignation::XError,
										  AbstractColumn::PlotDesignation::XErrorPlus,
										  AbstractColumn::PlotDesignation::XErrorMinus);

	const auto yErrors = findErrorColumns(yColumn,
										  AbstractColumn::PlotDesignation::YError,
										  AbstractColumn::PlotDesignation::YErrorPlus,
										  AbstractColumn::PlotDesignation::YErrorMinus);

	if (!m_analysisMode) {
		auto* curve = new XYCurve(name);
		curve->setSuppressRetransform(true);
		curve->setXColumn(xColumn);
		curve->setYColumn(yColumn);
		curve->setPlotType(m_plotType);

		auto* errorBar = curve->errorBar();
		if (yErrors.plus && yErrors.minus) {
			errorBar->setYErrorType(ErrorBar::ErrorType::Asymmetric);
			errorBar->setYPlusColumn(yErrors.plus);
			errorBar->setYMinusColumn(yErrors.minus);
		} else if (yErrors.plus) {
			errorBar->setYErrorType(ErrorBar::ErrorType::Asymmetric);
			errorBar->setYPlusColumn(yErrors.plus);
		} else if (yErrors.minus) {
			errorBar->setYErrorType(ErrorBar::ErrorType::Asymmetric);
			errorBar->setYMinusColumn(yErrors.minus);
		} else if (yErrors.symmetric) {
			errorBar->setYErrorType(ErrorBar::ErrorType::Symmetric);
			errorBar->setYPlusColumn(yErrors.symmetric);
		}

		if (xErrors.plus && xErrors.minus) {
			errorBar->setXErrorType(ErrorBar::ErrorType::Asymmetric);
			errorBar->setXPlusColumn(xErrors.plus);
			errorBar->setXMinusColumn(xErrors.minus);
		} else if (xErrors.plus) {
			errorBar->setXErrorType(ErrorBar::ErrorType::Asymmetric);
			errorBar->setXPlusColumn(xErrors.plus);
		} else if (xErrors.minus) {
			errorBar->setXErrorType(ErrorBar::ErrorType::Asymmetric);
			errorBar->setXMinusColumn(xErrors.minus);
		} else if (xErrors.symmetric) {
			errorBar->setXErrorType(ErrorBar::ErrorType::Symmetric);
			errorBar->setXPlusColumn(xErrors.symmetric);
		}

		curve->setSuppressRetransform(false);
		plot->addChild(curve);
		m_lastAddedCurve = curve;
	} else {
		bool createDataCurve = ui->chkCreateDataCurve->isChecked();
		XYCurve* curve = nullptr;
		if (createDataCurve) {
			curve = new XYCurve(name);
			curve->setSuppressRetransform(true);
			curve->setXColumn(xColumn);
			curve->setYColumn(yColumn);
			curve->setPlotType(Plot::PlotType::Line);

			auto* errorBar = curve->errorBar();
			if (yErrors.plus && yErrors.minus) {
				errorBar->setYErrorType(ErrorBar::ErrorType::Asymmetric);
				errorBar->setYPlusColumn(yErrors.plus);
				errorBar->setYMinusColumn(yErrors.minus);
			} else if (yErrors.plus) {
				errorBar->setYErrorType(ErrorBar::ErrorType::Asymmetric);
				errorBar->setYPlusColumn(yErrors.plus);
			} else if (yErrors.minus) {
				errorBar->setYErrorType(ErrorBar::ErrorType::Asymmetric);
				errorBar->setYMinusColumn(yErrors.minus);
			} else if (yErrors.symmetric) {
				errorBar->setYErrorType(ErrorBar::ErrorType::Symmetric);
				errorBar->setYPlusColumn(yErrors.symmetric);
			}

			if (xErrors.plus && xErrors.minus) {
				errorBar->setXErrorType(ErrorBar::ErrorType::Asymmetric);
				errorBar->setXPlusColumn(xErrors.plus);
				errorBar->setXMinusColumn(xErrors.minus);
			} else if (xErrors.plus) {
				errorBar->setXErrorType(ErrorBar::ErrorType::Asymmetric);
				errorBar->setXPlusColumn(xErrors.plus);
			} else if (xErrors.minus) {
				errorBar->setXErrorType(ErrorBar::ErrorType::Asymmetric);
				errorBar->setXMinusColumn(xErrors.minus);
			} else if (xErrors.symmetric) {
				errorBar->setXErrorType(ErrorBar::ErrorType::Symmetric);
				errorBar->setXPlusColumn(xErrors.symmetric);
			}

			curve->setSuppressRetransform(false);
			plot->addChild(curve);
			m_lastAddedCurve = curve;
		}

		XYAnalysisCurve* analysisCurve = nullptr;
		switch (m_analysisAction) {
		case XYAnalysisCurve::AnalysisAction::FitLinear:
		case XYAnalysisCurve::AnalysisAction::FitPower:
		case XYAnalysisCurve::AnalysisAction::FitExp1:
		case XYAnalysisCurve::AnalysisAction::FitExp2:
		case XYAnalysisCurve::AnalysisAction::FitInvExp:
		case XYAnalysisCurve::AnalysisAction::FitGauss:
		case XYAnalysisCurve::AnalysisAction::FitCauchyLorentz:
		case XYAnalysisCurve::AnalysisAction::FitTan:
		case XYAnalysisCurve::AnalysisAction::FitTanh:
		case XYAnalysisCurve::AnalysisAction::FitErrFunc:
		case XYAnalysisCurve::AnalysisAction::FitCustom:
			analysisCurve = new XYFitCurve(i18nc("Curve fitting", "Fit to '%1'", name));
			static_cast<XYFitCurve*>(analysisCurve)->initFitData(m_analysisAction);
			if (xErrors.symmetric)
				static_cast<XYFitCurve*>(analysisCurve)->setXErrorColumn(xErrors.symmetric);
			if (yErrors.symmetric)
				static_cast<XYFitCurve*>(analysisCurve)->setYErrorColumn(yErrors.symmetric);
			break;
		case XYAnalysisCurve::AnalysisAction::FitPiecewiseLinear:
			analysisCurve = new XYPiecewiseLinearFitCurve(i18nc("Curve fitting", "Piecewise Linear Fit to '%1'", name));
			break;
		case XYAnalysisCurve::AnalysisAction::Differentiation:
			analysisCurve = new XYDifferentiationCurve(i18n("Derivative of '%1'", name));
			break;
		case XYAnalysisCurve::AnalysisAction::Integration:
			analysisCurve = new XYIntegrationCurve(i18n("Integral of '%1'", name));
			break;
		case XYAnalysisCurve::AnalysisAction::Interpolation:
			analysisCurve = new XYInterpolationCurve(i18n("Interpolation of '%1'", name));
			break;
		case XYAnalysisCurve::AnalysisAction::Smoothing:
			analysisCurve = new XYSmoothCurve(i18n("Smoothing of '%1'", name));
			break;
		case XYAnalysisCurve::AnalysisAction::FourierFilter:
			analysisCurve = new XYFourierFilterCurve(i18n("Fourier Filter of '%1'", name));
			break;
		case XYAnalysisCurve::AnalysisAction::FourierTransform:
			analysisCurve = new XYFourierTransformCurve(i18n("Fourier Transform of '%1'", name));
			break;
		case XYAnalysisCurve::AnalysisAction::HilbertTransform:
			analysisCurve = new XYHilbertTransformCurve(i18n("Hilbert Transform of '%1'", name));
			break;
		case XYAnalysisCurve::AnalysisAction::Convolution:
			analysisCurve = new XYConvolutionCurve(i18n("Convolution of '%1'", name));
			break;
		case XYAnalysisCurve::AnalysisAction::Correlation:
			analysisCurve = new XYCorrelationCurve(i18n("Correlation of '%1'", name));
			break;
		case XYAnalysisCurve::AnalysisAction::LineSimplification:
			analysisCurve = new XYLineSimplificationCurve(i18n("Simplification of '%1'", name));
			break;
		case XYAnalysisCurve::AnalysisAction::BaselineCorrection:
			analysisCurve = new XYBaselineCorrectionCurve(i18n("Baseline Correction of '%1'", name));
			break;
		case XYAnalysisCurve::AnalysisAction::Function:
			// Function case - not typically used in this context
			break;
		}

		if (analysisCurve != nullptr) {
			analysisCurve->setSuppressRetransform(true);
			analysisCurve->setXDataColumn(xColumn);
			analysisCurve->setYDataColumn(yColumn);
			if (m_analysisAction != XYAnalysisCurve::AnalysisAction::FitCustom) // no custom fit-model set yet, no need to recalculate
				analysisCurve->recalculate();
			analysisCurve->setSuppressRetransform(false);
			plot->addChild(analysisCurve);
			m_lastAddedCurve = analysisCurve;
		}
	}
}

void PlotDataDialog::addSingleSourceColumnPlot(const Column* column, CartesianPlot* plotArea) {
	const QString& name = column->name();
	QApplication::processEvents(QEventLoop::AllEvents, 100);
	Plot* plot{nullptr};
	if (m_plotType == Plot::PlotType::Histogram) {
		if (!m_fitDistributionMode) {
			auto* hist = new Histogram(name);
			hist->setDataColumn(column);
			plot = hist;
		} else {
			// histogram
			auto* histogram = new Histogram(i18n("Probability Density of '%1'", name));
			histogram->setNormalization(Histogram::Normalization::ProbabilityDensity);
			histogram->setDataColumn(column);
			plotArea->addChild(histogram);

			// set fit model category and type and initialize fit
			auto* fitCurve = new XYFitCurve(i18nc("Curve fitting", "Distribution Fit to '%1'", name));
			fitCurve->setDataSourceType(XYAnalysisCurve::DataSourceType::Histogram);
			fitCurve->setDataSourceHistogram(histogram);

			auto fitData = fitCurve->fitData();
			fitData.modelCategory = nsl_fit_model_distribution;
			fitData.modelType = (int)m_fitDistribution;
			fitData.algorithm = nsl_fit_algorithm_ml; // ML distribution fit
			XYFitCurve::initFitData(fitData);
			fitCurve->setFitData(fitData);

			fitCurve->recalculate();
			plot = fitCurve;
		}
	} else if (m_plotType == Plot::PlotType::KDEPlot) {
		auto* kdePlot = new KDEPlot(name);
		kdePlot->setDataColumn(column);
		plot = kdePlot;
	} else if (m_plotType == Plot::PlotType::QQPlot) {
		auto* qqPlot = new QQPlot(name);
		qqPlot->setDataColumn(column);
		plot = qqPlot;
	} else if (m_plotType == Plot::PlotType::ProcessBehaviorChart) {
		auto* chart = new ProcessBehaviorChart(name);
		chart->setDataColumn(column);
		plot = chart;
	} else if (m_plotType == Plot::PlotType::RunChart) {
		auto* chart = new RunChart(name);
		chart->setDataColumn(column);
		plot = chart;
	} else if (m_plotType == Plot::PlotType::ParetoChart) {
		auto* chart = new ParetoChart(name);
		chart->setDataColumn(column);
		plot = chart;
	}

	if (plot) {
		plotArea->addChild(plot);
		m_lastAddedCurve = plot;
	}
}

void PlotDataDialog::addMultiSourceColumnsPlot(const QVector<const AbstractColumn*>& columns, CartesianPlot* plotArea) {
	QString name;
	if (columns.size() > 1) {
		if (m_plotType == Plot::PlotType::BoxPlot)
			name = i18n("Box Plot");
		else if (m_plotType == Plot::PlotType::BarPlot)
			name = i18n("Bar Plot");
		else if (m_plotType == Plot::PlotType::LollipopPlot)
			name = i18n("Bar Plot");
	} else
		name = columns.constFirst()->name();

	QApplication::processEvents(QEventLoop::AllEvents, 100);
	Plot* plot{nullptr};

	switch (m_plotType) {
		case Plot::PlotType::BoxPlot: {
			auto* boxPlot = new BoxPlot(name);
			boxPlot->setSuppressRetransform(true);
			boxPlot->setDataColumns(columns);
			boxPlot->setSuppressRetransform(false);
			plot = boxPlot;
		}
		case Plot::PlotType::BarPlot: {
			auto* barPlot = new BarPlot(name);
			barPlot->setSuppressRetransform(true);
			barPlot->setDataColumns(columns);
			barPlot->setSuppressRetransform(false);
			plot = barPlot;
		}
		case Plot::PlotType::LollipopPlot: {
			auto* lollipopPlot = new LollipopPlot(name);
			lollipopPlot->setSuppressRetransform(true);
			lollipopPlot->setDataColumns(columns);
			lollipopPlot->setSuppressRetransform(false);
			plot = lollipopPlot;
		}
		default: {}
	}

	if (plot) {
		plotArea->addChild(plot);
		m_lastAddedCurve = plot;
	}
}

void PlotDataDialog::adjustWorksheetSize(Worksheet* worksheet) const {
	// adjust the sizes
	const auto layout = worksheet->layout();
	const auto plots = worksheet->children<CartesianPlot>();
	const int count = plots.size();
	const double minSize = 4.0;
	switch (layout) {
	case Worksheet::Layout::NoLayout:
	case Worksheet::Layout::VerticalLayout: {
		if (layout == Worksheet::Layout::NoLayout)
			worksheet->setLayout(Worksheet::Layout::VerticalLayout);

		const auto plot = plots.constFirst();
		double height = Worksheet::convertFromSceneUnits(plot->rect().height(), Worksheet::Unit::Centimeter);
		if (height < 4.) {
			double newHeight = worksheet->layoutTopMargin() + worksheet->layoutBottomMargin() + (count - 1) * worksheet->layoutHorizontalSpacing()
				+ count * Worksheet::convertToSceneUnits(minSize, Worksheet::Unit::Centimeter);
			QRectF newRect = worksheet->pageRect();
			newRect.setHeight(round(newHeight));
			worksheet->setPageRect(newRect);
		}
		break;
	}
	case Worksheet::Layout::HorizontalLayout: {
		const auto plot = plots.constFirst();
		double width = Worksheet::convertFromSceneUnits(plot->rect().width(), Worksheet::Unit::Centimeter);
		if (width < 4.) {
			double newWidth = worksheet->layoutLeftMargin() + worksheet->layoutRightMargin() + (count - 1) * worksheet->layoutVerticalSpacing()
				+ count * Worksheet::convertToSceneUnits(minSize, Worksheet::Unit::Centimeter);
			QRectF newRect = worksheet->pageRect();
			newRect.setWidth(round(newWidth));
			worksheet->setPageRect(newRect);
		}
		break;
	}
	case Worksheet::Layout::GridLayout: {
		const auto plot = plots.constFirst();
		double width = Worksheet::convertFromSceneUnits(plot->rect().width(), Worksheet::Unit::Centimeter);
		double height = Worksheet::convertFromSceneUnits(plot->rect().height(), Worksheet::Unit::Centimeter);
		if (width < 4. || height < 4.) {
			QRectF newRect = worksheet->pageRect();
			if (height < 4.) {
				double newHeight = worksheet->layoutTopMargin() + worksheet->layoutBottomMargin() + (count - 1) * worksheet->layoutHorizontalSpacing()
					+ count * Worksheet::convertToSceneUnits(minSize, Worksheet::Unit::Centimeter);
				newRect.setHeight(round(newHeight));
			} else {
				double newWidth = worksheet->layoutLeftMargin() + worksheet->layoutRightMargin() + (count - 1) * worksheet->layoutVerticalSpacing()
					+ count * Worksheet::convertToSceneUnits(minSize, Worksheet::Unit::Centimeter);
				newRect.setWidth(round(newWidth));
			}
			worksheet->setPageRect(newRect);
		}
		break;
	}
	}
}

void PlotDataDialog::setAxesColumnLabels(CartesianPlot* plot, const Column* column) {
	// Use value labels if possible
	if (column && column->valueLabelsInitialized()) {
		auto* axis = plot->verticalAxis();
		if (axis) {
			axis->setMajorTicksType(Axis::TicksType::CustomColumnLabels);
			axis->setMajorTicksColumn(column);
		}
	}
}

/*!
* sets the axes titles of the plot according to the selected columns and the plot type,
* called after new plots were added to the plot area.
*/
void PlotDataDialog::setAxesTitles(CartesianPlot* plot, const QString& name) const {
	DEBUG(Q_FUNC_INFO)
	auto* horizontalAxis = plot->horizontalAxis();
	auto* verticalAxis = plot->verticalAxis();
	if (!horizontalAxis || !verticalAxis)
		return;

	switch (m_plotType) {
	case Plot::PlotType::Line:
	case Plot::PlotType::LineHorizontalStep:
	case Plot::PlotType::LineVerticalStep:
	case Plot::PlotType::LineSpline:
	case Plot::PlotType::Scatter:
	case Plot::PlotType::ScatterYError:
	case Plot::PlotType::ScatterXYError:
	case Plot::PlotType::LineSymbol:
	case Plot::PlotType::LineSymbol2PointSegment:
	case Plot::PlotType::LineSymbol3PointSegment:
	case Plot::PlotType::Formula: {
		// x-axis title
		const QString& xColumnName = ui->cbXColumn->currentText();
		horizontalAxis->title()->setText(xColumnName);

		// y-axis title
		if (!name.isEmpty()) {
			// multiple columns are plotted with "one curve per plot",
			// the function is called with the column name.
			// use it for the x-axis title
			verticalAxis->title()->setText(name);
		} else if (m_columnComboBoxes.size() == 2) {
			// if we only have one single y-column to plot, we can set the title of the y-axes
			const QString& yColumnName = m_columnComboBoxes[1]->currentText();
			verticalAxis->title()->setText(yColumnName);
		}

		break;
	}
	case Plot::PlotType::Histogram:
	case Plot::PlotType::KDEPlot: {
		// x-axis title
		if (!name.isEmpty()) {
			// multiple columns are plotted with "one curve per plot",
			// the function is called with the column name.
			// use it for the x-axis title
			horizontalAxis->title()->setText(name);
		} else if (m_columnComboBoxes.size() == 1) {
			const QString& yColumnName = m_columnComboBoxes.constFirst()->currentText();
			horizontalAxis->title()->setText(yColumnName);
		}

		// y-axis title
		if (m_plotType == Plot::PlotType::Histogram)
			verticalAxis->title()->setText(i18n("Frequency"));
		else
			verticalAxis->title()->setText(i18n("Density"));

		break;
	}
	case Plot::PlotType::QQPlot: {
		// x-axis title
		horizontalAxis->title()->setText(i18n("Theoretical Quantiles"));

		// y-axis title
		verticalAxis->title()->setText(i18n("Sample Quantiles"));

		break;
	}
	case Plot::PlotType::BoxPlot: {
		auto* boxPlot = static_cast<BoxPlot*>(m_lastAddedCurve);
		auto orientation = boxPlot->orientation();

		// number of box plots per plot:
		int count = 1; // 1 if we create a separate plot for every box plot
		if (ui->rbCurvePlacementAllInOnePlotArea->isChecked())
			count = m_columnComboBoxes.count(); // all box plots in one single plot

		// set the range of the plot and the number of ticks manually.
		// the n-th box plot is positioned at x=n and has the width=0.5 in logical coordinatates.
		// manually set the range to (0.5, n+0.5) and ajdust the number of ticks starting at 0.5
		// to make sure we have every tick precisely under the middle of the box plot
		const auto xIndex = plot->coordinateSystem(boxPlot->coordinateSystemIndex())->index(Dimension::X);
		const auto yIndex = plot->coordinateSystem(boxPlot->coordinateSystemIndex())->index(Dimension::Y);
		Range<double> range(0.5, count + 0.5);
		if (orientation == WorksheetElement::Orientation::Vertical)
			plot->setRange(Dimension::X, xIndex, range);
		else
			plot->setRange(Dimension::Y, yIndex, range);

		const auto& axes = plot->children<Axis>();
		for (auto* axis : axes) {
			if (axis->orientation() != orientation) {
				axis->setMajorTicksType(Axis::TicksType::Spacing);
				axis->setMajorTicksSpacing(1.);
				axis->setMajorTickStartOffset(0.5);
				axis->setMinorTicksNumber(0);
			}
			axis->title()->setText(QString()); // no title
		}

		// y-axis title
		for (auto* axis : axes) {
			if (axis->orientation() == Axis::Orientation::Vertical) {
				if (!name.isEmpty()) {
					// multiple columns are plotted with "one curve per plot",
					// the function is called with the column name.
					// use it for the x-axis title
					axis->title()->setText(name);
				} else if (count == 1) {
					const QString& yColumnName = m_columnComboBoxes.constFirst()->currentText();
					axis->title()->setText(yColumnName);
				}
				break;
			}
		}
		break;
	}
	case Plot::PlotType::BarPlot:
	case Plot::PlotType::LollipopPlot: {
		WorksheetElement::Orientation orientation;
		if (m_plotType == Plot::PlotType::BarPlot) {
			auto* barPlot = static_cast<BarPlot*>(m_lastAddedCurve);
			orientation = barPlot->orientation();
		} else {
			auto* lollipopPlot = static_cast<LollipopPlot*>(m_lastAddedCurve);
			orientation = lollipopPlot->orientation();
		}

		plot->setNiceExtend(false);

		const auto& axes = plot->children<Axis>();
		for (auto* axis : axes) {
			if (axis->orientation() != orientation) {
				axis->setMajorTicksType(Axis::TicksType::Spacing);
				axis->setMajorTickStartOffset(0.5);
				axis->setMajorTicksSpacing(1.);
				axis->setMinorTicksDirection(Axis::noTicks);
				if (m_tickLabelsColumn) {
					axis->setLabelsTextType(Axis::LabelsTextType::CustomValues);
					axis->setLabelsTextColumn(m_tickLabelsColumn);
				} else
					axis->setLabelsPosition(Axis::LabelsPosition::NoLabels);
			}
			axis->title()->setText(QString()); // no title
		}
		break;
	}
	case Plot::PlotType::ProcessBehaviorChart:
	case Plot::PlotType::RunChart: {
		plot->setNiceExtend(false);
		plot->setRightPadding(plot->horizontalPadding()); // do symmetric padding horizontally to have enough space for values labels in PBC

		// x-axis title
		horizontalAxis->title()->setText(i18n("Sample"));

		// y-axis title
		if (!name.isEmpty()) {
			// multiple columns are plotted with "one curve per plot",
			// the function is called with the column name.
			// use it for the x-axis title
			verticalAxis->title()->setText(name);
		} else if (m_columnComboBoxes.size() == 1) {
			const QString& yColumnName = m_columnComboBoxes.constFirst()->currentText();
			verticalAxis->title()->setText(yColumnName);
		}
	}
	case Plot::PlotType::ParetoChart: {
		// no need to set here anything, the axis titles are fixed and independent of the selected column names 
		// and are set when adding a new pareto chat in CartesianPlot::addPlot().
		break;
	}
	}
}

/*!
 * makes sure there is enough space for the labels and titles of the axes in the plots newly created in \c worksheet.
 * This is done once after the plots were created with their final size, data and axis titles. \c existingPlots are not changed.
 */
void PlotDataDialog::adjustNewPlotsPadding(const Worksheet* worksheet, const QVector<CartesianPlot*>& existingPlots) const {
	auto plots = worksheet->children<CartesianPlot>();
	plots.removeIf([&existingPlots](CartesianPlot* plot) {
		return existingPlots.contains(plot);
	});

	double left = 0., right = 0.;
	for (auto* plot : std::as_const(plots)) {
		plot->adjustPadding();
		plot->adjustPaddingHorizontalAxes();
		left = std::max(left, plot->horizontalPadding());
		right = std::max(right, plot->rightPadding());
	}

	// use the same padding for plots placed below each other to keep their axes aligned
	if (plots.size() > 1 && worksheet->layout() == Worksheet::Layout::VerticalLayout) {
		for (auto* plot : std::as_const(plots)) {
			plot->setUndoAware(false);
			plot->setSymmetricPadding(false);
			plot->setHorizontalPadding(left);
			plot->setRightPadding(right);
			plot->setUndoAware(true);
		}
	}
}

void PlotDataDialog::adjustPadding(CartesianPlot* plot, const QString& name, bool firstColumn, bool lastColumn) const {
	plot->setSymmetricPadding(false);
	if (lastColumn) {
		setAxesTitles(plot, name);
		plot->setVerticalPadding(Worksheet::convertToSceneUnits(0.3, Worksheet::Unit::Centimeter));
	} else {
		plot->horizontalAxis()->title()->setText(QString());
		plot->horizontalAxis()->setLabelsPosition(Axis::LabelsPosition::NoLabels);
		plot->setBottomPadding(Worksheet::convertToSceneUnits(0.3, Worksheet::Unit::Centimeter));

		if (!firstColumn) // reduce also the top-padding for non-first y-columns
			plot->setVerticalPadding(Worksheet::convertToSceneUnits(0.3, Worksheet::Unit::Centimeter));
	}
}

// ################################################################
// ########################## Slots ###############################
// ################################################################
void PlotDataDialog::curvePlacementChanged() {
	if (ui->rbCurvePlacementAllInOnePlotArea->isChecked()) {
		ui->rbPlotPlacementExistingPlotArea->setEnabled(true);
		ui->rbPlotPlacementNewWorksheets->setEnabled(false);
		ui->rbPlotPlacementExistingWorksheet->setText(i18n("New Plot Area in an Existing Worksheet"));
		ui->rbPlotPlacementNewWorksheet->setText(i18n("New Plot Area in a New Worksheet"));

		if (ui->rbPlotPlacementNewWorksheets->isChecked())
			ui->rbPlotPlacementNewWorksheet->setChecked(true);
	} else {
		ui->rbPlotPlacementExistingPlotArea->setEnabled(false);
		ui->rbPlotPlacementNewWorksheets->setEnabled(true);
		ui->rbPlotPlacementExistingWorksheet->setText(i18n("New Plot Areas in an Existing Worksheet"));
		ui->rbPlotPlacementNewWorksheet->setText(i18n("New Plot Areas in a New Worksheet"));

		if (ui->rbPlotPlacementExistingPlotArea->isChecked())
			ui->rbPlotPlacementExistingWorksheet->setChecked(true);
	}
}

void PlotDataDialog::plotPlacementChanged() {
	if (ui->rbPlotPlacementExistingPlotArea->isChecked()) {
		cbExistingPlots->setEnabled(true);
		cbExistingWorksheets->setEnabled(false);
	} else if (ui->rbPlotPlacementExistingWorksheet->isChecked()) {
		cbExistingPlots->setEnabled(false);
		cbExistingWorksheets->setEnabled(true);
	} else {
		cbExistingPlots->setEnabled(false);
		cbExistingWorksheets->setEnabled(false);
	}

	checkOkButton();
}

void PlotDataDialog::checkOkButton() {
	bool enable = false;
	QString msg;
	if ((m_basicPlotType && (ui->cbXColumn->currentIndex() == -1 || ui->cbYColumn->currentIndex() == -1))
		|| (m_plotType == Plot::PlotType::Histogram && ui->cbXColumn->currentIndex() == -1))
		msg = i18n("No data selected to plot.");
	else if (ui->rbPlotPlacementExistingPlotArea->isChecked()) {
		enable = (cbExistingPlots->currentAspect() != nullptr);
		if (!enable)
			msg = i18n("An already existing plot area has to be selected.");
	} else if (ui->rbPlotPlacementExistingWorksheet->isChecked()) {
		enable = (cbExistingWorksheets->currentAspect() != nullptr);
		if (!enable)
			msg = i18n("An already existing worksheet has to be selected.");
	} else
		enable = true;

	m_okButton->setEnabled(enable);
	if (enable)
		m_okButton->setToolTip(i18n("Close the dialog and plot the data."));
	else
		m_okButton->setToolTip(msg);
}

PlotDataDialog::ErrorColumns PlotDataDialog::findErrorColumns(const Column* dataColumn,
															  AbstractColumn::PlotDesignation symmetricDesignation,
															  AbstractColumn::PlotDesignation plusDesignation,
															  AbstractColumn::PlotDesignation minusDesignation) const {
	ErrorColumns errCols;
	if (!dataColumn)
		return errCols;

	const auto* parent = dataColumn->parentAspect();
	const auto& siblingCols = parent ? parent->children<Column>() : m_selectedColumns;
	int idx = siblingCols.indexOf(const_cast<Column*>(dataColumn));
	if (idx == -1)
		return errCols;

	// 1. Scan forward from the data column up to the next data column
	for (int i = idx + 1; i < siblingCols.size(); ++i) {
		auto* sibling = siblingCols.at(i);
		if (!m_selectedColumns.isEmpty() && !m_selectedColumns.contains(sibling))
			break;

		auto pd = sibling->plotDesignation();
		if (pd == AbstractColumn::PlotDesignation::X || pd == AbstractColumn::PlotDesignation::Y || pd == AbstractColumn::PlotDesignation::Z
			|| pd == AbstractColumn::PlotDesignation::NoDesignation)
			break;

		if (pd == symmetricDesignation && !errCols.symmetric)
			errCols.symmetric = sibling;
		else if (pd == plusDesignation && !errCols.plus)
			errCols.plus = sibling;
		else if (pd == minusDesignation && !errCols.minus)
			errCols.minus = sibling;
	}

	// 2. If nothing found forward, check immediately to the left
	if (!errCols.symmetric && !errCols.plus && !errCols.minus && idx > 0) {
		auto* sibling = siblingCols.at(idx - 1);
		if (m_selectedColumns.isEmpty() || m_selectedColumns.contains(sibling)) {
			auto pd = sibling->plotDesignation();
			if (pd == symmetricDesignation)
				errCols.symmetric = sibling;
			else if (pd == plusDesignation) {
				errCols.plus = sibling;
				if (idx > 1) {
					auto* sibling2 = siblingCols.at(idx - 2);
					if ((m_selectedColumns.isEmpty() || m_selectedColumns.contains(sibling2)) && sibling2->plotDesignation() == minusDesignation)
						errCols.minus = sibling2;
				}
			} else if (pd == minusDesignation) {
				errCols.minus = sibling;
				if (idx > 1) {
					auto* sibling2 = siblingCols.at(idx - 2);
					if ((m_selectedColumns.isEmpty() || m_selectedColumns.contains(sibling2)) && sibling2->plotDesignation() == plusDesignation)
						errCols.plus = sibling2;
				}
			}
		}
	}

	// 3. If still nothing found, check if there is an unambiguous single error column of matching type in the selection
	if (!errCols.symmetric && !errCols.plus && !errCols.minus) {
		int countData = 0;
		for (auto* col : m_selectedColumns) {
			if (col->plotDesignation() == dataColumn->plotDesignation())
				countData++;
		}
		if (countData == 1) {
			for (auto* col : m_selectedColumns) {
				if (col->plotDesignation() == symmetricDesignation) {
					errCols.symmetric = col;
					break;
				} else if (col->plotDesignation() == plusDesignation && !errCols.plus)
					errCols.plus = col;
				else if (col->plotDesignation() == minusDesignation && !errCols.minus)
					errCols.minus = col;
			}
		}
	}

	return errCols;
}
