# SPDX-FileCopyrightText: 2026 LabPlot Team
# SPDX-License-Identifier: BSD-2-Clause

find_package(SharedMimeInfo REQUIRED)
set(FRONTEND_DIR "${CMAKE_CURRENT_LIST_DIR}/frontend")
set(BACKEND_DIR "${CMAKE_CURRENT_LIST_DIR}/backend")
set(CANTOR_DIR "${CMAKE_CURRENT_LIST_DIR}/cantor")
set(TOOLS_DIR "${CMAKE_CURRENT_LIST_DIR}/tools")
set(CMAKE_AUTOMOC ON)
set(SRC_BUILD_DIR ${CMAKE_CURRENT_BINARY_DIR} PARENT_SCOPE)

if(ENABLE_PYTHON_SCRIPTING)
include(PythonScripting)
endif()

set(GUI_SOURCES
    ${FRONTEND_DIR}/AboutDialog.cpp
    ${FRONTEND_DIR}/ActionsManager.cpp
    ${FRONTEND_DIR}/DatasetModel.cpp
    ${FRONTEND_DIR}/GuiObserver.cpp
    ${FRONTEND_DIR}/GuiTools.cpp
    ${FRONTEND_DIR}/HistoryDialog.cpp
    ${FRONTEND_DIR}/MainWin.cpp
    ${FRONTEND_DIR}/CLIProcessor.cpp
    ${FRONTEND_DIR}/WhatsNewDialog.cpp
    ${FRONTEND_DIR}/PlotTemplateDialog.cpp
    ${FRONTEND_DIR}/ProjectExplorer.cpp
    ${FRONTEND_DIR}/SettingsDialog.cpp
    ${FRONTEND_DIR}/SettingsGeneralPage.cpp
    ${FRONTEND_DIR}/SettingsNotebookPage.cpp
    ${FRONTEND_DIR}/SettingsSpreadsheetPage.cpp
    ${FRONTEND_DIR}/SettingsWorksheetPage.cpp
    ${FRONTEND_DIR}/SettingsDatasetsPage.cpp
    ${FRONTEND_DIR}/SettingsPage.h
    ${FRONTEND_DIR}/TemplateHandler.cpp
    ${FRONTEND_DIR}/ThemeHandler.cpp
    ${FRONTEND_DIR}/examples/ExamplesDialog.cpp
    ${FRONTEND_DIR}/examples/ExamplesManager.cpp
    ${FRONTEND_DIR}/examples/ExamplesWidget.cpp
#     ${FRONTEND_DIR}/welcomescreen/WelcomeScreenHelper.cpp
    ${FRONTEND_DIR}/colormaps/ColorMapsWidget.cpp
    ${FRONTEND_DIR}/colormaps/ColorMapsDialog.cpp
    ${FRONTEND_DIR}/core/ContentDockWidget.cpp
    ${FRONTEND_DIR}/datapicker/DatapickerView.cpp
    ${FRONTEND_DIR}/datapicker/DatapickerImageView.cpp
    ${FRONTEND_DIR}/datasources/AsciiOptionsWidget.cpp
    ${FRONTEND_DIR}/datasources/CANOptionsWidget.cpp
    ${FRONTEND_DIR}/datasources/BinaryOptionsWidget.cpp
    ${FRONTEND_DIR}/datasources/DatabaseManagerDialog.cpp
    ${FRONTEND_DIR}/datasources/DatabaseManagerWidget.cpp
    ${FRONTEND_DIR}/datasources/DatasetMetadataManagerDialog.cpp
    ${FRONTEND_DIR}/datasources/DatasetMetadataManagerWidget.cpp
    ${FRONTEND_DIR}/datasources/OdsOptionsWidget.cpp
    ${FRONTEND_DIR}/datasources/XLSXOptionsWidget.cpp
    ${FRONTEND_DIR}/datasources/HDF5OptionsWidget.cpp
    ${FRONTEND_DIR}/datasources/ImageOptionsWidget.cpp
    ${FRONTEND_DIR}/datasources/ImportDatasetWidget.cpp
    ${FRONTEND_DIR}/datasources/ImportDatasetDialog.cpp
    ${FRONTEND_DIR}/datasources/ImportDialog.cpp
    ${FRONTEND_DIR}/datasources/ImportWarningsDialog.cpp
    ${FRONTEND_DIR}/datasources/ImportFileWidget.cpp
    ${FRONTEND_DIR}/datasources/ImportFileDialog.cpp
    ${FRONTEND_DIR}/datasources/ImportKaggleDatasetWidget.cpp
    ${FRONTEND_DIR}/datasources/ImportKaggleDatasetDialog.cpp
    ${FRONTEND_DIR}/datasources/ImportOriginLayersDialog.cpp
    ${FRONTEND_DIR}/datasources/ImportProjectDialog.cpp
    ${FRONTEND_DIR}/datasources/ImportSQLDatabaseDialog.cpp
    ${FRONTEND_DIR}/datasources/ImportSQLDatabaseWidget.cpp
    ${FRONTEND_DIR}/datasources/MatioOptionsWidget.cpp
    ${FRONTEND_DIR}/datasources/NetCDFOptionsWidget.cpp
    ${FRONTEND_DIR}/datasources/ROOTOptionsWidget.cpp
    ${FRONTEND_DIR}/datasources/FITSOptionsWidget.cpp
    ${FRONTEND_DIR}/datasources/JsonOptionsWidget.cpp
    ${FRONTEND_DIR}/datasources/McapOptionsWidget.cpp
    ${FRONTEND_DIR}/datasources/ParquetOptionsWidget.cpp
    ${FRONTEND_DIR}/dockwidgets/BaseDock.cpp
    ${FRONTEND_DIR}/dockwidgets/AspectDock.cpp
    ${FRONTEND_DIR}/dockwidgets/AxisDock.cpp
    ${FRONTEND_DIR}/dockwidgets/CursorDock.cpp
    ${FRONTEND_DIR}/dockwidgets/ImageDock.cpp
    ${FRONTEND_DIR}/dockwidgets/InfoElementDock.cpp
    ${FRONTEND_DIR}/dockwidgets/HeatmapDock.cpp
    ${FRONTEND_DIR}/dockwidgets/NoteDock.cpp
    ${FRONTEND_DIR}/dockwidgets/CartesianPlotDock.cpp
    ${FRONTEND_DIR}/dockwidgets/CartesianPlotLegendDock.cpp
    ${FRONTEND_DIR}/dockwidgets/HistogramDock.cpp
    ${FRONTEND_DIR}/dockwidgets/BarPlotDock.cpp
    ${FRONTEND_DIR}/dockwidgets/BoxPlotDock.cpp
    ${FRONTEND_DIR}/dockwidgets/CustomPointDock.cpp
    ${FRONTEND_DIR}/dockwidgets/ColumnDock.cpp
    ${FRONTEND_DIR}/dockwidgets/KDEPlotDock.cpp
    ${FRONTEND_DIR}/dockwidgets/LiveDataDock.cpp
    ${FRONTEND_DIR}/dockwidgets/LollipopPlotDock.cpp
    ${FRONTEND_DIR}/dockwidgets/MatrixDock.cpp
    ${FRONTEND_DIR}/dockwidgets/ParetoChartDock.cpp
    ${FRONTEND_DIR}/dockwidgets/ProcessBehaviorChartDock.cpp
    ${FRONTEND_DIR}/dockwidgets/ProjectDock.cpp
    ${FRONTEND_DIR}/dockwidgets/ReferenceLineDock.cpp
    ${FRONTEND_DIR}/dockwidgets/ReferenceRangeDock.cpp
    ${FRONTEND_DIR}/dockwidgets/RunChartDock.cpp
    ${FRONTEND_DIR}/dockwidgets/SeasonalDecompositionDock.cpp
    ${FRONTEND_DIR}/dockwidgets/SpreadsheetDock.cpp
    ${FRONTEND_DIR}/dockwidgets/StatisticsSpreadsheetDock.cpp
    ${FRONTEND_DIR}/dockwidgets/QQPlotDock.cpp
    ${FRONTEND_DIR}/dockwidgets/XYCurveDock.cpp
    ${FRONTEND_DIR}/dockwidgets/XYAnalysisCurveDock.cpp
    ${FRONTEND_DIR}/dockwidgets/XYBaselineCorrectionCurveDock.cpp
    ${FRONTEND_DIR}/dockwidgets/XYEquationCurveDock.cpp
    ${FRONTEND_DIR}/dockwidgets/XYFunctionCurveDock.cpp
    ${FRONTEND_DIR}/dockwidgets/XYLineSimplificationCurveDock.cpp
    ${FRONTEND_DIR}/dockwidgets/XYDifferentiationCurveDock.cpp
    ${FRONTEND_DIR}/dockwidgets/XYIntegrationCurveDock.cpp
    ${FRONTEND_DIR}/dockwidgets/XYInterpolationCurveDock.cpp
    ${FRONTEND_DIR}/dockwidgets/XYSmoothCurveDock.cpp
    ${FRONTEND_DIR}/dockwidgets/XYFitCurveDock.cpp
    ${FRONTEND_DIR}/dockwidgets/XYPiecewiseLinearFitCurveDock.cpp
    ${FRONTEND_DIR}/dockwidgets/XYFourierFilterCurveDock.cpp
    ${FRONTEND_DIR}/dockwidgets/XYFourierTransformCurveDock.cpp
    ${FRONTEND_DIR}/dockwidgets/XYHilbertTransformCurveDock.cpp
    ${FRONTEND_DIR}/dockwidgets/XYConvolutionCurveDock.cpp
    ${FRONTEND_DIR}/dockwidgets/XYCorrelationCurveDock.cpp
    ${FRONTEND_DIR}/dockwidgets/WorksheetDock.cpp
    ${FRONTEND_DIR}/dockwidgets/HypothesisTestDock.cpp
    ${FRONTEND_DIR}/dockwidgets/Surface3DPlotDock.cpp
    ${FRONTEND_DIR}/dockwidgets/Surface3DSceneDock.cpp
    ${FRONTEND_DIR}/dockwidgets/Axis3DDock.cpp
    ${FRONTEND_DIR}/dockwidgets/Scatter3DPlotDock.cpp
    ${FRONTEND_DIR}/dockwidgets/Scatter3DSceneDock.cpp
    ${FRONTEND_DIR}/dockwidgets/Bar3DPlotDock.cpp
    ${FRONTEND_DIR}/dockwidgets/Bar3DSceneDock.cpp
    ${FRONTEND_DIR}/matrix/MatrixFunctionDialog.cpp
    ${FRONTEND_DIR}/matrix/MatrixView.cpp
    ${FRONTEND_DIR}/note/NoteView.cpp
    ${FRONTEND_DIR}/spreadsheet/PlotDataDialog.cpp
    ${FRONTEND_DIR}/spreadsheet/EquidistantValuesDialog.cpp
    ${FRONTEND_DIR}/spreadsheet/ExportSpreadsheetDialog.cpp
    ${FRONTEND_DIR}/spreadsheet/AddSubtractValueDialog.cpp
    ${FRONTEND_DIR}/spreadsheet/AddValueLabelDialog.cpp
    ${FRONTEND_DIR}/spreadsheet/BatchEditValueLabelsDialog.cpp
    ${FRONTEND_DIR}/spreadsheet/DropValuesDialog.cpp
    ${FRONTEND_DIR}/spreadsheet/FlattenColumnsDialog.cpp
    ${FRONTEND_DIR}/spreadsheet/FormattingHeatmapDialog.cpp
    ${FRONTEND_DIR}/spreadsheet/GoToDialog.cpp
    ${FRONTEND_DIR}/spreadsheet/RandomValuesDialog.cpp
    ${FRONTEND_DIR}/spreadsheet/RankValuesDialog.cpp
    ${FRONTEND_DIR}/spreadsheet/ReplicateValuesDialog.cpp
    ${FRONTEND_DIR}/spreadsheet/RescaleDialog.cpp
    ${FRONTEND_DIR}/spreadsheet/SampleValuesDialog.cpp
    ${FRONTEND_DIR}/spreadsheet/SearchReplaceWidget.cpp
    ${FRONTEND_DIR}/spreadsheet/SpreadsheetCommentsHeaderModel.cpp
    ${FRONTEND_DIR}/spreadsheet/SpreadsheetHeaderView.cpp
    ${FRONTEND_DIR}/spreadsheet/SpreadsheetSparkLineHeaderModel.cpp
    ${FRONTEND_DIR}/spreadsheet/SpreadsheetItemDelegate.cpp
    ${FRONTEND_DIR}/spreadsheet/SparklineRunnable.h
    ${FRONTEND_DIR}/spreadsheet/SparklineRunnable.cpp
    ${FRONTEND_DIR}/spreadsheet/SpreadsheetView.cpp
    ${FRONTEND_DIR}/spreadsheet/SortDialog.cpp
    ${FRONTEND_DIR}/spreadsheet/StatisticsColumnWidget.cpp
    ${FRONTEND_DIR}/spreadsheet/StatisticsDialog.cpp
    ${FRONTEND_DIR}/worksheet/ExportWorksheetDialog.cpp
    ${FRONTEND_DIR}/worksheet/GridDialog.cpp
    ${FRONTEND_DIR}/worksheet/PresenterWidget.cpp
    ${FRONTEND_DIR}/worksheet/SlidingPanel.cpp
    ${FRONTEND_DIR}/worksheet/WorksheetPreviewWidget.cpp
    ${FRONTEND_DIR}/worksheet/WorksheetView.cpp
    ${FRONTEND_DIR}/statistics/HypothesisTestView.cpp
    ${FRONTEND_DIR}/widgets/BackgroundWidget.cpp
    ${FRONTEND_DIR}/widgets/ConstantsWidget.cpp
    ${FRONTEND_DIR}/widgets/DataColumnsWidget.cpp
    ${FRONTEND_DIR}/widgets/ThemesComboBox.cpp
    ${FRONTEND_DIR}/widgets/ThemesWidget.cpp
    ${FRONTEND_DIR}/widgets/ExpressionTextEdit.cpp
    ${FRONTEND_DIR}/widgets/FitOptionsWidget.cpp
    ${FRONTEND_DIR}/widgets/FitParametersWidget.cpp
    ${FRONTEND_DIR}/widgets/FunctionsWidget.cpp
    ${FRONTEND_DIR}/widgets/LabelWidget.cpp
    ${FRONTEND_DIR}/widgets/ErrorBarWidget.cpp
    ${FRONTEND_DIR}/widgets/LineWidget.cpp
    ${FRONTEND_DIR}/widgets/SymbolWidget.cpp
    ${FRONTEND_DIR}/widgets/ValueWidget.cpp
    ${FRONTEND_DIR}/widgets/DatapickerImageWidget.cpp
    ${FRONTEND_DIR}/widgets/DatapickerCurveWidget.cpp
    ${FRONTEND_DIR}/widgets/FITSHeaderEditWidget.cpp
    ${FRONTEND_DIR}/widgets/FITSHeaderEditNewKeywordDialog.cpp
    ${FRONTEND_DIR}/widgets/FITSHeaderEditAddUnitDialog.cpp
    ${FRONTEND_DIR}/widgets/FITSHeaderEditDialog.cpp
    ${FRONTEND_DIR}/widgets/ResizableTextEdit.cpp
    ${FRONTEND_DIR}/widgets/TextPreview.cpp
    ${FRONTEND_DIR}/widgets/TimedLineEdit.cpp
    ${FRONTEND_DIR}/widgets/TreeViewComboBox.cpp
    ${FRONTEND_DIR}/widgets/qxtspanslider.cpp
    ${FRONTEND_DIR}/widgets/toggleactionmenu.cpp
    ${FRONTEND_DIR}/widgets/MemoryWidget.cpp
    ${FRONTEND_DIR}/widgets/DateTimeSpinBox.cpp
    ${FRONTEND_DIR}/widgets/NumberSpinBox.cpp
    ${FRONTEND_DIR}/widgets/UTCDateTimeEdit.cpp
    ${FRONTEND_DIR}/workbook/WorkbookView.cpp
)

