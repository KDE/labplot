/*
	File                 : PlotTemplateDialog.cpp
	Project              : LabPlot
	Description          : dialog to load user-defined and built-in plot templates
	--------------------------------------------------------------------
	SPDX-FileCopyrightText: 2022 Martin Marmsoler <martin.marmsoler@gmail.com>
	SPDX-FileCopyrightText: 2022-2026 Alexander Semke <alexander.semke@web.de>
	SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "PlotTemplateDialog.h"
#include "ui_PlotTemplateDialog.h"

#include "backend/core/Project.h"
#include "backend/core/Settings.h"
#include "backend/lib/XmlStreamReader.h"
#include "backend/worksheet/Worksheet.h"
#include "backend/worksheet/plots/cartesian/XYAnalysisCurve.h"
#include "backend/worksheet/plots/cartesian/XYEquationCurve.h"
#include "frontend/GuiTools.h"
#include "frontend/PlotTemplateManager.h"
#include "frontend/worksheet/WorksheetView.h"

#include <QDirIterator>
#include <QFileDialog>
#include <QFileInfo>
#include <QSizePolicy>
#include <QStandardItemModel>
#include <QTimer>
#include <QWindow>

#include <KConfig>
#include <KConfigGroup>
#include <KLocalizedString>
#include <KMessageWidget>
#include <KUrlComboBox>
#include <KWindowConfig>

namespace {
const QLatin1String lastDirConfigEntry = QLatin1String("LastPlotTemplateDir");

enum LocationIndex {
	BuiltIn = 0,
	UserTemplates = 1,
	CustomFolder = 2
};
}

const QString PlotTemplateDialog::format = QLatin1String(".labplot_template");

PlotTemplateDialog::PlotTemplateDialog(QWidget* parent)
	: QDialog(parent)
	, ui(new Ui::PlotTemplateDialog) {
	ui->setupUi(this);

	setWindowTitle(i18nc("@title:window", "Plot Area Templates"));
	setWindowIcon(QIcon::fromTheme(QLatin1String("document-new-from-template")));

	ui->cbLocation->addItem(i18n("Built-in Templates"));
	ui->cbLocation->addItem(i18n("User Templates"));
	ui->cbLocation->addItem(i18n("Custom Folder"));
	ui->pbCustomFolder->setIcon(QIcon::fromTheme(QLatin1String("document-open-folder")));

	// custom folder combobox - must be created programmatically since KUrlComboBox requires mode in constructor
	m_cbCustomFolder = new KUrlComboBox(KUrlComboBox::Mode::Directories, this);
	m_cbCustomFolder->setMaxItems(7);
	auto* gridLayout = qobject_cast<QGridLayout*>(ui->frame->layout());
	if (gridLayout)
		gridLayout->addWidget(m_cbCustomFolder, 1, 1);

	QString info = i18n("Location of plot area templates");
	ui->lLocation->setToolTip(info);
	ui->cbLocation->setToolTip(info);

	info = i18n("Custom folder for the location of plot area templates");
	ui->lCustomFolder->setToolTip(info);
	m_cbCustomFolder->setToolTip(info);

	ui->pbCustomFolder->setToolTip(i18n("Open the folder for the location of plot area templates"));

	KConfigGroup conf = Settings::group(QLatin1String("PlotTemplateDialog"));

	ui->lThumbnail->hide();
	ui->lThumbnail->installEventFilter(this);
	ui->lDescription->hide();

	mTemplateListModelDefault = new TemplateListModel(this);
	mTemplateListModelCustom = new TemplateListModel(this);
	m_builtinManager = PlotTemplateManager::instance();

	connect(ui->pbCustomFolder, &QPushButton::pressed, this, &PlotTemplateDialog::chooseTemplateSearchPath);
	connect(m_cbCustomFolder, &KUrlComboBox::urlActivated, this, [this](const QUrl& url) {
		customTemplatePathChanged(url.toLocalFile());
	});
	connect(ui->lvInstalledTemplates->selectionModel(), &QItemSelectionModel::currentChanged, this, &PlotTemplateDialog::listViewTemplateChanged);
	connect(ui->lvInstalledTemplates, &QListView::doubleClicked, this, &QDialog::accept);
	connect(ui->tvBuiltinTemplates, &QTreeView::doubleClicked, this, &QDialog::accept);
	connect(ui->cbLocation, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &PlotTemplateDialog::changePreviewSource);

	// restore saved settings if available
	create(); // ensure there's a window created
	if (conf.exists()) {
		KWindowConfig::restoreWindowSize(windowHandle(), conf);
		resize(windowHandle()->size()); // workaround for QTBUG-40584
	} else
		resize(QSize(0, 0).expandedTo(minimumSize()));

	ui->cbLocation->setCurrentIndex(conf.readEntry(QLatin1String("Location"), 0));
	const QString customPath = conf.readEntry(lastDirConfigEntry, QString());
	m_cbCustomFolder->setUrls(conf.readEntry(QLatin1String("CustomFolderHistory"), QStringList()));

	// defer the template scanning until the dialog is shown
	QTimer::singleShot(0, this, [this, customPath]() {
		loadBuiltinTemplates();
		mTemplateListModelDefault->setSearchPath(defaultTemplateInstallPath());
		mTemplateListModelCustom->setSearchPath(customPath.isEmpty() ? defaultTemplateInstallPath() : customPath);
		m_cbCustomFolder->setUrl(QUrl::fromLocalFile(mTemplateListModelCustom->searchPath()));

		changePreviewSource(ui->cbLocation->currentIndex());
	});
}

PlotTemplateDialog::~PlotTemplateDialog() {
	// save current settings
	KConfigGroup conf = Settings::group(QLatin1String("PlotTemplateDialog"));
	KWindowConfig::saveWindowSize(windowHandle(), conf);
	conf.writeEntry(QLatin1String("Location"), ui->cbLocation->currentIndex());
	conf.writeEntry(QLatin1String("CustomFolderHistory"), m_cbCustomFolder->urls());

	delete ui;
}

void PlotTemplateDialog::loadBuiltinTemplates() {
	if (m_builtinModel)
		return; // already loaded

	m_builtinModel = new QStandardItemModel(this);

	const auto& collections = m_builtinManager->collectionNames();
	for (const auto& collection : collections) {
		auto* collectionItem = new QStandardItem(collection);
		collectionItem->setEditable(false);
		collectionItem->setSelectable(false);
		collectionItem->setData(QString(), Qt::UserRole + 1); // no path for category items

		const auto& templates = m_builtinManager->templateNames(collection);
		for (const auto& templateName : templates) {
			auto* templateItem = new QStandardItem(templateName);
			templateItem->setEditable(false);
			templateItem->setData(m_builtinManager->path(templateName), Qt::UserRole + 1); // file path
			templateItem->setData(m_builtinManager->description(templateName), Qt::UserRole + 2); // description

			// set thumbnail as decoration if available
			const QPixmap& thumb = m_builtinManager->thumbnail(templateName);
			if (!thumb.isNull())
				templateItem->setIcon(QIcon(thumb.scaled(32, 32, Qt::KeepAspectRatio, Qt::SmoothTransformation)));

			collectionItem->appendRow(templateItem);
		}

		if (collectionItem->rowCount() > 0)
			m_builtinModel->appendRow(collectionItem);
	}

	ui->tvBuiltinTemplates->setModel(m_builtinModel);
	ui->tvBuiltinTemplates->expandAll();

	connect(ui->tvBuiltinTemplates->selectionModel(), &QItemSelectionModel::currentChanged, this, &PlotTemplateDialog::treeViewTemplateChanged);
}

void PlotTemplateDialog::customTemplatePathChanged(const QString& path) {
	KConfigGroup conf = Settings::group(QLatin1String("PlotTemplateDialog"));
	if (!path.isEmpty())
		conf.writeEntry(lastDirConfigEntry, path);

	mTemplateListModelCustom->setSearchPath(path);
	ui->cbLocation->setToolTip(path); // custom path index is selected
	auto index = mTemplateListModelCustom->index(0, 0);
	ui->lvInstalledTemplates->setCurrentIndex(index);

	// Because if the modelindex is invalid showPreview() will not be
	// called because currentIndex will not trigger indexChange
	if (!index.isValid())
		showPreview();
}

QString PlotTemplateDialog::defaultTemplateInstallPath() {
	// folder where config files will be stored in object specific sub-folders:
	// Linux    - ~/.local/share/labplot/plot_templates/
	// Mac      - /Library/Application Support/labplot
	// Windows  - C:/Users/<USER>/AppData/Roaming/labplot/plot_templates/
	return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QLatin1String("/plot_templates/");
}

void PlotTemplateDialog::chooseTemplateSearchPath() {
	// Lock lock(mLoading); // No lock needed
	KConfigGroup conf = Settings::group(QLatin1String("PlotTemplateDialog"));
	const QString& dir = conf.readEntry(lastDirConfigEntry, QStandardPaths::writableLocation(QStandardPaths::HomeLocation));

	const QString& path = QFileDialog::getExistingDirectory(nullptr, i18nc("@title:window", "Select template search path"), dir);
	if (path.isEmpty())
		return;

	QStringList urls = m_cbCustomFolder->urls();
	urls.insert(0, QUrl::fromLocalFile(path).url());
	m_cbCustomFolder->setUrls(urls);
	m_cbCustomFolder->setCurrentText(urls.first());
	customTemplatePathChanged(path);
}

CartesianPlot* PlotTemplateDialog::loadTemplate(const QString& path, QString* errorMessage, QByteArray* thumbnailData) {
	if (path.isEmpty()) {
		if (errorMessage)
			*errorMessage = i18n("No template path provided.");
		return nullptr;
	}

	QFile file(path);
	if (!file.exists()) {
		if (errorMessage)
			*errorMessage = i18n("File does not exist.");
		return nullptr;
	}

	if (!file.open(QIODevice::OpenModeFlag::ReadOnly)) {
		if (errorMessage)
			*errorMessage = i18n("Unable to read the file");
		return nullptr;
	}

	XmlStreamReader reader(&file);

	while (!(reader.isStartDocument() || reader.atEnd()))
		reader.readNext();

	if (reader.atEnd()) {
		DEBUG("XML error: No start document token found");
		if (errorMessage)
			*errorMessage = i18n("Failed to load the plot template");
		return nullptr;
	}

	reader.readNext();
	if (!reader.isDTD()) {
		DEBUG("XML error: No DTD token found");
		if (errorMessage)
			*errorMessage = i18n("Failed to load the plot template");
		return nullptr;
	}

	reader.readNext();
	if (!reader.isStartElement() || reader.name() != QLatin1String("PlotTemplate")) {
		DEBUG("XML error: No PlotTemplate found");
		if (errorMessage)
			*errorMessage = i18n("Failed to load the plot template");
		return nullptr;
	}

	bool ok;
	int xmlVersion = reader.readAttributeInt(QLatin1String("xmlVersion"), &ok);
	if (!ok) {
		DEBUG("XML error: xmlVersion not found");
		if (errorMessage)
			*errorMessage = i18n("Failed to load the plot template");
		return nullptr;
	}
	Project::setXmlVersion(xmlVersion);

	// read the thumbnail data if available
	const QString thumbBase64 = reader.attributes().value(QLatin1String("thumbnail")).toString();
	if (!thumbBase64.isEmpty() && thumbnailData)
		*thumbnailData = QByteArray::fromBase64(thumbBase64.toLatin1());

	reader.readNext();

	while (!((reader.isStartElement() && reader.name() == QLatin1String("cartesianPlot")) || reader.atEnd()))
		reader.readNext();

	if (reader.atEnd()) {
		DEBUG("XML error: No cartesianPlot found");
		if (errorMessage)
			*errorMessage = i18n("Failed to load the plot template");
		return nullptr;
	}

	auto* plot = new CartesianPlot(QLatin1String("plot"));
	plot->setIsLoading(true);
	if (!plot->load(&reader, false)) {
		DEBUG("Failed to load the plot template: " + reader.errorString().toStdString());
		if (errorMessage)
			*errorMessage = i18n("Failed to load the plot template");
		delete plot;
		return nullptr;
	}
	plot->setIsLoading(false);

	const auto& children = plot->children<WorksheetElement>(AbstractAspect::ChildIndexFlag::Recursive | AbstractAspect::ChildIndexFlag::IncludeHidden);
	for (auto* child : children)
		child->setIsLoading(false);

	for (auto* curve : plot->children<XYEquationCurve>())
		curve->recalculate();

	for (auto* curve : plot->children<XYAnalysisCurve>())
		curve->recalculate();

	plot->retransform();
	return plot;
}

CartesianPlot* PlotTemplateDialog::generatePlot() {
	const QString path = templatePath();
	if (path.isEmpty())
		return nullptr;

	QString errorMsg;
	m_thumbnailData.clear();
	auto* plot = loadTemplate(path, &errorMsg, &m_thumbnailData);
	if (!plot)
		updateErrorMessage(errorMsg);
	return plot;
}

bool PlotTemplateDialog::eventFilter(QObject* obj, QEvent* event) {
	if (obj == ui->lThumbnail && event->type() == QEvent::Resize) {
		if (!m_thumbnailData.isEmpty() && ui->lThumbnail->isVisible())
			updateThumbnail();
	}
	return QDialog::eventFilter(obj, event);
}

void PlotTemplateDialog::updateThumbnail() {
	const QSize labelSize = ui->lThumbnail->size();
	// load PNG and scale to fit label while preserving aspect ratio
	QImage image;
	image.loadFromData(m_thumbnailData, "PNG");
	const QPixmap pixmap = QPixmap::fromImage(image).scaled(labelSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
	ui->lThumbnail->setPixmap(pixmap);
}

/*! shows the preview of the currently selected template.
 * If a thumbnail is available in the template, show it.
 * Otherwise render the plot live (formatting correct, curves empty for old templates).
 */
