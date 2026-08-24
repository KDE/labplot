/*
	File                 : GuiObserver.h
	Project              : LabPlot
	Description          : GUI observer
	--------------------------------------------------------------------
	SPDX-FileCopyrightText: 2010-2025 Alexander Semke <alexander.semke@web.de>
	SPDX-License-Identifier: GPL-2.0-or-later
*/

#ifndef GUIOBSERVER_H
#define GUIOBSERVER_H

#include <QObject>

class MainWin;
class AbstractAspect;

class BaseDock;
class AspectDock;
class AxisDock;
class InfoElementDock;
class NoteDock;
class CartesianPlotDock;
class HeatmapDock;
class HistogramDock;
class BarPlotDock;
class LollipopPlotDock;
class BoxPlotDock;
class KDEPlotDock;
class QQPlotDock;
class ParetoChartDock;
class ProcessBehaviorChartDock;
class HypothesisTestDock;
class CartesianPlotLegendDock;
class CustomPointDock;
class ReferenceLineDock;
class ReferenceRangeDock;
class RunChartDock;
class ColumnDock;
class LiveDataDock;
class MatrixDock;
class ProjectDock;
class SpreadsheetDock;
class StatisticsSpreadsheetDock;
class XYCurveDock;
class XYEquationCurveDock;
class XYFunctionCurveDock;
class XYLineSimplificationCurveDock;
class XYDifferentiationCurveDock;
class XYIntegrationCurveDock;
class XYInterpolationCurveDock;
class XYSmoothCurveDock;
class XYFitCurveDock;
class XYPiecewiseLinearFitCurveDock;
class XYFourierFilterCurveDock;
class XYFourierTransformCurveDock;
class XYHilbertTransformCurveDock;
class XYConvolutionCurveDock;
class XYCorrelationCurveDock;
class XYBaselineCorrectionCurveDock;
class WorksheetDock;
class ImageDock;
class LabelWidget;
class DatapickerImageWidget;
class DatapickerCurveWidget;
class Axis3DDock;
class Bar3DPlotDock;
class Bar3DSceneDock;
class Scatter3DPlotDock;
class Scatter3DSceneDock;
class Surface3DPlotDock;
class Surface3DSceneDock;

#ifdef HAVE_SCRIPTING
class ScriptDock;
#endif
class SeasonalDecompositionDock;
#ifdef HAVE_CANTOR_LIBS
class NotebookDock;
#endif

class GuiObserver : public QObject {
	Q_OBJECT

public:
	explicit GuiObserver(MainWin*);
	~GuiObserver() override;

private:
	MainWin* m_mainWindow{nullptr};
	friend class MainWin;

	AspectDock* m_aspectDock{nullptr};
	ColumnDock* m_columnDock{nullptr};
	LiveDataDock* m_liveDataDock{nullptr};
	MatrixDock* m_matrixDock{nullptr};
	NoteDock* m_notesDock{nullptr};
	ProjectDock* m_projectDock{nullptr};
	SpreadsheetDock* m_spreadsheetDock{nullptr};
	StatisticsSpreadsheetDock* m_statisticsSpreadsheetDock{nullptr};

	// data picker
	DatapickerImageWidget* m_datapickerImageDock{nullptr};
	DatapickerCurveWidget* m_datapickerCurveDock{nullptr};

	// worksheet
	AxisDock* m_axisDock{nullptr};
	CartesianPlotDock* m_cartesianPlotDock{nullptr};
	CartesianPlotLegendDock* m_cartesianPlotLegendDock{nullptr};
	CustomPointDock* m_customPointDock{nullptr};
	ImageDock* m_imageDock{nullptr};
	InfoElementDock* m_infoElementDock{nullptr};
	LabelWidget* m_textLabelDock{nullptr};
	ReferenceLineDock* m_referenceLineDock{nullptr};
	ReferenceRangeDock* m_referenceRangeDock{nullptr};
	WorksheetDock* m_worksheetDock{nullptr};

	XYCurveDock* m_xyCurveDock{nullptr};
	XYEquationCurveDock* m_xyEquationCurveDock{nullptr};
	XYFunctionCurveDock* m_xyFunctionCurveDock{nullptr};

	// bar plots
	BarPlotDock* m_barPlotDock{nullptr};
	LollipopPlotDock* m_lollipopPlotDock{nullptr};

	// statistical plots
	BoxPlotDock* m_boxPlotDock{nullptr};
	HistogramDock* m_histogramDock{nullptr};
	HeatmapDock* m_heatmapDock {nullptr};
	KDEPlotDock* m_kdePlotDock{nullptr};
	QQPlotDock* m_qqPlotDock{nullptr};

	// continuous improvement plots
	ProcessBehaviorChartDock* m_processBehaviorChartDock{nullptr};
	RunChartDock* m_runChartDock{nullptr};
	ParetoChartDock* m_paretoChartDock{nullptr};

	// analysis plots
	XYLineSimplificationCurveDock* m_xyLineSimplificationCurveDock{nullptr};
	XYDifferentiationCurveDock* m_xyDifferentiationCurveDock{nullptr};
	XYIntegrationCurveDock* m_xyIntegrationCurveDock{nullptr};
	XYInterpolationCurveDock* m_xyInterpolationCurveDock{nullptr};
	XYSmoothCurveDock* m_xySmoothCurveDock{nullptr};
	XYFitCurveDock* m_xyFitCurveDock{nullptr};
	XYPiecewiseLinearFitCurveDock* m_xyPiecewiseLinearFitCurveDock{nullptr};
	XYFourierFilterCurveDock* m_xyFourierFilterCurveDock{nullptr};
	XYFourierTransformCurveDock* m_xyFourierTransformCurveDock{nullptr};
	XYHilbertTransformCurveDock* m_xyHilbertTransformCurveDock{nullptr};
	XYConvolutionCurveDock* m_xyConvolutionCurveDock{nullptr};
	XYCorrelationCurveDock* m_xyCorrelationCurveDock{nullptr};
	XYBaselineCorrectionCurveDock* m_xyBaselineCorrectionCurveDock{nullptr};

	// statistical analysis
	HypothesisTestDock* m_hypothesisTestDock{nullptr};

	// 3D plots
	Surface3DPlotDock* m_surfacePlotDock{nullptr};
	Surface3DSceneDock* m_surface3DSceneDock{nullptr};
	Axis3DDock* m_axis3dDock{nullptr};
	Scatter3DPlotDock* m_scatter3DPlotDock{nullptr};
	Scatter3DSceneDock* m_scatter3DSceneDock{nullptr};
	Bar3DPlotDock* m_bar3DPlotDock{nullptr};
	Bar3DSceneDock* m_bar3DSceneDock{nullptr};

	// time series analysis
	SeasonalDecompositionDock* m_seasonalDecompositionDock{nullptr};

#ifdef HAVE_SCRIPTING
	ScriptDock* m_scriptDock{nullptr};
#endif

#ifdef HAVE_CANTOR_LIBS
	NotebookDock* m_notebookDock{nullptr};
#endif

private Q_SLOTS:
	void selectedAspectsChanged(const QList<AbstractAspect*>&);
	void hiddenAspectSelected(const AbstractAspect*);
};

#endif