if(ENABLE_SCRIPTING)
    list(APPEND GUI_SOURCES
        ${FRONTEND_DIR}/dockwidgets/ScriptDock.cpp
        ${FRONTEND_DIR}/script/FloatingToolBar.cpp
        ${FRONTEND_DIR}/script/ScriptEditor.cpp
        ${FRONTEND_DIR}/script/ScriptCompletionModel.cpp
        ${FRONTEND_DIR}/SettingsEditorPage.cpp
        ${FRONTEND_DIR}/SettingsScriptingPage.cpp)
endif()

if(Qt${QT_VERSION_MAJOR}Mqtt_FOUND)
    list(APPEND GUI_SOURCES
        ${FRONTEND_DIR}/datasources/MQTTConnectionManagerWidget.cpp
        ${FRONTEND_DIR}/datasources/MQTTConnectionManagerDialog.cpp
        ${FRONTEND_DIR}/datasources/MQTTErrorWidget.cpp
        ${FRONTEND_DIR}/datasources/MQTTSubscriptionWidget.cpp
    )
endif()

if(APPLE)
  list(APPEND GUI_SOURCES ${FRONTEND_DIR}/worksheet/PresenterWidget_mac.mm)
endif()

set(GUI_QRC
    ${FRONTEND_DIR}/labplot.qrc
)