void PlotTemplateDialog::showPreview() {
	auto* plot = generatePlot();
	if (!plot)
		return;

	if (m_messageWidget && m_messageWidget->isVisible())
		m_messageWidget->animatedHide();
	auto* button = ui->buttonBox->button(QDialogButtonBox::StandardButton::Ok);
	if (button)
		button->setEnabled(true);

	if (!m_thumbnailData.isEmpty()) {
		// render the thumbnail at the label's size
		if (m_worksheetView)
			m_worksheetView->hide();
		ui->lThumbnail->show();
		// defer thumbnail update until layout is complete
		QTimer::singleShot(0, this, &PlotTemplateDialog::updateThumbnail);
		delete plot; // not needed when showing thumbnail
	} else {
		// no thumbnail available (old template) - render the plot live
		if (!m_worksheet) {
			m_worksheet = new Worksheet(QString());
			m_worksheet->setInteractive(false);
			m_worksheet->setUseViewSize(true);
			m_worksheet->setLayoutTopMargin(0.);
			m_worksheet->setLayoutBottomMargin(0.);
			m_worksheet->setLayoutLeftMargin(0.);
			m_worksheet->setLayoutRightMargin(0.);
			m_worksheetView = m_worksheet->view();
			ui->lPreview->addWidget(m_worksheetView);
		}
		for (auto* p : m_worksheet->children<CartesianPlot>())
			m_worksheet->removeChild(p);
		ui->lThumbnail->hide();
		m_worksheetView->show();
		m_worksheet->addChild(plot);
	}

	// show description for built-in templates
	if (ui->cbLocation->currentIndex() == LocationIndex::BuiltIn) {
		const auto& index = ui->tvBuiltinTemplates->currentIndex();
		if (index.isValid()) {
			const QString& desc = index.data(Qt::UserRole + 2).toString();
			if (!desc.isEmpty()) {
				ui->lDescription->setText(desc);
				ui->lDescription->show();
			} else {
				ui->lDescription->hide();
			}
		}
	} else {
		ui->lDescription->hide();
	}
}

