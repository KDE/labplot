/***************************************************************************
	File                 : Bar3DPlotDock.cpp
	Project              : LabPlot
	Description          : widget for Bar3DPlot properties
	--------------------------------------------------------------------
	SPDX-FileCopyrightText: 2024-2026 Alexander Semke <alexander.semke@web.de>
	SPDX-FileCopyrightText: 2024 Kuntal Bar <barkuntal6@gmail.com>
	SPDX-License-Identifier: GPL-2.0-or-later
***************************************************************************/

#include "Bar3DPlotDock.h"
#include "TreeViewComboBox.h"
#include "backend/core/AbstractColumn.h"
#include "frontend/widgets/DataColumnsWidget.h"
#include <backend/core/AspectTreeModel.h>

#include <QGridLayout>
#include <QVBoxLayout>

#include <KLocalizedString>

Bar3DPlotDock::Bar3DPlotDock(QWidget* parent)
	: BaseDock(parent) {
	ui.setupUi(this);
	setBaseWidgets(ui.leName, ui.teComment);
	setVisibilityWidgets(ui.chkVisible);
	this->retranslateUi();

	// data-columns widget - add to frameColumns with a layout
	auto* frameLayout = new QVBoxLayout(ui.frameColumns);
	frameLayout->setContentsMargins(0, 0, 0, 0);
	frameLayout->setSpacing(2);
	m_dataColumnsWidget = new DataColumnsWidget(ui.frameColumns);
	frameLayout->addWidget(m_dataColumnsWidget);

	// SIGNALs/SLOTs
	connect(m_dataColumnsWidget, &DataColumnsWidget::dataColumnsChanged, this, &Bar3DPlotDock::dataColumnsChanged);
	connect(ui.cbColumn, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &Bar3DPlotDock::currentColumnChanged);
	connect(ui.kcbColor, &KColorButton::changed, this, &Bar3DPlotDock::colorChanged);
}

void Bar3DPlotDock::setPlots(const QList<Bar3DPlot*>& plots) {
	CONDITIONAL_LOCK_RETURN;
	m_plots = plots;
	m_plot = m_plots.first();
	setAspects(plots);

	// Setup model for column selection
	auto* model = aspectModel();
	model->enablePlottableColumnsOnly(true);
	model->enableShowPlotDesignation(true);
	model->setSelectableAspects({AspectType::Column});

	// Connect to plot signals
	for (auto* plot : m_plots) {
		connect(plot, &Bar3DPlot::dataColumnsChanged, this, &Bar3DPlotDock::plotColumnsChanged);
		connect(plot, &Bar3DPlot::colorsChanged, this, &Bar3DPlotDock::plotColorsChanged);
	}

	CONDITIONAL_RETURN_NO_LOCK;

	// Update UI after lock is released and columns are restored
	m_dataColumnsWidget->setDataColumns(m_plot->dataColumns(), m_plot->dataColumnPaths(), aspectModel());
	updateColumnSelector();
	load();
}

void Bar3DPlotDock::updateColumnSelector() {
	CONDITIONAL_LOCK_RETURN;

	ui.cbColumn->clear();
	const auto& columns = m_plot->dataColumns();
	for (int i = 0; i < columns.size(); ++i) {
		const auto* col = columns[i];
		QString name = col ? col->name() : i18n("Column %1", i + 1);
		ui.cbColumn->addItem(name);
	}

	// Show first column's color
	if (!columns.isEmpty()) {
		ui.cbColumn->setCurrentIndex(0);
		currentColumnChanged(0);
	}

	ui.cbColumn->setEnabled(!columns.isEmpty());
	ui.kcbColor->setEnabled(!columns.isEmpty());
}

void Bar3DPlotDock::retranslateUi() {
	// Translation code if needed
}

void Bar3DPlotDock::dataColumnsChanged(QVector<const AbstractColumn*> columns) {
	CONDITIONAL_LOCK_RETURN;
	for (auto* plot : m_plots)
		plot->setDataColumns(columns);
	updateColumnSelector();
}

void Bar3DPlotDock::currentColumnChanged(int index) {
	CONDITIONAL_LOCK_RETURN;
	if (index < 0)
		return;

	const auto& colors = m_plot->colors();
	if (index < colors.size())
		ui.kcbColor->setColor(colors[index]);
}

//*************************************************************
//**** SLOTs for changes triggered in Bar3DPlotDock ***
//*************************************************************

void Bar3DPlotDock::colorChanged(QColor color) {
	CONDITIONAL_LOCK_RETURN;

	int index = ui.cbColumn->currentIndex();
	if (index < 0)
		return;

	// Update only the selected column's color
	for (auto* plot : m_plots) {
		QVector<QColor> colors = plot->colors();
		if (index < colors.size()) {
			colors[index] = color;
			plot->setColors(colors);
		}
	}
}

//*************************************************************
//******* SLOTs for changes triggered in Bar3DPlot ********
//*************************************************************

void Bar3DPlotDock::plotColumnsChanged(const QVector<const AbstractColumn*>& columns) {
	CONDITIONAL_LOCK_RETURN;
	m_dataColumnsWidget->setDataColumns(columns, m_plot->dataColumnPaths(), aspectModel());
	updateColumnSelector();
}

void Bar3DPlotDock::plotColorsChanged(const QVector<QColor>& colors) {
	CONDITIONAL_LOCK_RETURN;
	if (!colors.isEmpty())
		ui.kcbColor->setColor(colors.first());
}

//*************************************************************
//************************* Settings **************************
//*************************************************************
void Bar3DPlotDock::load() {
	// Column selector will be updated when columns are restored
	// via plotColumnsChanged signal
}

void Bar3DPlotDock::loadConfig(KConfig& config) {
	Q_UNUSED(config)
	// Future: load default plot settings
}