set(UI_SOURCES
    ${FRONTEND_DIR}/ui/colormapswidget.ui
    ${FRONTEND_DIR}/ui/constantswidget.ui
    ${FRONTEND_DIR}/ui/PlotTemplateDialog.ui
    ${FRONTEND_DIR}/ui/exampleswidget.ui
    ${FRONTEND_DIR}/ui/functionswidget.ui
    ${FRONTEND_DIR}/ui/fitoptionswidget.ui
    ${FRONTEND_DIR}/ui/fitparameterswidget.ui
    ${FRONTEND_DIR}/ui/labelwidget.ui
    ${FRONTEND_DIR}/ui/symbolwidget.ui
    ${FRONTEND_DIR}/ui/settingsnotebookpage.ui
    ${FRONTEND_DIR}/ui/settingsgeneralpage.ui
    ${FRONTEND_DIR}/ui/settingsspreadsheetpage.ui
    ${FRONTEND_DIR}/ui/settingsworksheetpage.ui
    ${FRONTEND_DIR}/ui/settingsscriptingpage.ui
#     ${FRONTEND_DIR}/ui/settingswelcomepage.ui
    ${FRONTEND_DIR}/ui/settingsdatasetspage.ui
    ${FRONTEND_DIR}/ui/settingsprintingpage.ui
    ${FRONTEND_DIR}/ui/datasources/asciioptionswidget.ui
    ${FRONTEND_DIR}/ui/datasources/CANOptionsWidget.ui
    ${FRONTEND_DIR}/ui/datasources/binaryoptionswidget.ui
    ${FRONTEND_DIR}/ui/datasources/databasemanagerwidget.ui
    ${FRONTEND_DIR}/ui/datasources/datasetmetadatamanagerwidget.ui
    ${FRONTEND_DIR}/ui/datasources/hdf5optionswidget.ui
    ${FRONTEND_DIR}/ui/datasources/imageoptionswidget.ui
    ${FRONTEND_DIR}/ui/datasources/importdatasetwidget.ui
    ${FRONTEND_DIR}/ui/datasources/importkaggledatasetwidget.ui
    ${FRONTEND_DIR}/ui/datasources/importfilewidget.ui
    ${FRONTEND_DIR}/ui/datasources/importoriginlayersdialog.ui
    ${FRONTEND_DIR}/ui/datasources/importwarningsdialog.ui
    ${FRONTEND_DIR}/ui/datasources/importprojectwidget.ui
    ${FRONTEND_DIR}/ui/datasources/importsqldatabasewidget.ui
    ${FRONTEND_DIR}/ui/datasources/matiooptionswidget.ui
    ${FRONTEND_DIR}/ui/datasources/netcdfoptionswidget.ui
    ${FRONTEND_DIR}/ui/datasources/rootoptionswidget.ui
    ${FRONTEND_DIR}/ui/datasources/fitsoptionswidget.ui
    ${FRONTEND_DIR}/ui/datasources/jsonoptionswidget.ui
    ${FRONTEND_DIR}/ui/datasources/mcapoptionswidget.ui
    ${FRONTEND_DIR}/ui/datasources/parquetoptionswidget.ui
    ${FRONTEND_DIR}/ui/datasources/odsoptionswidget.ui
    ${FRONTEND_DIR}/ui/datasources/xlsxoptionswidget.ui
    ${FRONTEND_DIR}/ui/dockwidgets/aspectdock.ui
    ${FRONTEND_DIR}/ui/dockwidgets/axisdock.ui
    ${FRONTEND_DIR}/ui/dockwidgets/backgroundwidget.ui
    ${FRONTEND_DIR}/ui/dockwidgets/cursordock.ui
    ${FRONTEND_DIR}/ui/dockwidgets/infoelementdock.ui
    ${FRONTEND_DIR}/ui/dockwidgets/cartesianplotdock.ui
    ${FRONTEND_DIR}/ui/dockwidgets/cartesianplotlegenddock.ui
    ${FRONTEND_DIR}/ui/dockwidgets/histogramdock.ui
    ${FRONTEND_DIR}/ui/dockwidgets/heatmapdock.ui
    ${FRONTEND_DIR}/ui/dockwidgets/barplotdock.ui
    ${FRONTEND_DIR}/ui/dockwidgets/boxplotdock.ui
    ${FRONTEND_DIR}/ui/dockwidgets/columndock.ui
    ${FRONTEND_DIR}/ui/dockwidgets/custompointdock.ui
    ${FRONTEND_DIR}/ui/dockwidgets/errorbarwidget.ui
    ${FRONTEND_DIR}/ui/dockwidgets/imagedock.ui
    ${FRONTEND_DIR}/ui/dockwidgets/kdeplotdock.ui
    ${FRONTEND_DIR}/ui/dockwidgets/linewidget.ui
    ${FRONTEND_DIR}/ui/dockwidgets/livedatadock.ui
    ${FRONTEND_DIR}/ui/dockwidgets/lollipopplotdock.ui
    ${FRONTEND_DIR}/ui/dockwidgets/notedock.ui
    ${FRONTEND_DIR}/ui/dockwidgets/matrixdock.ui
    ${FRONTEND_DIR}/ui/dockwidgets/paretochartdock.ui
    ${FRONTEND_DIR}/ui/dockwidgets/processbehaviorchartdock.ui
    ${FRONTEND_DIR}/ui/dockwidgets/projectdock.ui
    ${FRONTEND_DIR}/ui/dockwidgets/referencelinedock.ui
    ${FRONTEND_DIR}/ui/dockwidgets/referencerangedock.ui
    ${FRONTEND_DIR}/ui/dockwidgets/runchartdock.ui
    ${FRONTEND_DIR}/ui/dockwidgets/seasonaldecompositiondock.ui
    ${FRONTEND_DIR}/ui/dockwidgets/spreadsheetdock.ui
    ${FRONTEND_DIR}/ui/dockwidgets/statisticsspreadsheetdock.ui
    ${FRONTEND_DIR}/ui/dockwidgets/qqplotdock.ui
    ${FRONTEND_DIR}/ui/dockwidgets/xycurvedock.ui
    ${FRONTEND_DIR}/ui/dockwidgets/xycurvedockgeneraltab.ui
    ${FRONTEND_DIR}/ui/dockwidgets/xybaselinecorrectioncurvedockgeneraltab.ui
    ${FRONTEND_DIR}/ui/dockwidgets/xylinesimplificationcurvedockgeneraltab.ui
    ${FRONTEND_DIR}/ui/dockwidgets/xydifferentiationcurvedockgeneraltab.ui
    ${FRONTEND_DIR}/ui/dockwidgets/xyintegrationcurvedockgeneraltab.ui
    ${FRONTEND_DIR}/ui/dockwidgets/xyinterpolationcurvedockgeneraltab.ui
    ${FRONTEND_DIR}/ui/dockwidgets/xysmoothcurvedockgeneraltab.ui
    ${FRONTEND_DIR}/ui/dockwidgets/xyfitcurvedockgeneraltab.ui
    ${FRONTEND_DIR}/ui/dockwidgets/xypiecewiselinearfitcurvedockgeneraltab.ui
    ${FRONTEND_DIR}/ui/dockwidgets/xyfourierfiltercurvedockgeneraltab.ui
    ${FRONTEND_DIR}/ui/dockwidgets/xyfouriertransformcurvedockgeneraltab.ui
    ${FRONTEND_DIR}/ui/dockwidgets/xyhilberttransformcurvedockgeneraltab.ui
    ${FRONTEND_DIR}/ui/dockwidgets/xyconvolutioncurvedockgeneraltab.ui
    ${FRONTEND_DIR}/ui/dockwidgets/xycorrelationcurvedockgeneraltab.ui
    ${FRONTEND_DIR}/ui/dockwidgets/xyequationcurvedockgeneraltab.ui
    ${FRONTEND_DIR}/ui/dockwidgets/xyfunctioncurvedockgeneraltab.ui
    ${FRONTEND_DIR}/ui/dockwidgets/valuewidget.ui
    ${FRONTEND_DIR}/ui/dockwidgets/worksheetdock.ui
    ${FRONTEND_DIR}/ui/dockwidgets/hypothesistestdock.ui
    ${FRONTEND_DIR}/ui/matrix/matrixfunctionwidget.ui
    ${FRONTEND_DIR}/ui/spreadsheet/plotdatawidget.ui
    ${FRONTEND_DIR}/ui/spreadsheet/equidistantvalueswidget.ui
    ${FRONTEND_DIR}/ui/spreadsheet/exportspreadsheetwidget.ui
    ${FRONTEND_DIR}/ui/spreadsheet/addsubtractvaluewidget.ui
    ${FRONTEND_DIR}/ui/spreadsheet/dropvalueswidget.ui
    ${FRONTEND_DIR}/ui/spreadsheet/flattencolumnswidget.ui
    ${FRONTEND_DIR}/ui/spreadsheet/formattingheatmapwidget.ui
    ${FRONTEND_DIR}/ui/spreadsheet/functionvalueswidget.ui
    ${FRONTEND_DIR}/ui/spreadsheet/randomvalueswidget.ui
    ${FRONTEND_DIR}/ui/spreadsheet/rankvalueswidget.ui
    ${FRONTEND_DIR}/ui/spreadsheet/replicatevalueswidget.ui
    ${FRONTEND_DIR}/ui/spreadsheet/rescalewidget.ui
    ${FRONTEND_DIR}/ui/spreadsheet/samplevalueswidget.ui
    ${FRONTEND_DIR}/ui/spreadsheet/searchwidget.ui
    ${FRONTEND_DIR}/ui/spreadsheet/searchreplacewidget.ui
    ${FRONTEND_DIR}/ui/spreadsheet/sortdialogwidget.ui
    ${FRONTEND_DIR}/ui/worksheet/exportworksheetwidget.ui
    ${FRONTEND_DIR}/ui/worksheet/worksheetpreviewwidget.ui
    ${FRONTEND_DIR}/ui/datapickerimagewidget.ui
    ${FRONTEND_DIR}/ui/datapickercurvewidget.ui
    ${FRONTEND_DIR}/ui/fitsheadereditwidget.ui
    ${FRONTEND_DIR}/ui/fitsheadereditnewkeywordwidget.ui
    ${FRONTEND_DIR}/ui/fitsheadereditaddunitwidget.ui
    ${FRONTEND_DIR}/ui/dockwidgets/axis3ddock.ui
    ${FRONTEND_DIR}/ui/dockwidgets/bar3dplotdock.ui
    ${FRONTEND_DIR}/ui/dockwidgets/bar3dscenedock.ui
    ${FRONTEND_DIR}/ui/dockwidgets/scatter3dplotdock.ui
    ${FRONTEND_DIR}/ui/dockwidgets/scatter3dscenedock.ui
    ${FRONTEND_DIR}/ui/dockwidgets/surface3dplotdock.ui
    ${FRONTEND_DIR}/ui/dockwidgets/surface3dscenedock.ui
)