void PlotTemplateDialog::updateErrorMessage(const QString& message) {
	if (message.isEmpty()) {
		if (m_messageWidget && m_messageWidget->isVisible())
			m_messageWidget->animatedHide();
		if (m_worksheetView)
			m_worksheetView->show();
		auto* button = ui->buttonBox->button(QDialogButtonBox::StandardButton::Ok);
		if (button)
			button->setEnabled(true);
		return;
	}

	if (m_worksheetView)
		m_worksheetView->hide();
	ui->lThumbnail->hide();

	if (!m_messageWidget) {
		m_messageWidget = new KMessageWidget(this);
		m_messageWidget->setMessageType(KMessageWidget::Error);
		ui->lPreview->addWidget(m_messageWidget);
	}
	m_messageWidget->setText(message);
	m_messageWidget->animatedShow();

	auto* button = ui->buttonBox->button(QDialogButtonBox::StandardButton::Ok);
	if (button)
		button->setEnabled(false);
}

QString PlotTemplateDialog::templatePath() const {
	const int locationIndex = ui->cbLocation->currentIndex();

	if (locationIndex == LocationIndex::BuiltIn) {
		// built-in templates - get path from tree view
		const auto& index = ui->tvBuiltinTemplates->currentIndex();
		if (index.isValid())
			return index.data(Qt::UserRole + 1).toString();
		return {};
	}

	// user templates or custom folder - get path from list view
	return ui->lvInstalledTemplates->model()->data(ui->lvInstalledTemplates->currentIndex(), TemplateListModel::Roles::FilePathRole).toString();
}

void PlotTemplateDialog::listViewTemplateChanged(const QModelIndex& current, const QModelIndex& previous) {
	Q_UNUSED(current);
	Q_UNUSED(previous);
	if (mLoading)
		return;

	Lock lock(mLoading);
	showPreview();
}

void PlotTemplateDialog::treeViewTemplateChanged(const QModelIndex& current, const QModelIndex& previous) {
	Q_UNUSED(previous);
	if (mLoading)
		return;

	// only show preview for template items (not category items)
	const QString& path = current.data(Qt::UserRole + 1).toString();
	if (path.isEmpty()) {
		// category item selected - disable OK button
		auto* button = ui->buttonBox->button(QDialogButtonBox::StandardButton::Ok);
		if (button)
			button->setEnabled(false);
		ui->lThumbnail->hide();
		ui->lDescription->hide();
		return;
	}

	Lock lock(mLoading);
	showPreview();
}

void PlotTemplateDialog::changePreviewSource(int row) {
	if (mLoading)
		return;

	// show/hide custom folder controls
	const bool showCustomFolder = (row == LocationIndex::CustomFolder);
	ui->lCustomFolder->setVisible(showCustomFolder);
	m_cbCustomFolder->setVisible(showCustomFolder);
	ui->pbCustomFolder->setVisible(showCustomFolder);

	if (row == LocationIndex::BuiltIn) {
		// built-in templates - show tree view
		ui->stackedWidget->setCurrentIndex(1); // tree view page
		ui->cbLocation->setToolTip(i18n("Pre-defined plot templates shipped with LabPlot"));

		// select first template if nothing selected
		if (!ui->tvBuiltinTemplates->currentIndex().isValid() && m_builtinModel && m_builtinModel->rowCount() > 0) {
			auto firstCollection = m_builtinModel->index(0, 0);
			if (m_builtinModel->hasChildren(firstCollection)) {
				auto firstTemplate = m_builtinModel->index(0, 0, firstCollection);
				ui->tvBuiltinTemplates->setCurrentIndex(firstTemplate);
			}
		}

		if (ui->tvBuiltinTemplates->currentIndex().isValid())
			treeViewTemplateChanged(ui->tvBuiltinTemplates->currentIndex(), QModelIndex());
	} else {
		// user templates or custom folder - show list view
		ui->stackedWidget->setCurrentIndex(0); // list view page

		TemplateListModel* model = mTemplateListModelDefault;
		if (row == LocationIndex::CustomFolder)
			model = mTemplateListModelCustom;

		ui->cbLocation->setToolTip(model->searchPath());
		ui->lvInstalledTemplates->setModel(model);

		// must be done every time the model changes
		connect(ui->lvInstalledTemplates->selectionModel(), &QItemSelectionModel::currentChanged, this, &PlotTemplateDialog::listViewTemplateChanged);
		ui->lvInstalledTemplates->setCurrentIndex(model->index(0, 0));

		if (!model->index(0, 0).isValid())
			showPreview();
	}
}