if(ENABLE_SCRIPTING)
    list(APPEND UI_SOURCES
        ${FRONTEND_DIR}/ui/script/scripteditorwidget.ui
        ${FRONTEND_DIR}/ui/dockwidgets/scriptdock.ui
        ${FRONTEND_DIR}/ui/settingsscriptingpage.ui)
endif()

if(Qt${QT_VERSION_MAJOR}Mqtt_FOUND)
    list(APPEND UI_SOURCES
        ${FRONTEND_DIR}/ui/datasources/mqttconnectionmanagerwidget.ui
        ${FRONTEND_DIR}/ui/datasources/mqtterrorwidget.ui
        ${FRONTEND_DIR}/ui/datasources/mqttsubscriptionwidget.ui
        ${FRONTEND_DIR}/ui/mqttwillsettingswidget.ui
    )
endif()

# Split backend sources into logical groups. Each group gets its own OBJECT library,
# yielding a separate mocs_compilation.cpp per group so AUTOMOC only recompiles
# the affected group when a header changes.

set(LABPLOT_CORE_SOURCES
    ${BACKEND_DIR}/core/Time.cpp
    ${BACKEND_DIR}/core/Folder.cpp
    ${BACKEND_DIR}/core/AbstractAspect.cpp
    ${BACKEND_DIR}/core/AbstractColumn.cpp
    ${BACKEND_DIR}/core/AbstractColumnPrivate.cpp
    ${BACKEND_DIR}/core/abstractcolumncommands.cpp
    ${BACKEND_DIR}/core/AbstractFilter.cpp
    ${BACKEND_DIR}/core/AbstractSimpleFilter.cpp
    ${BACKEND_DIR}/core/CopyThroughFilter.cpp
    ${BACKEND_DIR}/core/column/Column.cpp
    ${BACKEND_DIR}/core/column/ColumnPrivate.cpp
    ${BACKEND_DIR}/core/column/ColumnStringIO.cpp
    ${BACKEND_DIR}/core/column/columncommands.cpp
    ${BACKEND_DIR}/core/Project.cpp
    ${BACKEND_DIR}/core/AbstractPart.cpp
    ${BACKEND_DIR}/core/Workbook.cpp
    ${BACKEND_DIR}/core/AspectTreeModel.cpp
    ${BACKEND_DIR}/core/Settings.cpp
    ${BACKEND_DIR}/core/datatypes/SimpleCopyThroughFilter.h
    ${BACKEND_DIR}/core/datatypes/Double2DateTimeFilter.h
    ${BACKEND_DIR}/core/datatypes/Double2DayOfWeekFilter.h
    ${BACKEND_DIR}/core/datatypes/Double2IntegerFilter.h
    ${BACKEND_DIR}/core/datatypes/Double2BigIntFilter.h
    ${BACKEND_DIR}/core/datatypes/Double2MonthFilter.h
    ${BACKEND_DIR}/core/datatypes/Double2StringFilter.cpp
    ${BACKEND_DIR}/core/datatypes/Integer2DoubleFilter.h
    ${BACKEND_DIR}/core/datatypes/Integer2BigIntFilter.h
    ${BACKEND_DIR}/core/datatypes/Integer2DateTimeFilter.h
    ${BACKEND_DIR}/core/datatypes/Integer2DayOfWeekFilter.h
    ${BACKEND_DIR}/core/datatypes/Integer2MonthFilter.h
    ${BACKEND_DIR}/core/datatypes/Integer2StringFilter.h
    ${BACKEND_DIR}/core/datatypes/BigInt2DoubleFilter.h
    ${BACKEND_DIR}/core/datatypes/BigInt2IntegerFilter.h
    ${BACKEND_DIR}/core/datatypes/BigInt2StringFilter.h
    ${BACKEND_DIR}/core/datatypes/BigInt2DateTimeFilter.h
    ${BACKEND_DIR}/core/datatypes/BigInt2MonthFilter.h
    ${BACKEND_DIR}/core/datatypes/BigInt2DayOfWeekFilter.h
    ${BACKEND_DIR}/core/datatypes/String2DayOfWeekFilter.h
    ${BACKEND_DIR}/core/datatypes/String2DoubleFilter.h
    ${BACKEND_DIR}/core/datatypes/String2IntegerFilter.h
    ${BACKEND_DIR}/core/datatypes/String2BigIntFilter.h
    ${BACKEND_DIR}/core/datatypes/String2MonthFilter.h
    ${BACKEND_DIR}/core/datatypes/String2DateTimeFilter.cpp
    ${BACKEND_DIR}/core/datatypes/DateTime2DoubleFilter.h
    ${BACKEND_DIR}/core/datatypes/DateTime2IntegerFilter.h
    ${BACKEND_DIR}/core/datatypes/DateTime2BigIntFilter.h
    ${BACKEND_DIR}/core/datatypes/DateTime2StringFilter.cpp
    ${BACKEND_DIR}/core/datatypes/Month2DoubleFilter.h
    ${BACKEND_DIR}/core/datatypes/Month2IntegerFilter.h
    ${BACKEND_DIR}/core/datatypes/Month2BigIntFilter.h
    ${BACKEND_DIR}/core/datatypes/DayOfWeek2DoubleFilter.h
    ${BACKEND_DIR}/core/datatypes/DayOfWeek2IntegerFilter.h
    ${BACKEND_DIR}/core/datatypes/DayOfWeek2BigIntFilter.h
    ${BACKEND_DIR}/core/plugin/PluginLoader.cpp
    ${BACKEND_DIR}/core/plugin/PluginManager.cpp
    ${BACKEND_DIR}/gsl/ExpressionParser.cpp
    ${BACKEND_DIR}/gsl/constants.cpp
    ${BACKEND_DIR}/gsl/functions.cpp
    ${BACKEND_DIR}/gsl/Parser.cpp
    ${BACKEND_DIR}/lib/Range.h
    ${BACKEND_DIR}/lib/Debug.cpp
    ${BACKEND_DIR}/lib/XmlStreamReader.cpp
    ${BACKEND_DIR}/lib/SignallingUndoCommand.cpp
    ${BACKEND_DIR}/lib/hostprocess.cpp
)

set(LABPLOT_DATA_SOURCES
    ${BACKEND_DIR}/datapicker/DatapickerPoint.cpp
    ${BACKEND_DIR}/datapicker/DatapickerImage.cpp
    ${BACKEND_DIR}/datapicker/Datapicker.cpp
    ${BACKEND_DIR}/datapicker/Transform.cpp
    ${BACKEND_DIR}/datapicker/ImageEditor.cpp
    ${BACKEND_DIR}/datapicker/Segment.cpp
    ${BACKEND_DIR}/datapicker/Segments.cpp
    ${BACKEND_DIR}/datapicker/DatapickerCurve.cpp
    ${BACKEND_DIR}/matrix/Matrix.cpp
    ${BACKEND_DIR}/matrix/matrixcommands.cpp
    ${BACKEND_DIR}/matrix/MatrixModel.cpp
    ${BACKEND_DIR}/note/Note.cpp
    ${BACKEND_DIR}/spreadsheet/Spreadsheet.cpp
    ${BACKEND_DIR}/spreadsheet/SpreadsheetModel.cpp
    ${BACKEND_DIR}/spreadsheet/StatisticsSpreadsheet.cpp
    ${BACKEND_DIR}/statistics/HypothesisTest.cpp
    ${BACKEND_DIR}/timeseriesanalysis/SeasonalDecomposition.cpp
    ${TOOLS_DIR}/ImageTools.cpp
)