// ##########################################################################################################
//  Listmodel
// ##########################################################################################################
TemplateListModel::TemplateListModel(QObject* parent)
	: QAbstractListModel(parent) {
}

TemplateListModel::TemplateListModel(const QString& searchPath, QObject* parent)
	: QAbstractListModel(parent) {
	setSearchPath(searchPath);
}

void TemplateListModel::setSearchPath(const QString& searchPath) {
	beginResetModel();
	mSearchPath = searchPath;
	mFiles.clear();
	QStringList filter(QLatin1String("*") % PlotTemplateDialog::format);
	QDirIterator it(searchPath, filter, QDir::AllEntries | QDir::NoSymLinks | QDir::NoDotAndDotDot);
	while (it.hasNext()) {
		QFileInfo f(it.next());
		File file{f.absoluteFilePath(), f.baseName()};
		mFiles << file;
	}
	endResetModel();
}

int TemplateListModel::rowCount(const QModelIndex& parent) const {
	Q_UNUSED(parent);
	return mFiles.count();
}

QVariant TemplateListModel::data(const QModelIndex& index, int role) const {
	const int row = index.row();
	if (!index.isValid() || row > mFiles.count() || row < 0)
		return QVariant();

	switch (role) {
	case FilenameRole: // fall through
	case Qt::ItemDataRole::DisplayRole:
		return mFiles.at(row).fileName;
	case FilePathRole:
		return mFiles.at(row).path;
	}

	return QVariant();
}