set(LABPLOT_WORKSHEET_SOURCES
    ${BACKEND_DIR}/worksheet/Background.cpp
    ${BACKEND_DIR}/worksheet/Image.cpp
    ${BACKEND_DIR}/worksheet/Line.cpp
    ${BACKEND_DIR}/worksheet/ResizeItem.cpp
    ${BACKEND_DIR}/worksheet/WorksheetElement.cpp
    ${BACKEND_DIR}/worksheet/TextLabel.cpp
    ${BACKEND_DIR}/worksheet/InfoElement.cpp
    ${BACKEND_DIR}/worksheet/Worksheet.cpp
    ${BACKEND_DIR}/worksheet/WorksheetElementContainer.cpp
    ${BACKEND_DIR}/worksheet/TreeModel.cpp
    ${BACKEND_DIR}/worksheet/plots/AbstractPlot.cpp
    ${BACKEND_DIR}/worksheet/plots/AbstractCoordinateSystem.cpp
    ${BACKEND_DIR}/worksheet/plots/cartesian/Axis.cpp
    ${BACKEND_DIR}/worksheet/plots/cartesian/BarPlot.cpp
    ${BACKEND_DIR}/worksheet/plots/cartesian/BoxPlot.cpp
    ${BACKEND_DIR}/worksheet/plots/cartesian/CartesianScale.cpp
    ${BACKEND_DIR}/worksheet/plots/cartesian/CartesianCoordinateSystem.cpp
    ${BACKEND_DIR}/worksheet/plots/cartesian/CartesianPlot.cpp
    ${BACKEND_DIR}/worksheet/plots/cartesian/PlotAreaBackground.cpp
    ${BACKEND_DIR}/worksheet/plots/cartesian/CartesianPlotLegend.cpp
    ${BACKEND_DIR}/worksheet/plots/cartesian/ErrorBar.cpp
    ${BACKEND_DIR}/worksheet/plots/cartesian/Heatmap.cpp
    ${BACKEND_DIR}/worksheet/plots/cartesian/Histogram.cpp
    ${BACKEND_DIR}/worksheet/plots/cartesian/CustomPoint.cpp
    ${BACKEND_DIR}/worksheet/plots/cartesian/KDEPlot.cpp
    ${BACKEND_DIR}/worksheet/plots/cartesian/LollipopPlot.cpp
    ${BACKEND_DIR}/worksheet/plots/cartesian/ParetoChart.cpp
    ${BACKEND_DIR}/worksheet/plots/cartesian/Plot.cpp
    ${BACKEND_DIR}/worksheet/plots/cartesian/ProcessBehaviorChart.cpp
    ${BACKEND_DIR}/worksheet/plots/cartesian/ReferenceLine.cpp
    ${BACKEND_DIR}/worksheet/plots/cartesian/ReferenceRange.cpp
    ${BACKEND_DIR}/worksheet/plots/cartesian/RunChart.cpp
    ${BACKEND_DIR}/worksheet/plots/cartesian/Symbol.cpp
    ${BACKEND_DIR}/worksheet/plots/cartesian/QQPlot.cpp
    ${BACKEND_DIR}/worksheet/plots/cartesian/XYAnalysisCurve.cpp
    ${BACKEND_DIR}/worksheet/plots/cartesian/XYCurve.cpp
    ${BACKEND_DIR}/worksheet/plots/cartesian/XYEquationCurve.cpp
    ${BACKEND_DIR}/worksheet/plots/cartesian/XYFunctionCurve.cpp
    ${BACKEND_DIR}/worksheet/plots/cartesian/XYBaselineCorrectionCurve.cpp
    ${BACKEND_DIR}/worksheet/plots/cartesian/XYLineSimplificationCurve.cpp
    ${BACKEND_DIR}/worksheet/plots/cartesian/XYDifferentiationCurve.cpp
    ${BACKEND_DIR}/worksheet/plots/cartesian/XYIntegrationCurve.cpp
    ${BACKEND_DIR}/worksheet/plots/cartesian/XYInterpolationCurve.cpp
    ${BACKEND_DIR}/worksheet/plots/cartesian/XYSmoothCurve.cpp
    ${BACKEND_DIR}/worksheet/plots/cartesian/XYFitCurve.cpp
    ${BACKEND_DIR}/worksheet/plots/cartesian/XYPiecewiseLinearFitCurve.cpp
    ${BACKEND_DIR}/worksheet/plots/cartesian/XYFourierFilterCurve.cpp
    ${BACKEND_DIR}/worksheet/plots/cartesian/XYFourierTransformCurve.cpp
    ${BACKEND_DIR}/worksheet/plots/cartesian/XYHilbertTransformCurve.cpp
    ${BACKEND_DIR}/worksheet/plots/cartesian/XYConvolutionCurve.cpp
    ${BACKEND_DIR}/worksheet/plots/cartesian/XYCorrelationCurve.cpp
    ${BACKEND_DIR}/worksheet/plots/cartesian/Value.cpp
    ${BACKEND_DIR}/worksheet/plots/3d/Axis3D.cpp
    ${BACKEND_DIR}/worksheet/plots/3d/Bar3DScene.cpp
    ${BACKEND_DIR}/worksheet/plots/3d/Bar3DPlot.cpp
    ${BACKEND_DIR}/worksheet/plots/3d/Base3DScene.cpp
    ${BACKEND_DIR}/worksheet/plots/3d/Scatter3DScene.cpp
    ${BACKEND_DIR}/worksheet/plots/3d/Scatter3DPlot.cpp
    ${BACKEND_DIR}/worksheet/plots/3d/Surface3DScene.cpp
    ${BACKEND_DIR}/worksheet/plots/3d/Surface3DPlot.cpp
)

set(LABPLOT_DATASOURCES_SOURCES
    ${BACKEND_DIR}/datasources/AbstractDataSource.cpp
    ${BACKEND_DIR}/datasources/DatasetHandler.cpp
    ${BACKEND_DIR}/datasources/LiveDataSource.cpp
    ${BACKEND_DIR}/datasources/filters/AbstractFileFilter.cpp
    ${BACKEND_DIR}/datasources/filters/FilterStatus.cpp
    ${BACKEND_DIR}/datasources/filters/AsciiFilter.cpp
    ${BACKEND_DIR}/datasources/filters/BinaryFilter.cpp
    ${BACKEND_DIR}/datasources/filters/XLSXFilter.cpp
    ${BACKEND_DIR}/datasources/filters/FITSFilter.cpp
    ${BACKEND_DIR}/datasources/filters/HDF5Filter.cpp
    ${BACKEND_DIR}/datasources/filters/ImageFilter.cpp
    ${BACKEND_DIR}/datasources/filters/JsonFilter.cpp
    ${BACKEND_DIR}/datasources/filters/McapFilter.cpp
    ${BACKEND_DIR}/datasources/filters/MatioFilter.cpp
    ${BACKEND_DIR}/datasources/filters/ParquetFilter.cpp
    ${BACKEND_DIR}/datasources/filters/NetCDFFilter.cpp
    ${BACKEND_DIR}/datasources/filters/OdsFilter.cpp
    ${BACKEND_DIR}/datasources/filters/QJsonModel.cpp
    ${BACKEND_DIR}/datasources/filters/ReadStatFilter.cpp
    ${BACKEND_DIR}/datasources/filters/ROOTFilter.cpp
    ${BACKEND_DIR}/datasources/filters/SpiceReader.cpp
    ${BACKEND_DIR}/datasources/filters/SpiceFilter.cpp
    ${BACKEND_DIR}/datasources/filters/VectorBLFFilter.cpp
    ${BACKEND_DIR}/datasources/filters/CANFilter.cpp
    ${BACKEND_DIR}/datasources/filters/DBCParser.cpp
    ${BACKEND_DIR}/datasources/projects/ProjectParser.cpp
    ${BACKEND_DIR}/datasources/projects/LabPlotProjectParser.cpp
)

if(ENABLE_SCRIPTING)
    list(APPEND LABPLOT_CORE_SOURCES
        ${BACKEND_DIR}/script/Script.cpp
        ${BACKEND_DIR}/script/ScriptRuntime.cpp)
endif()

if(ENABLE_PYTHON_SCRIPTING)
    list(APPEND LABPLOT_CORE_SOURCES
        ${shiboken_scripting_generated_sources}
        ${python_scripting_backend_sources}
    )
    # Shiboken-generated files and Python backend sources are compiled with different
    # optimization flags (set by the shiboken CMake module), causing Clang to reject
    # the PCH built for labplot_core_obj.  Skip PCH for those files only.
    set_source_files_properties(${shiboken_scripting_generated_sources} ${python_scripting_backend_sources}
        PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    # Suppress shiboken-generated code warnings
    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang" OR CMAKE_CXX_COMPILER_ID STREQUAL "AppleClang")
        set_source_files_properties(${shiboken_scripting_generated_sources}
            PROPERTIES COMPILE_FLAGS "-Wno-keyword-macro -Wno-shadow")
    endif()
endif()

if(Qt${QT_VERSION_MAJOR}Mqtt_FOUND)
    list(APPEND GUI_SOURCES ${FRONTEND_DIR}/widgets/MQTTWillSettingsWidget.cpp)
    list(APPEND LABPLOT_DATASOURCES_SOURCES
        ${BACKEND_DIR}/datasources/MQTTClient.cpp
        ${BACKEND_DIR}/datasources/MQTTSubscription.cpp
        ${BACKEND_DIR}/datasources/MQTTTopic.cpp
    )
endif()

if(ENABLE_LIBORIGIN)
    list(APPEND LABPLOT_DATASOURCES_SOURCES ${BACKEND_DIR}/datasources/projects/OriginProjectParser.cpp)
endif()

set(NSL_SOURCES
    ${BACKEND_DIR}/nsl/nsl_baseline.cpp
    ${BACKEND_DIR}/nsl/nsl_changepoint.c
    ${BACKEND_DIR}/nsl/nsl_conv.c
    ${BACKEND_DIR}/nsl/nsl_corr.c
    ${BACKEND_DIR}/nsl/nsl_dft.c
    ${BACKEND_DIR}/nsl/nsl_diff.c
    ${BACKEND_DIR}/nsl/nsl_filter.c
    ${BACKEND_DIR}/nsl/nsl_fit.c
    ${BACKEND_DIR}/nsl/nsl_geom.c
    ${BACKEND_DIR}/nsl/nsl_geom_linesim.c
    ${BACKEND_DIR}/nsl/nsl_hilbert.c
    ${BACKEND_DIR}/nsl/nsl_int.c
    ${BACKEND_DIR}/nsl/nsl_interp.c
    ${BACKEND_DIR}/nsl/nsl_kde.c
    ${BACKEND_DIR}/nsl/nsl_math.c
    ${BACKEND_DIR}/nsl/nsl_pcm.c
    ${BACKEND_DIR}/nsl/nsl_peak.cpp
    ${BACKEND_DIR}/nsl/nsl_randist.c
    ${BACKEND_DIR}/nsl/nsl_sf_basic.c
    ${BACKEND_DIR}/nsl/nsl_sf_kernel.c
    ${BACKEND_DIR}/nsl/nsl_sf_poly.c
    ${BACKEND_DIR}/nsl/nsl_sf_stats.c
    ${BACKEND_DIR}/nsl/nsl_sf_window.c
    ${BACKEND_DIR}/nsl/nsl_smooth.c
    ${BACKEND_DIR}/nsl/nsl_sort.c
    ${BACKEND_DIR}/nsl/nsl_stats.c
    ${BACKEND_DIR}/nsl/nsl_statistical_test.c

)

if(NOT MSVC_FOUND)
if(NOT LIBCERF_FOUND)
    list(APPEND NSL_SOURCES
        ${BACKEND_DIR}/nsl/Faddeeva.c
    )
endif()
endif()

if(Cantor_FOUND)
    set(CANTOR_SOURCES
        ${FRONTEND_DIR}/dockwidgets/NotebookDock.cpp
        ${BACKEND_DIR}/notebook/VariableParser.cpp
        ${BACKEND_DIR}/notebook/Notebook.cpp
        ${FRONTEND_DIR}/notebook/NotebookView.cpp
    )
    set(CANTOR_UI_SOURCES ${FRONTEND_DIR}/ui/dockwidgets/notebookdock.ui)
    set(UI_SOURCES ${UI_SOURCES} ${CANTOR_UI_SOURCES})
endif()

set(TOOLS_SOURCES
    ${TOOLS_DIR}/ColorMapsManager.cpp
    ${TOOLS_DIR}/EquationHighlighter.cpp
    ${TOOLS_DIR}/TeXRenderer.cpp
)

bison_target(GslParser
    ${BACKEND_DIR}/gsl/parser.ypp
    ${CMAKE_CURRENT_BINARY_DIR}/gsl_parser.cpp
)
set(GENERATED_SOURCES
    ${BISON_GslParser_OUTPUTS}
)

##############################################################################
INCLUDE_DIRECTORIES(. ${BACKEND_DIR}/gsl ${GSL_INCLUDE_DIR})
set(LABPLOT_SRCS ${GUI_SOURCES})
ki18n_wrap_ui(LABPLOT_SRCS ${UI_SOURCES})

# static library
add_library(labplotnsllib STATIC ${NSL_SOURCES})
set_target_properties(labplotnsllib PROPERTIES POSITION_INDEPENDENT_CODE ON)

# OBJECT libraries per module
add_library(labplot_core_obj OBJECT ${LABPLOT_CORE_SOURCES})
add_library(labplot_data_obj OBJECT ${LABPLOT_DATA_SOURCES})
add_library(labplot_worksheet_obj OBJECT ${LABPLOT_WORKSHEET_SOURCES})
add_library(labplot_datasources_obj OBJECT ${LABPLOT_DATASOURCES_SOURCES})

# labplotbackendlib aggregates all OBJECT libs + generated/UI sources into one STATIC lib
add_library(labplotbackendlib STATIC
    ${UI_SOURCES}
    ${GENERATED_SOURCES}
    ${LABPLOT_MQTT_WIDGET_SOURCES}
    $<TARGET_OBJECTS:labplot_core_obj>
    $<TARGET_OBJECTS:labplot_data_obj>
    $<TARGET_OBJECTS:labplot_worksheet_obj>
    $<TARGET_OBJECTS:labplot_datasources_obj>
)
set_target_properties(labplotbackendlib PROPERTIES POSITION_INDEPENDENT_CODE ON)

add_library(labplotlib STATIC ${LABPLOT_SRCS} ${CANTOR_SOURCES} ${DATASOURCES_SOURCES} ${FRONTEND_SOURCES} ${TOOLS_SOURCES} ${QTMOC_HDRS})
set_target_properties(labplotlib PROPERTIES POSITION_INDEPENDENT_CODE ON)

# Pass HAVE_SCRIPTING to moc so #ifdef guards work in Q_OBJECT classes
if(ENABLE_SCRIPTING)
    set_target_properties(labplotlib PROPERTIES AUTOMOC_MOC_OPTIONS "-DHAVE_SCRIPTING")
endif()

# Propagate include path to all OBJECT libs so AUTOMOC and compilation find NumberSpinBox.h, etc.
foreach(_labplot_obj labplot_core_obj labplot_data_obj labplot_worksheet_obj labplot_datasources_obj)
    target_include_directories(${_labplot_obj} PRIVATE ${FRONTEND_DIR}/widgets)
endforeach()
target_include_directories(labplotbackendlib PUBLIC ${FRONTEND_DIR}/widgets) # so that the MOC finds numberSpinbox.h
target_include_directories(labplotlib PUBLIC ${FRONTEND_DIR}/widgets) # so that the MOC finds numberSpinbox.h

# add system QADS include path
# Note: ads::qtadvanceddocking-qt6 is always available (either found as a system package
# or built as a bundled target via add_subdirectory(3rdparty)). When using the bundled
# version, qtadvanceddocking-qt${QT_VERSION_MAJOR}_FOUND is FALSE, so we must NOT guard
# this with if(_FOUND). labplotbackendlib and labplotlib also link it unconditionally.
if(qtadvanceddocking-qt${QT_VERSION_MAJOR}_FOUND)
    get_target_property(QADS_LIBRARIES ads::qtadvanceddocking-qt${QT_VERSION_MAJOR} INTERFACE_LINK_LIBRARIES)
    message(STATUS "QADS Found: ${QADS_LIBRARIES}")
endif()
# Apply compile definitions and Qt/KF link targets (for include paths) to all OBJECT libs
foreach(_labplot_obj labplot_core_obj labplot_data_obj labplot_worksheet_obj labplot_datasources_obj)
    target_compile_definitions(${_labplot_obj} PRIVATE ${LABPLOT_COMPILE_DEFINITIONS})
    target_link_libraries(${_labplot_obj} PRIVATE
        Qt${QT_MAJOR_VERSION}::Core
        Qt${QT_MAJOR_VERSION}::Concurrent
        Qt${QT_MAJOR_VERSION}::Gui
        Qt${QT_MAJOR_VERSION}::Widgets
        Qt${QT_MAJOR_VERSION}::Network
        Qt${QT_MAJOR_VERSION}::Xml
        Qt${QT_MAJOR_VERSION}::PrintSupport
        KF${KF_MAJOR_VERSION}::ConfigCore
        KF${KF_MAJOR_VERSION}::I18n
        KF${KF_MAJOR_VERSION}::ConfigWidgets
        KF${KF_MAJOR_VERSION}::Archive
        KF${KF_MAJOR_VERSION}::TextWidgets
        KF${KF_MAJOR_VERSION}::CoreAddons
        qtadvanceddocking-qt${QT_VERSION_MAJOR}
    )

    # Precompiled headers: parse common Qt/KF and LabPlot lib/ headers once per OBJECT lib.
    target_precompile_headers(${_labplot_obj} PRIVATE
        <QObject>
        <QVector>
        <QString>
        <QColor>
        <QRectF>
        <KLocalizedString>
        "backend/lib/macros.h"
        "backend/lib/macrosCurve.h"
        "backend/lib/commandtemplates.h"
        "backend/lib/Debug.h"
        "backend/lib/Range.h"
        "backend/lib/XmlStreamReader.h"
    )
endforeach()
target_compile_definitions(labplotbackendlib PRIVATE ${LABPLOT_COMPILE_DEFINITIONS})
target_compile_definitions(labplotlib PRIVATE ${LABPLOT_COMPILE_DEFINITIONS})

if(READSTAT_FOUND)   # system readstat needs libiconv
    find_library(ICONV_LIBRARIES NAMES iconv libiconv libconv-2)
    if(ICONV_LIBRARIES)
        message(status "FOUND iconv: ${ICONV_LIBRARIES}. Adding with --no-as-needed")
    endif()
endif()
if(NOT ICONV_LIBRARIES)
    set(ICONV_LIBRARIES "")
endif()
if(UNIX AND NOT APPLE)
    set(TURN_OFF_AS_NEEDED "-Wl,--no-as-needed")
    set(TURN_ON_AS_NEEDED "-Wl,--as-needed")
endif()
target_link_libraries(labplotnsllib
    Qt${QT_MAJOR_VERSION}::Core
    Qt${QT_MAJOR_VERSION}::Widgets    # QApplication
    ${TURN_OFF_AS_NEEDED}
    ${GSL_LIBRARIES}
    ${ICONV_LIBRARIES}
    ${TURN_ON_AS_NEEDED}
    ${LIBCERF_LIBRARIES}
    ${FFTW3_LIBRARIES}
)
target_link_libraries(labplotbackendlib
    Qt${QT_MAJOR_VERSION}::Core
    Qt${QT_MAJOR_VERSION}::Concurrent   # QConcurrent
    Qt${QT_MAJOR_VERSION}::Gui    # QColor
    Qt${QT_MAJOR_VERSION}::Widgets    # QApplication
    Qt${QT_MAJOR_VERSION}::Network    # QLocalSocket
    Qt${QT_MAJOR_VERSION}::Xml    # QDomElement (Cantor)
    Qt${QT_MAJOR_VERSION}::PrintSupport    # QPrintDialog
    Qt${QT_MAJOR_VERSION}::Graphs	# For 3D Plots
    Qt${QT_MAJOR_VERSION}::GraphsWidgets	# For 3D Plot Widgets
    KF${KF_MAJOR_VERSION}::ConfigCore    # KConfigGroup
    KF${KF_MAJOR_VERSION}::I18n
    KF${KF_MAJOR_VERSION}::ConfigWidgets    # KStandardAction
    KF${KF_MAJOR_VERSION}::Archive    # KFilterDev
    KF${KF_MAJOR_VERSION}::TextWidgets    # KTextEdit
    KF${KF_MAJOR_VERSION}::CoreAddons    # kcoreaddons_version.h
    ${ZLIB_LIBRARIES}
    ${LZ4_LIBRARIES}
    ${TURN_OFF_AS_NEEDED}
    ${GSL_LIBRARIES}
    ${TURN_ON_AS_NEEDED}
    ${HDF5_LIBRARIES}
    ${FFTW3_LIBRARIES}
    ${netCDF_LIBRARIES}
    ${CFITSIO_LIBRARIES}
    ${LIBCERF_LIBRARIES}
    ${MATIO_LIBRARIES}
    ${READSTAT_LIBRARIES}
    qtadvanceddocking-qt${QT_VERSION_MAJOR}
)

if(Arrow_FOUND AND Parquet_FOUND)
    target_link_libraries(labplotbackendlib Arrow::arrow_shared Parquet::parquet_shared)
    # Suppress -Wundef for Arrow/Parquet headers which use #if _WIN32 instead of #ifdef
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        set_source_files_properties(
            ${CMAKE_CURRENT_SOURCE_DIR}/backend/datasources/filters/ParquetFilter.cpp
            PROPERTIES COMPILE_OPTIONS "-Wno-undef"
        )
    endif()
endif()

if(ENABLE_SCRIPTING)
target_link_libraries(labplot_core_obj PRIVATE KF${KF_MAJOR_VERSION}::TextEditor)
target_link_libraries(labplotbackendlib KF${KF_MAJOR_VERSION}::TextEditor)
# Script.cpp (in labplot_core_obj) includes ScriptEditor.h which includes ui_scripteditorwidget.h.
# AUTOUIC only scans direct includes in the target's own .cpp files, not transitive header
# includes. Adding the .ui file as a source makes AUTOUIC generate the header for this target.
target_sources(labplot_core_obj PRIVATE ${FRONTEND_DIR}/ui/script/scripteditorwidget.ui)
endif()

if(ENABLE_PYTHON_SCRIPTING)
target_link_libraries(labplot_core_obj PRIVATE ${python_scripting_link_libraries})
target_include_directories(labplot_core_obj PRIVATE ${python_scripting_includes})
target_link_libraries(labplotbackendlib ${python_scripting_link_libraries})
# SettingsScriptingPage.cpp uses Python C-API directly (Py_IsInitialized, Py_GetPrefix, etc.)
set_property(SOURCE ${FRONTEND_DIR}/SettingsScriptingPage.cpp APPEND PROPERTY
    INCLUDE_DIRECTORIES $<TARGET_PROPERTY:Python3::Python,INTERFACE_INCLUDE_DIRECTORIES>)
endif()

target_link_libraries(labplotlib
    Qt${QT_MAJOR_VERSION}::Sql
    Qt${QT_MAJOR_VERSION}::PrintSupport    # QPrinter
	Qt${QT_MAJOR_VERSION}::Graphs	# For 3D Plots
        Qt${QT_MAJOR_VERSION}::Widgets	# For 3D Plots
#     Qt${QT_MAJOR_VERSION}::Qml
#     Qt${QT_MAJOR_VERSION}::Quick
#     Qt${QT_MAJOR_VERSION}::QuickWidgets
    KF${KF_MAJOR_VERSION}::Completion
    KF${KF_MAJOR_VERSION}::Crash
    KF${KF_MAJOR_VERSION}::IconThemes
    KF${KF_MAJOR_VERSION}::KIOCore
    KF${KF_MAJOR_VERSION}::KIOFileWidgets
    KF${KF_MAJOR_VERSION}::KIOWidgets
    KF${KF_MAJOR_VERSION}::XmlGui
    KF${KF_MAJOR_VERSION}::I18n
    KF${KF_MAJOR_VERSION}::Archive    # KFilterDev
    KF${KF_MAJOR_VERSION}::TextWidgets    # KTextEdit
    ${Poppler_LIBRARIES}
    qtadvanceddocking-qt${QT_VERSION_MAJOR}
    KF${KF_MAJOR_VERSION}::TextEditor
    KF${KF_MAJOR_VERSION}::SyntaxHighlighting
)

if(ENABLE_SCRIPTING)
target_link_libraries(labplotlib KF${KF_MAJOR_VERSION}::TextEditor)
endif()

if(Qt${QT_MAJOR_VERSION}SerialPort_FOUND)
    foreach(_labplot_obj labplot_core_obj labplot_data_obj labplot_worksheet_obj labplot_datasources_obj)
        target_link_libraries(${_labplot_obj} PRIVATE Qt${QT_MAJOR_VERSION}::SerialPort)
    endforeach()
    target_link_libraries(labplotbackendlib Qt${QT_MAJOR_VERSION}::SerialPort)
    target_link_libraries(labplotlib Qt${QT_MAJOR_VERSION}::SerialPort)
endif()
if(Qt${QT_MAJOR_VERSION}Svg_FOUND)
    target_link_libraries(labplotlib Qt${QT_MAJOR_VERSION}::Svg)
endif()
if(Qt${QT_MAJOR_VERSION}Mqtt_FOUND)
    foreach(_labplot_obj labplot_core_obj labplot_data_obj labplot_worksheet_obj labplot_datasources_obj)
        target_link_libraries(${_labplot_obj} PRIVATE Qt${QT_MAJOR_VERSION}::Mqtt)
    endforeach()
    target_link_libraries(labplotbackendlib Qt${QT_MAJOR_VERSION}::Mqtt)
    target_link_libraries(labplotlib Qt${QT_MAJOR_VERSION}::Mqtt)
endif()
if(KF${KF_MAJOR_VERSION}SyntaxHighlighting_FOUND)
    target_link_libraries(labplotlib KF${KF_MAJOR_VERSION}::SyntaxHighlighting)
endif()
if(KF${KF_MAJOR_VERSION}UserFeedback_FOUND)
    target_link_libraries(labplotlib KF${KF_MAJOR_VERSION}::UserFeedbackCore KF${KF_MAJOR_VERSION}::UserFeedbackWidgets)
endif()
if(Discount_FOUND)
    target_link_libraries(labplotlib Discount::Lib)
endif()
if(Orcus_FOUND)
    target_link_libraries(labplotlib ${Orcus_LIBRARIES} ${Ixion_LIBRARY})
endif()
if(KF${KF_MAJOR_VERSION}NewStuff_FOUND)
	target_link_libraries(labplotlib KF${KF_MAJOR_VERSION}::NewStuffWidgets)
endif()
if(KF${KF_MAJOR_VERSION}Purpose_FOUND)
    target_link_libraries(labplotlib KF${KF_MAJOR_VERSION}::PurposeWidgets)
endif()
if(ZSTD_FOUND)
    target_link_libraries(labplotbackendlib ${ZSTD_LIBRARIES})
endif()

if(Cantor_FOUND)
    # KFX::Service, KFX::Parts is optional but required by Cantor
    target_link_libraries(labplotbackendlib Cantor::cantorlibs KF${KF_MAJOR_VERSION}::Service KF${KF_MAJOR_VERSION}::Parts)
    target_link_libraries(labplotlib Cantor::cantorlibs KF${KF_MAJOR_VERSION}::Service KF${KF_MAJOR_VERSION}::Parts)
endif()

if(ENABLE_READSTAT)
    # build before using
    if(BUILD_READSTAT)
        add_dependencies(labplotbackendlib 3rdparty_readstat)
    endif()
    if(READSTAT_FOUND)
        target_link_libraries(labplotbackendlib ${READSTAT_LIBRARIES} ${ZLIB_LIBRARIES})
    endif()
endif()

if(ENABLE_XLSX)
    # build before use
    if(BUILD_QXLSX)
        target_include_directories(labplot_datasources_obj PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/3rdparty/QXlsx/header")
        add_dependencies(labplot_datasources_obj QXlsx)
        target_include_directories(labplotbackendlib PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/3rdparty/QXlsx/header")
        add_dependencies(labplotbackendlib QXlsx)
        target_include_directories(labplotlib PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/3rdparty/QXlsx/header")
        add_dependencies(labplotlib QXlsx)
    endif()

    if(QXLSX_FOUND)
        target_include_directories(labplot_datasources_obj PRIVATE ${QXLSX_INCLUDE_DIR})
        target_include_directories(labplotbackendlib PUBLIC ${QXLSX_INCLUDE_DIR})
        target_include_directories(labplotlib PUBLIC ${QXLSX_INCLUDE_DIR})
    endif()

    if(QXLSX_FOUND OR BUILD_QXLSX)
        target_link_libraries(labplotbackendlib QXlsx)
    endif()
endif()

if(ENABLE_LIBORIGIN)
    if(LIBORIGIN_FOUND)
        target_include_directories(labplot_core_obj PRIVATE ${LIBORIGIN_INCLUDE_DIR} "${CMAKE_CURRENT_SOURCE_DIR}/3rdparty/liborigin")
        target_include_directories(labplot_datasources_obj PRIVATE ${LIBORIGIN_INCLUDE_DIR} "${CMAKE_CURRENT_SOURCE_DIR}/3rdparty/liborigin")
        target_include_directories(labplotbackendlib PUBLIC ${LIBORIGIN_INCLUDE_DIR} "${CMAKE_CURRENT_SOURCE_DIR}/3rdparty/liborigin")
        target_link_libraries(labplotbackendlib ${LIBORIGIN_LIBRARIES})
        target_include_directories(labplotlib PUBLIC ${LIBORIGIN_INCLUDE_DIR} "${CMAKE_CURRENT_SOURCE_DIR}/3rdparty/liborigin")
    else() # own version
        target_include_directories(labplot_core_obj PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/3rdparty/liborigin")
        target_include_directories(labplot_datasources_obj PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/3rdparty/liborigin")
        target_include_directories(labplotbackendlib PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/3rdparty/liborigin")
        target_link_libraries(labplotbackendlib liborigin-static)
        target_include_directories(labplotlib PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/3rdparty/liborigin")
    endif()
endif()

if(LZ4_FOUND)
    target_include_directories(labplotbackendlib PUBLIC ${LZ4_INCLUDE_DIR})
endif()

if(PSAPI)
    target_link_libraries(labplotlib ${PSAPI})
endif()

if(APPLE AND ENABLE_TOUCHBAR)
    target_link_libraries(labplotlib KDMacTouchBar)
endif()


# icons for the executable and project files on Windows and Mac OS X

set(LABPLOT_ICONS
    ${CMAKE_CURRENT_SOURCE_DIR}/../icons/16-apps-labplot.png
    ${CMAKE_CURRENT_SOURCE_DIR}/../icons/32-apps-labplot.png
    ${CMAKE_CURRENT_SOURCE_DIR}/../icons/48-apps-labplot.png
    ${CMAKE_CURRENT_SOURCE_DIR}/../icons/64-apps-labplot.png
    ${CMAKE_CURRENT_SOURCE_DIR}/../icons/128-apps-labplot.png
    ${CMAKE_CURRENT_SOURCE_DIR}/../icons/256-apps-labplot.png
    ${CMAKE_CURRENT_SOURCE_DIR}/../icons/512-apps-labplot.png
)
set(LML_ICONS
    ${CMAKE_CURRENT_SOURCE_DIR}/../icons/16-application-x-labplot.png
    ${CMAKE_CURRENT_SOURCE_DIR}/../icons/32-application-x-labplot.png
    ${CMAKE_CURRENT_SOURCE_DIR}/../icons/48-application-x-labplot.png
    ${CMAKE_CURRENT_SOURCE_DIR}/../icons/64-application-x-labplot.png
    ${CMAKE_CURRENT_SOURCE_DIR}/../icons/128-application-x-labplot.png
    ${CMAKE_CURRENT_SOURCE_DIR}/../icons/256-application-x-labplot.png
    ${CMAKE_CURRENT_SOURCE_DIR}/../icons/512-application-x-labplot.png
)

if(ENABLE_PYTHON_SCRIPTING)
get_target_property(labplotlib_INCLUDE_DIRECTORIES labplotlib INCLUDE_DIRECTORIES)
get_target_property(labplotbackendlib_INCLUDE_DIRECTORIES labplotbackendlib INCLUDE_DIRECTORIES)
get_target_property(labplotnsllib_INCLUDE_DIRECTORIES labplotnsllib INCLUDE_DIRECTORIES)
get_target_property(KFi18n_INCLUDE_DIRECTORIES KF${KF_MAJOR_VERSION}::I18n INTERFACE_INCLUDE_DIRECTORIES)

target_include_directories(labplot_core_obj PRIVATE ${Python3_INCLUDE_DIRS})
target_include_directories(labplotbackendlib PUBLIC ${Python3_INCLUDE_DIRS})

generate_shiboken_sources(
    PACKAGE_NAME ${scripting_library}
    VERSION ${PROJECT_VERSION}
    WRAPPED_HEADER ${scripting_wrapped_header}
    TYPESYSTEM ${scripting_typesystem_file}
    GENERATED_SOURCES ${shiboken_scripting_generated_sources}
    INCLUDES ${labplotlib_INCLUDE_DIRECTORIES} ${labplotbackendlib_INCLUDE_DIRECTORIES} ${labplotnsllib_INCLUDE_DIRECTORIES} ${Qt${QT_MAJOR_VERSION}Core_INCLUDE_DIRS} ${Qt${QT_MAJOR_VERSION}Gui_INCLUDE_DIRS} ${Qt${QT_MAJOR_VERSION}Widgets_INCLUDE_DIRS} ${KFi18n_INCLUDE_DIRECTORIES}
    QT_VERSION ${QT_MIN_VERSION}
    HOMEPAGE_URL "https://invent.kde.org/education/labplot"
    ISSUES_URL "https://bugs.kde.org/describecomponents.cgi?product=labplot2"
    AUTHOR "The LabPlot Team"
    README ../README.md
)
endif()

add_subdirectory(3rdparty)

# main executable
set(LABPLOT_SOURCE ${FRONTEND_DIR}/LabPlot.cpp)

# create icon files on WIN/MAC and add icons to the executable
if(${ECM_VERSION} VERSION_GREATER "5.48.0")
    # creates LABPLOT_ICONS.ico/LABPLOT_ICONS.icns
    ecm_add_app_icon(LABPLOT_SOURCE ICONS ${LABPLOT_ICONS} OUTFILE_BASENAME LABPLOT_ICONS)
else()
    # creates LABPLOT_SOURCE.ico/LABPLOT_SOURCE.icns
    ecm_add_app_icon(LABPLOT_SOURCE ICONS ${LABPLOT_ICONS})
endif()

# create LML_ICONS.icns on MACOSX
if(APPLE AND ${ECM_VERSION} VERSION_GREATER "5.48.0")
    ecm_add_app_icon(LABPLOT_SOURCE ICONS ${LML_ICONS} OUTFILE_BASENAME LML_ICONS)
endif()

add_executable(labplot ${LABPLOT_SOURCE} ${GUI_QRC} ${qml_QRC})
target_link_libraries(labplot labplotbackendlib labplotlib labplotnsllib)

#if(KUserFeedbackQt6_FOUND)
#    target_link_libraries(labplot KUserFeedbackCoreQt6 KUserFeedbackWidgetsQt6)
#endif()
target_compile_definitions(labplot PRIVATE ${LABPLOT_COMPILE_DEFINITIONS})

# macOS: Rewrite the versioned Python framework reference to the "Current" symlink
# so the binary follows in-place Python upgrades (e.g., python.org installer updating
# Python.framework/Versions/Current from 3.11 to 3.13). Without this, the binary
# would be pinned to the specific minor version used at build time.
# if(APPLE AND ENABLE_PYTHON_SCRIPTING)
#    add_custom_command(TARGET labplot POST_BUILD
#        COMMAND install_name_tool -change
#            "@rpath/Python.framework/Versions/${Python3_VERSION_MAJOR}.${Python3_VERSION_MINOR}/Python"
#            "@rpath/Python.framework/Versions/Current/Python"
#            "$<TARGET_FILE:labplot>"
#        COMMENT "labplot: rewriting Python framework path ${Python3_VERSION_MAJOR}.${Python3_VERSION_MINOR} -> Current for stable ABI"
#        VERBATIM
#    )
#endif()

# see more: https://github.com/python/cpython/issues/104612#issuecomment-1755544510
#if (ENABLE_PYTHON_SCRIPTING AND UNIX AND NOT APPLE)
#    find_program(PATCHELF_EXECUTABLE patchelf REQUIRED)
#    find_program(GREP_EXECUTABLE grep REQUIRED)
#    add_custom_command(
#        TARGET labplot POST_BUILD
#        COMMAND ${PATCHELF_EXECUTABLE}
#                --replace-needed
#                ${_python_soname}
#                libpython3.so
#                $<TARGET_FILE:labplot>
#        COMMAND ${CMAKE_COMMAND} -E env sh -c "${PATCHELF_EXECUTABLE} --print-needed $<TARGET_FILE:labplot> | ${GREP_EXECUTABLE} -qx libpython3.so"
#        COMMENT "labplot: replacing versioned Python soname ${_python_soname} -> libpython3.so"
#        VERBATIM
#    )
#endif()

if(APPLE) # Apple app package
    set_target_properties(labplot PROPERTIES MACOSX_BUNDLE_INFO_PLIST ${CMAKE_CURRENT_SOURCE_DIR}/Info.plist)
    set_target_properties(labplot PROPERTIES
    MACOSX_BUNDLE_BUNDLE_NAME "LabPlot"
    MACOSX_BUNDLE_LONG_VERSION_STRING "${labplot_VERSION}"
    MACOSX_BUNDLE_SHORT_VERSION_STRING "${labplot_VERSION}"
    MACOSX_BUNDLE_GUI_IDENTIFIER "org.kde.labplot")

    # Add entitlements for code signing to allow loading Python packages with different signatures.
    # Required to be able to install user-specific packages (numpy, etc.) and not being blocked by the
    # check for the TeamID created during the signing step.
    set_target_properties(labplot PROPERTIES
        XCODE_ATTRIBUTE_CODE_SIGN_ENTITLEMENTS "${CMAKE_SOURCE_DIR}/labplot.entitlements"
    )
endif()

############## installation ################################
install(TARGETS labplot ${KDE_INSTALL_TARGETS_DEFAULT_ARGS})
install(FILES ${FRONTEND_DIR}/splash.png ${FRONTEND_DIR}/labplot.ico ${CMAKE_CURRENT_SOURCE_DIR}/../icons/application-x-labplot.ico DESTINATION ${KDE_INSTALL_DATADIR}/${PROJECT_NAME})
install(FILES org.kde.labplot.desktop DESTINATION ${KDE_INSTALL_APPDIR})
install(FILES labplot.xml DESTINATION ${KDE_INSTALL_MIMEDIR})
# if(${ECM_VERSION} VERSION_GREATER "5.58.0")
#     install(FILES labplot2_themes.knsrc DESTINATION ${KDE_INSTALL_KNSRCDIR})
#     install(FILES labplot2_datasets.knsrc DESTINATION ${KDE_INSTALL_KNSRCDIR})
# else ()
#     install(FILES labplot2_themes.knsrc DESTINATION ${KDE_INSTALL_CONFDIR})
#     install(FILES labplot2_datasets.knsrc DESTINATION ${KDE_INSTALL_CONFDIR})
# endif()
update_xdg_mimetypes(${KDE_INSTALL_MIMEDIR})
