/*
	File                 : Project.cpp
	Project              : LabPlot
	Description          : Represents a LabPlot project.
	--------------------------------------------------------------------
	SPDX-FileCopyrightText: 2021 Stefan Gerlach <stefan.gerlach@uni.kn>
	SPDX-FileCopyrightText: 2011-2026 Alexander Semke <alexander.semke@web.de>
	SPDX-FileCopyrightText: 2007-2008 Tilman Benkert <thzs@gmx.net>
	SPDX-FileCopyrightText: 2007 Knut Franke <knut.franke@gmx.de>

	SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "backend/core/Project.h"
#include "backend/core/Settings.h"
#include "backend/core/column/Column.h"
#include "backend/lib/UndoStack.h"
#include "backend/lib/XmlStreamReader.h"
#include "backend/lib/commandtemplates.h"
#include "backend/matrix/Matrix.h"
#include "backend/spreadsheet/Spreadsheet.h"
#ifndef SDK
#include "backend/statistics/HypothesisTest.h"
#endif
#include "backend/timeseriesanalysis/SeasonalDecomposition.h"
#include "backend/worksheet/InfoElement.h"
#include "backend/worksheet/Worksheet.h"
#include "backend/worksheet/plots/3d/Bar3DPlot.h"
#include "backend/worksheet/plots/3d/Base3DScene.h"
#include "backend/worksheet/plots/3d/Scatter3DPlot.h"
#include "backend/worksheet/plots/3d/Surface3DPlot.h"
#include "backend/worksheet/plots/cartesian/ErrorBar.h"
#include "backend/worksheet/plots/cartesian/Heatmap.h"
#include "backend/worksheet/plots/cartesian/Value.h"
#include "backend/worksheet/plots/cartesian/plots.h"
#ifdef HAVE_LIBORIGIN
#include "backend/datasources/projects/OriginProjectParser.h"
#endif

#ifndef SDK
#include "backend/datapicker/DatapickerCurve.h"
#include "backend/datasources/LiveDataSource.h"
#ifdef HAVE_MQTT
#include "backend/datasources/MQTTClient.h"
#endif
#endif

#include <KCompressionDevice>
#include <KConfig>
#include <KConfigGroup>
#include <KLocalizedString>
#include <KMessageBox>

#include <QBuffer>
#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QMenu>
#include <QMimeData>
#include <QThreadPool>

// required to parse Cantor and Jupyter files
#ifdef HAVE_CANTOR_LIBS
#include "backend/notebook/Notebook.h"
#include <KZip>
#include <QDomDocument>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#endif

namespace {
// xmlVersion of this labplot version
// the project version will be compared with this.
// if you make any incompatible changes to the xmlfile
// or the function in labplot, increase this number.
int buildXmlVersion = 22;
}

/**
 * \class Project
 * \ingroup core
 * \brief Represents a project.
 *
 * Project represents the root node of all objects created during the runtime of the program.
 * Manages also the undo stack.
 */

/**
 * \enum Project::MdiWindowVisibility
 * \brief MDI subwindow visibility setting
 */
/**
 * \var Project::folderOnly
 * \brief only show MDI windows corresponding to Parts in the current folder
 */
/**
 * \var Project::foldAndSubfolders
 * \brief show MDI windows corresponding to Parts in the current folder and its subfolders
 */
/**
 * \var Project::allMdiWindows
 * \brief show MDI windows for all Parts in the project simultaneously
 */

class ProjectPrivate {
public:
	explicit ProjectPrivate(Project* owner)
		: modificationTime(QDateTime::currentDateTime())
		, q(owner) {
		setVersion(QStringLiteral(LVERSION));
	}
	QString name() const {
		return q->name();
	}

	bool setVersion(const QString& v) const {
		versionString = v;
		auto l = v.split(QLatin1Char('.'));
		const int count = l.count();
		int major = 0;
		int minor = 0;
		int patch = 0;
		bool ok;

		if (count > 0) {
			major = l.at(0).toInt(&ok);
			if (!ok)
				return false;
		}

		if (count > 1) {
			minor = l.at(1).toInt(&ok);
			if (!ok)
				return false;
		}

		if (count > 2) {
			patch = l.at(2).toInt(&ok);
			if (!ok)
				return false;
		}

		m_versionNumber = QT_VERSION_CHECK(major, minor, patch);
		return true;
	}

	static QString version() {
		return versionString;
	}

	static int versionNumber() {
		return m_versionNumber;
	}

	static int xmlVersion() {
		return mXmlVersion;
	}

	Project::DockVisibility dockVisibility{Project::DockVisibility::folderOnly};
	bool aspectAddedSignalSuppressed{false};

	static int m_versionNumber;
	static int mXmlVersion;
	static QString versionString;

	bool saveData{true}; // Save column and matrix data in the file. If false, the data gets not stored in the saved file
	bool fileCompression{true};
	QDateTime modificationTime;
	Project* const q;
	QString fileName;
	QString author;
	QString dockWidgetState;
	bool saveDefaultDockWidgetState{false};
	QString defaultDockWidgetState;
	bool saveCalculations{true};
	UndoStack undo_stack;
};

int ProjectPrivate::m_versionNumber = 0;
QString ProjectPrivate::versionString = QString();
int ProjectPrivate::mXmlVersion = buildXmlVersion;

Project::Project()
	: Folder(i18n("Project"), AspectType::Project)
	, d_ptr(new ProjectPrivate(this)) {
#ifdef SDK
	qRegisterMetaType<const AbstractAspect*>("const AbstractAspect*");
	qRegisterMetaType<const AbstractColumn*>("const AbstractColumn*");
#endif
	Q_D(Project);

	QString user = qEnvironmentVariable("USER"); // !Windows
	if (user.isEmpty())
		user = qEnvironmentVariable("USERNAME"); // Windows
	d->author = std::move(user);

	// we don't have direct access to the members name and comment
	//->temporary disable the undo stack and call the setters
	setUndoAware(false);
	setIsLoading(true);

	const auto& group = Settings::group(QStringLiteral("Settings_General"));
	setSaveDefaultDockWidgetState(group.readEntry(QStringLiteral("SaveDefaultDockWidgetState"), saveDefaultDockWidgetState()));
	setSaveCalculations(group.readEntry(QStringLiteral("SaveCalculations"), saveCalculations()));
	setFileCompression(group.readEntry("Compressed", !group.readEntry("CompatibleSave", !fileCompression()))); // CompatibleSave was the old name
	setSaveData(group.readEntry("SaveData", saveData()));

	setUndoAware(true);
	setIsLoading(false);

	connect(this, &Project::aspectDescriptionChanged, this, &Project::descriptionChanged);
	connect(this, &Project::childAspectAdded, this, &Project::aspectAddedSlot);
}

Project::~Project() {
	Q_D(Project);
	Q_EMIT aboutToClose();
#ifndef SDK
	// if the project is being closed and the live data sources still continue reading the data,
	// the dependent objects (columns, etc.), which are already deleted maybe here,  are still being notified about the changes.
	//->stop reading the live data sources prior to deleting all objects.
	for (auto* lds : children<LiveDataSource>())
		lds->pauseReading();

#ifdef HAVE_MQTT
	for (auto* client : children<MQTTClient>())
		client->pauseReading();
#endif
#endif
	// if the project is being closed, in Worksheet the scene items are being removed and the selection in the view can change.
	// don't react on these changes since this can lead crashes (worksheet object is already in the destructor).
	//->notify all worksheets about the project being closed.
	for (auto* w : children<Worksheet>(ChildIndexFlag::Recursive))
		w->setIsClosing();

	d->undo_stack.clear();
	delete d;
}

QString Project::version() {
	return ProjectPrivate::version();
}

int Project::versionNumber() {
	return ProjectPrivate::versionNumber();
}

int Project::xmlVersion() {
	return ProjectPrivate::xmlVersion();
}

void Project::setXmlVersion(int version) {
	ProjectPrivate::mXmlVersion = version;
}

int Project::currentBuildXmlVersion() {
	return buildXmlVersion;
}

UndoStack* Project::undoStack() const {
	// Q_D(const Project);
	return &d_ptr->undo_stack;
}

QMenu* Project::createContextMenu() {
	QMenu* menu = AbstractAspect::createContextMenu(); // add default actions from Aspect
	Q_EMIT requestProjectContextMenu(menu); // add the actions from MainWin
	return menu;
}

QMenu* Project::createFolderContextMenu(const Folder* folder) {
	QMenu* menu = const_cast<Folder*>(folder)->AbstractAspect::createContextMenu();
	Q_EMIT requestFolderContextMenu(folder, menu);
	return menu;
}

void Project::setDockVisibility(DockVisibility visibility) {
	Q_D(Project);
	d->dockVisibility = visibility;
	Q_EMIT mdiWindowVisibilityChanged();
}

Project::DockVisibility Project::dockVisibility() const {
	Q_D(const Project);
	return d->dockVisibility;
}

CLASS_D_ACCESSOR_IMPL(Project, QString, fileName, FileName, fileName)
BASIC_D_READER_IMPL(Project, QString, author, author)
CLASS_D_ACCESSOR_IMPL(Project, QDateTime, modificationTime, ModificationTime, modificationTime)
CLASS_D_ACCESSOR_IMPL(Project, QString, dockWidgetState, DockWidgetState, dockWidgetState)
BASIC_D_READER_IMPL(Project, bool, saveDefaultDockWidgetState, saveDefaultDockWidgetState)
CLASS_D_ACCESSOR_IMPL(Project, QString, defaultDockWidgetState, DefaultDockWidgetState, defaultDockWidgetState)
BASIC_D_READER_IMPL(Project, bool, saveCalculations, saveCalculations)
BASIC_D_READER_IMPL(Project, bool, fileCompression, fileCompression)
BASIC_D_READER_IMPL(Project, bool, saveData, saveData)

STD_SETTER_CMD_IMPL_S(Project, SetAuthor, QString, author)
void Project::setAuthor(const QString& author) {
	Q_D(Project);
	if (author != d->author)
		exec(new ProjectSetAuthorCmd(d, author, ki18n("%1: set author")));
}

STD_SETTER_CMD_IMPL_S(Project, SetSaveDefaultDockWidgetState, bool, saveDefaultDockWidgetState)
void Project::setSaveDefaultDockWidgetState(bool save) {
	Q_D(Project);
	if (save != d->saveDefaultDockWidgetState)
		exec(new ProjectSetSaveDefaultDockWidgetStateCmd(d, save, ki18n("%1: save dock state changed")));
}

STD_SETTER_CMD_IMPL_S(Project, SetSaveCalculations, bool, saveCalculations)
void Project::setSaveCalculations(bool save) {
	Q_D(Project);
	if (save != d->saveCalculations)
		exec(new ProjectSetSaveCalculationsCmd(d, save, ki18n("%1: save calculation changed")));
}

void Project::setFileCompression(bool compression) {
	Q_D(Project);
	// No Undo command, because we don't have this on the stack since it could be changed easily unintentionally
	d->fileCompression = compression;
	setProjectChanged(true);
}

void Project::setSaveData(bool save) {
	Q_D(Project);
	// No Undo command, because we don't have this on the stack since it could be changed easily unintentionally
	d->saveData = save;
	setProjectChanged(true);
}

void Project::setChanged(bool value) {
	if (isLoading())
		return;

	AbstractAspect::setChanged(value);

	// when resetting the status of the project after load (changed = false), also recusively update all children
	if (!value) {
		const auto& children = this->children<AbstractAspect>(ChildIndexFlag::Recursive | ChildIndexFlag::IncludeHidden);
		for (auto* child : children)
			child->setChanged(false);
	}
}

void Project::setSuppressAspectAddedSignal(bool value) {
	Q_D(Project);
	d->aspectAddedSignalSuppressed = value;
}

bool Project::aspectAddedSignalSuppressed() const {
	Q_D(const Project);
	return d->aspectAddedSignalSuppressed;
}

/*!
 * \brief Project::updateDependencies
 * Notify that WorksheetElements are updated. This is required if the element
 * is not a child of another element, like a XYCurve for an InfoElement, ...
 * \param changedElements
 */
template<typename T>
void Project::updateDependencies(const QVector<const AbstractAspect*> changedAspects) {
	if (!changedAspects.isEmpty()) {
		// if a new aspect was added, check whether the aspect names match the missing
		// names in the other aspects and update the dependencies
		const auto& children = this->children<T>(ChildIndexFlag::Recursive);

		for (const auto* changedAspect : changedAspects) {
			const auto& changedAspectPath = changedAspect->path();
			for (auto* child : children)
				child->handleAspectUpdated(changedAspectPath, changedAspect);
		}
	}
}

/*!
 * \brief Project::descriptionChanged
 * This function is called, when an object changes its name. When a column changed its name and wasn't connected
 * before to the curve/column(formula), this is updated in this function.
 *
 * Example: curve needs "column1"
 * An Existing column is called "column2". This existing column will be renamed to "column1". Now the column shall be connected to the curve
 * \param aspect
 */
void Project::descriptionChanged(const AbstractAspect* aspect) {
	if (isLoading())
		return;

	updateDependencies<Column>({aspect}); // notify all columns
	updateDependencies<WorksheetElement>({aspect}); // notify all worksheetelements
	updateDependencies<Spreadsheet>({aspect}); // notify all spreadsheets. Linked spreadsheets

	setChanged();
}

/*!
 * \brief Project::aspectAddedSlot
 * When adding new columns, these should be connected to the corresponding curves
 * \param aspect
 */
void Project::aspectAddedSlot(const AbstractAspect* aspect) {
	if (isLoading())
		return;

	updateDependencies<Column>({aspect});
	updateDependencies<WorksheetElement>({aspect});
	updateDependencies<Spreadsheet>({aspect});

	if (const auto* spreadsheet = aspect->castTo<const Spreadsheet>()) {
		// if a new spreadsheet was added, check whether the spreadsheet name match the missing
		// name in a linked spreadsheet, etc. and update the dependencies
		connect(spreadsheet, &Spreadsheet::aboutToResize, [this]() {
			const auto& wes = children<WorksheetElement>(AbstractAspect::ChildIndexFlag::Recursive);
			for (auto* we : wes)
				we->setSuppressRetransform(true);
		});
		connect(spreadsheet, &Spreadsheet::resizeFinished, [this]() {
			const auto& wes = children<WorksheetElement>(AbstractAspect::ChildIndexFlag::Recursive);
			for (auto* we : wes)
				we->setSuppressRetransform(false);
		});

		// notify all worksheet elements about all new columns, so the plots, etc. can be updated again
		const auto& columns = spreadsheet->children<Column>();
		for (const auto* column : columns)
			updateDependencies<WorksheetElement>({column});
	}
}

void Project::navigateTo(const QString& path) {
	Q_EMIT requestNavigateTo(path);
}

/*!
 * returns \c true if the project file \fileName has a supported format and can be opened in LabPlot directly,
 * returns \c false otherwise.
 */
bool Project::isSupportedProject(const QString& fileName) {
	bool open = Project::isLabPlotProject(fileName);
#ifdef HAVE_LIBORIGIN
	if (!open)
		open = OriginProjectParser::isOriginProject(fileName);
#endif

#ifdef HAVE_CANTOR_LIBS
	if (!open) {
		QFileInfo fi(fileName);
		open = (fi.completeSuffix() == QLatin1String("cws")) || (fi.completeSuffix() == QLatin1String("ipynb"));
	}
#endif

#ifdef HAVE_SCRIPTING
	if (!open)
		open = fileName.endsWith(QLatin1String(".py"), Qt::CaseInsensitive);
#endif

	return open;
}

bool Project::isLabPlotProject(const QString& fileName) {
	return fileName.endsWith(QStringLiteral(".lml"), Qt::CaseInsensitive) || fileName.endsWith(QStringLiteral(".lml.gz"), Qt::CaseInsensitive)
		|| fileName.endsWith(QStringLiteral(".lml.bz2"), Qt::CaseInsensitive) || fileName.endsWith(QStringLiteral(".lml.xz"), Qt::CaseInsensitive);
}

QString Project::supportedExtensions() {
	static const QString extensions = QStringLiteral("*.lml *.lml.gz *.lml.bz2 *.lml.xz *.LML *.LML.GZ *.LML.BZ2 *.LML.XZ");
	return extensions;
}

QVector<quintptr> Project::droppedAspects(const QMimeData* mimeData) {
	auto data = mimeData->data(QLatin1String("labplot-dnd"));
	QDataStream stream(&data, QIODevice::ReadOnly);

	// read the project pointer first
	quintptr project = 0;
	stream >> project;

	// read the pointers of the dragged aspects
	QVector<quintptr> vec;
	stream >> vec;

	return vec;
}

// ##############################################################################
// ##################  Serialization/Deserialization  ###########################
// ##############################################################################

void Project::save(const QPixmap& thumbnail, QXmlStreamWriter* writer) {
	Q_D(Project);
	// set the version and the modification time to the current values
	d->setVersion(QStringLiteral(LVERSION));
	d->modificationTime = QDateTime::currentDateTime();

	writer->setAutoFormatting(true);
	writer->writeStartDocument();
	writer->writeDTD(QStringLiteral("<!DOCTYPE LabPlotXML>"));

	writer->writeStartElement(QStringLiteral("project"));
	writer->writeAttribute(QStringLiteral("version"), version());
	writer->writeAttribute(QStringLiteral("xmlVersion"), QString::number(buildXmlVersion));
	writer->writeAttribute(QStringLiteral("modificationTime"), modificationTime().toString(QStringLiteral("yyyy-dd-MM hh:mm:ss:zzz")));
	writer->writeAttribute(QStringLiteral("author"), author());
	writer->writeAttribute(QStringLiteral("saveCalculations"), QString::number(d->saveCalculations));
	writer->writeAttribute(QStringLiteral("compressed"), QString::number(d->fileCompression));
	writer->writeAttribute(QStringLiteral("saveData"), QString::number(d->saveData));

	// save the state of the content dock widgets
	writer->writeAttribute(QStringLiteral("dockWidgetState"), d->dockWidgetState);

	// save the state of the default dock widgets, if activated
	writer->writeAttribute(QStringLiteral("saveDefaultDockWidgetState"), QString::number(d->saveDefaultDockWidgetState));
	if (d->saveDefaultDockWidgetState)
		writer->writeAttribute(QStringLiteral("defaultDockWidgetState"), d->defaultDockWidgetState);

	QString image;
	if (!thumbnail.isNull()) {
		QByteArray bArray;
		QBuffer buffer(&bArray);
		buffer.open(QIODevice::WriteOnly);
		QPixmap scaledThumbnail = thumbnail.scaled(512, 512, Qt::KeepAspectRatio);
		scaledThumbnail.save(&buffer, "JPEG");
		image = QString::fromLatin1(bArray.toBase64().data());
	}

	writer->writeAttribute(QStringLiteral("thumbnail"), image);
	writeBasicAttributes(writer);
	writeCommentElement(writer);
	save(writer);
}

/**
 * \brief Save as XML
 */
void Project::save(QXmlStreamWriter* writer) const {
	// save all children
	const auto& children = this->children<AbstractAspect>(ChildIndexFlag::IncludeHidden);
	for (auto* child : children) {
		writer->writeStartElement(QStringLiteral("child_aspect"));
		child->save(writer);
		writer->writeEndElement();
	}

	// save the state of the views (visible, maximized/minimized/geometry)
	// and the state of the project explorer (expanded items, currently selected item)
	Q_EMIT requestSaveState(writer);

	writer->writeEndElement();
	writer->writeEndDocument();
	Q_EMIT saved();
}

bool Project::load(const QString& filename, bool preview) {
	setFileName(filename);
	DEBUG(Q_FUNC_INFO << ", LOADING file " << STDSTRING(filename))
	QIODevice* file;
	if (filename.endsWith(QLatin1String(".lml"), Qt::CaseInsensitive)) {
		DEBUG(Q_FUNC_INFO << ", filename ends with .lml")

		// check compression
		file = new QFile(filename);
		if (!file->open(QIODevice::ReadOnly)) {
			KMessageBox::error(nullptr, i18n("Sorry. Could not open file for reading."));
			delete file;
			return false;
		}
		QDataStream in(file);
		quint16 magic;
		in >> magic;
		file->close();
		delete file;

		if (!magic) {
			KMessageBox::error(nullptr, i18n("The project file is empty."), i18n("Error opening project"));
			return false;
		}
		QDEBUG(Q_FUNC_INFO << ", got magic: " << magic << Qt::hex << "0x" << magic)

		if (magic == 0xfd37) // XZ compressed data
			file = new KCompressionDevice(filename, KCompressionDevice::Xz);
		else // gzip or not compressed data
			file = new KCompressionDevice(filename, KCompressionDevice::GZip);
	} else { // opens filename using file ending
		// DEBUG(Q_FUNC_INFO << ", filename does not end with .lml. Guessing by extension")
		file = new KCompressionDevice(filename);
		DEBUG(Q_FUNC_INFO << ", found compression type " << ((KCompressionDevice*)file)->compressionType())
	}

	if (!file)
		file = new QFile(filename);

	if (!file->open(QIODevice::ReadOnly)) {
		KMessageBox::error(nullptr, i18n("Sorry. Could not open file for reading."));
		return false;
	}

	char c;
	bool rc = file->getChar(&c);
	if (!rc) {
		KMessageBox::error(nullptr, i18n("The project file is empty."), i18n("Error opening project"));
		file->close();
		delete file;
		return false;
	}
	file->seek(0);

	// parse XML
	XmlStreamReader reader(file);
	setIsLoading(true);
	ProjectPrivate::mXmlVersion =
		0; // set the version temporarily to 0, the actual project version will be read in the file, if available, and used in load() functions
	rc = this->load(&reader, preview);
	ProjectPrivate::mXmlVersion = buildXmlVersion; // set the version back to the current XML version
	setIsLoading(false);
	if (rc == false) {
		RESET_CURSOR;
		QString msg = reader.errorString();
		if (msg.isEmpty())
			msg = i18n("Unknown error when opening the project %1.", filename);
		KMessageBox::error(nullptr, msg, i18n("Error when opening the project"));
		file->close();
		delete file;
		return false;
	}

	if (reader.hasWarnings() && debugTraceEnabled()) {
		qWarning("The following problems occurred when loading the project file:");
		const QStringList& warnings = reader.warningStrings();
		for (const auto& str : warnings)
			WARN(qUtf8Printable(str))

		// TODO: show warnings in a kind of "log window" but not in message box
		//  		KMessageBox::error(this, msg, i18n("Project loading partly failed"));
	}

	if (reader.hasMissingCASWarnings()) {
		RESET_CURSOR;

		const QString& msg = i18n(
			"The project has content written with %1. "
			"Your installation of LabPlot lacks the support for it.\n\n "
			"You won't be able to see this part of the project. "
			"If you modify and save the project, the CAS content will be lost.\n\n"
			"Do you want to continue?",
			reader.missingCASWarning());
		auto status = KMessageBox::warningTwoActions(nullptr, msg, i18n("Missing Support for CAS"), KStandardGuiItem::cont(), KStandardGuiItem::cancel());
		if (status == KMessageBox::SecondaryAction) {
			file->close();
			delete file;
			return false;
		}
	}

	file->close();
	delete file;

	return true;
}

/**
 * \brief Load from XML
 */
bool Project::load(XmlStreamReader* reader, bool preview) {
	Q_D(Project);
	while (!(reader->isStartDocument() || reader->atEnd()))
		reader->readNext();

	bool stateAttributeFound = false;
	if (!(reader->atEnd())) {
		if (!reader->skipToNextTag())
			return false;

		if (reader->name() == QLatin1String("project")) {
			QString version = reader->attributes().value(QStringLiteral("version")).toString();
			if (version.isEmpty())
				reader->raiseWarning(i18n("Attribute 'version' is missing."));
			else
				d->setVersion(version);

			QString c = reader->attributes().value(QStringLiteral("xmlVersion")).toString();
			if (c.isEmpty())
				d->mXmlVersion = 0;
			else
				d->mXmlVersion = c.toInt();

			if (!readBasicAttributes(reader))
				return false;
			if (!readProjectAttributes(reader))
				return false;

			while (!reader->atEnd()) {
				reader->readNext();

				if (reader->isEndElement())
					break;

				if (reader->isStartElement()) {
					if (reader->name() == QLatin1String("comment")) {
						if (!readCommentElement(reader))
							return false;
					} else if (reader->name() == QLatin1String("child_aspect")) {
						if (!readChildAspectElement(reader, preview))
							return false;
					} else if (reader->name() == QLatin1String("state")) {
						// load the state of the views (visible, maximized/minimized/geometry)
						// and the state of the project explorer (expanded items, currently selected item).
						//"state" is read at the very end of XML, restore the pointers here so the current index
						// can be properly selected in ProjectExplorer after requestLoadState() is called.
						// Restore pointers and retransform elements before loading the state,
						// otherwise curves don't have column pointers assigned and therefore calculations
						// in the docks might be wrong
						stateAttributeFound = true;
						restorePointers(this);
						if (!preview)
							retransformElements(this);
						Q_EMIT requestLoadState(reader);
					} else {
						if (!preview)
							reader->raiseWarning(i18n("unknown element '%1'", reader->name().toString()));
						if (!reader->skipToEndElement())
							return false;
					}
				}
			}
		} else // no project element
			reader->raiseError(i18n("no project element found"));
	} else // no start document
		reader->raiseError(i18n("no valid XML document found"));

	if (!stateAttributeFound) {
		// No state attribute available, means no project explorer reacted on the signal
		restorePointers(this);
		if (!preview)
			retransformElements(this);
	}

	Q_EMIT loaded();

	return !reader->hasError();
}

#ifndef SDK
bool Project::loadNotebook(const QString& filename) {
	bool rc = false;
#ifdef HAVE_CANTOR_LIBS
	QString errorMessage;
	QFile file(filename);
	if (QFileInfo(filename).completeSuffix() == QLatin1String("cws")) {
		KZip archive(&file);
		rc = archive.open(QIODevice::ReadOnly);
		if (rc) {
			const auto* contentEntry = archive.directory()->entry(QLatin1String("content.xml"));
			if (contentEntry && contentEntry->isFile()) {
				const auto* contentFile = static_cast<const KArchiveFile*>(contentEntry);
				QByteArray data = contentFile->data();
				archive.close();

				// determine the name of the backend
				QDomDocument doc;
				doc.setContent(data);
				QString backendName = doc.documentElement().attribute(QLatin1String("backend"));

				if (!backendName.isEmpty()) {
					// create new notebook and load the data
					auto* notebook = new Notebook(backendName);
					notebook->setName(QFileInfo(filename).fileName());
					notebook->setComment(filename);

					rc = file.open(QIODevice::ReadOnly);
					if (rc) {
						QByteArray content = file.readAll();
						rc = notebook->init(&content);
						if (rc)
							addChild(notebook);
						else
							delete notebook;
					} else
						errorMessage = i18n("Failed to open the file '%1'.", filename);
				} else
					rc = false;
			} else
				rc = false;
		} else
			errorMessage = i18n("Failed to open the file '%1'.", filename);
	} else if (QFileInfo(filename).completeSuffix() == QLatin1String("ipynb")) {
		rc = file.open(QIODevice::ReadOnly);
		if (rc) {
			QByteArray content = file.readAll();
			QJsonParseError error;
			// TODO: use QJsonDocument& doc = QJsonDocument::fromJson(content, &error); if minimum Qt version is at least 5.10
			const QJsonDocument& jsonDoc = QJsonDocument::fromJson(content, &error);
			const QJsonObject& doc = jsonDoc.object();
			if (error.error == QJsonParseError::NoError) {
				// determine the backend name
				QString backendName;
				// TODO: use doc["metadata"]["kernelspec"], etc. if minimum Qt version is at least 5.10
				if ((doc[QLatin1String("metadata")] != QJsonValue::Undefined && doc[QLatin1String("metadata")].isObject())
					&& (doc[QLatin1String("metadata")].toObject()[QLatin1String("kernelspec")] != QJsonValue::Undefined
						&& doc[QLatin1String("metadata")].toObject()[QLatin1String("kernelspec")].isObject())) {
					QString kernel;
					if (doc[QLatin1String("metadata")].toObject()[QLatin1String("kernelspec")].toObject()[QLatin1String("name")] != QJsonValue::Undefined)
						kernel = doc[QLatin1String("metadata")].toObject()[QLatin1String("kernelspec")].toObject()[QLatin1String("name")].toString();

					if (!kernel.isEmpty()) {
						if (kernel.startsWith(QLatin1String("julia")))
							backendName = QLatin1String("julia");
						else if (kernel == QLatin1String("sagemath"))
							backendName = QLatin1String("sage");
						else if (kernel == QLatin1String("ir"))
							backendName = QLatin1String("r");
						else if (kernel == QLatin1String("python3") || kernel == QLatin1String("python2"))
							backendName = QLatin1String("python");
						else
							backendName = std::move(kernel);
					} else
						backendName = doc[QLatin1String("metadata")].toObject()[QLatin1String("kernelspec")].toObject()[QLatin1String("language")].toString();

					if (!backendName.isEmpty()) {
						// create new notebook and load the data
						auto* notebook = new Notebook(backendName);
						notebook->setName(QFileInfo(filename).fileName());
						notebook->setComment(filename);
						rc = notebook->init(&content);
						if (rc)
							addChild(notebook);
						else
							delete notebook;
					} else
						rc = false;
				} else
					rc = false;
			}
		} else {
			rc = false;
			errorMessage = i18n("Failed to open the file '%1'.", filename);
		}
	}

	if (!rc) {
		if (errorMessage.isEmpty())
			errorMessage = i18n("Failed to process the content of the file '%1'.", filename);

		RESET_CURSOR;
		KMessageBox::error(nullptr, errorMessage, i18n("Failed to open project"));
	}
#else
	Q_UNUSED(filename)
#endif

	return rc;
}
#endif

void Project::retransformElements(AbstractAspect* aspect) {
	bool hasChildren = aspect->childCount<AbstractAspect>();

	// recalculate all analysis curves if the results of the calculations were not saved in the project
	if (!aspect->project()->saveCalculations()) {
		for (auto* curve : aspect->children<XYAnalysisCurve>(ChildIndexFlag::Recursive))
			curve->recalculate();
	}

	// set "isLoading" to false for all worksheet elements
	for (auto* child : aspect->children<WorksheetElement>(ChildIndexFlag::Recursive | ChildIndexFlag::IncludeHidden))
		child->setIsLoading(false);

	// set "isLoading" to false for all columns
	for (auto& column : aspect->project()->children<Column>(ChildIndexFlag::Recursive))
		column->setIsLoading(false);

	// all data was read:
	// call retransform() to every element
	if (hasChildren && aspect->type() == AspectType::Worksheet) {
		const auto& elements = aspect->children<WorksheetElement>(ChildIndexFlag::Recursive | ChildIndexFlag::IncludeHidden);
		for (auto* e : elements)
			e->retransform();
	} else if (hasChildren && aspect->type() != AspectType::CartesianPlot) {
		for (const auto* w : aspect->children<Worksheet>(ChildIndexFlag::Recursive | ChildIndexFlag::IncludeHidden)) {
			// retransform all elements in the worksheet (labels, images, plots)
			// the plots will then recursive retransform the childs of them
			const auto& elements = w->children<WorksheetElement>(ChildIndexFlag::IncludeHidden);
			for (auto* e : elements)
				e->retransform();
		}
	} else {
		QVector<CartesianPlot*> plots;
		if (auto* plot = aspect->castTo<CartesianPlot>())
			plots << plot;
		else if (aspect->inherits<Plot>())
			plots << static_cast<CartesianPlot*>(aspect->parentAspect());

		if (!plots.isEmpty()) {
			for (auto* plot : plots)
				plot->retransform();
		} else {
			// worksheet element is being copied alone without its parent plot object
			// so the plot retransform is not called above. we need to call it for the aspect.
			if (auto* e = aspect->castTo<WorksheetElement>())
				e->retransform();
		}
	}

#ifndef SDK
	QVector<XYCurve*> curves;
	if (hasChildren)
		curves = aspect->children<XYCurve>(ChildIndexFlag::Recursive);
	// all data was read in live-data sources:
	// call CartesianPlot::dataChanged() to notify affected plots about the new data.
	// this needs to be done here since in LiveDataSource::finalizeImport() called above
	// where the data is read the column pointers are not restored yes in curves.
	QVector<CartesianPlot*> plots;
	for (auto* source : aspect->children<LiveDataSource>(ChildIndexFlag::Recursive)) {
		for (int n = 0; n < source->columnCount(); ++n) {
			Column* column = source->column(n);

			// determine the plots where the column is consumed
			for (const auto* curve : curves) {
				if (curve->xColumn() == column || curve->yColumn() == column) {
					auto* plot = static_cast<CartesianPlot*>(curve->parentAspect());
					if (plots.indexOf(plot) == -1) {
						plots << plot;
						plot->setSuppressRetransform(true);
					}
				}
			}

			column->setDataChanged();
		}
	}

	// loop over all affected plots and retransform them
	for (auto* plot : plots) {
		plot->setSuppressRetransform(false);
		plot->dataChanged(-1, -1);
	}
#endif
}

/*!
 * this function is used to restore the pointers to the columns in xy-curves etc.
 * from the stored column paths. This function is called after the project was loaded
 * and when an aspect is being pasted. In both cases we deserialized from XML and need
 * to restore the pointers.
 */
void Project::restorePointers(AbstractAspect* aspect) {
	DEBUG(Q_FUNC_INFO)
	// wait until all columns are decoded from base64-encoded data
	QThreadPool::globalInstance()->waitForDone();

	// when restoring pointers for an aspect having children, for example a Folder, we need to recursively traverse
	// all its children and restore the pointers for all of them. Analysis curves, for example XYFitCurve, can also
	// children (residuals column, note) but there is no need to check the children, the pointers need to be restored
	// for the analysis curve itself.
	bool hasChildren = (aspect->childCount<AbstractAspect>() > 0 && !aspect->inherits<XYAnalysisCurve>());

#ifndef SDK
	// LiveDataSource:
	// call finalizeLoad() to replace relative with absolute paths if required
	// and to create columns during the initial read
	for (auto* source : aspect->children<LiveDataSource>(ChildIndexFlag::Recursive)) {
		if (!source)
			continue;
		source->finalizeLoad();
	}
#endif

	// aspects in the project that can be used as sources/references:
	auto* project = aspect->project();
	const auto& columns = project->children<Column>(ChildIndexFlag::Recursive);
	const auto& histogramsAll = project->children<Histogram>(ChildIndexFlag::Recursive); // needed for fit curves only.
	const auto& curvesAll = project->children<XYCurve>(ChildIndexFlag::Recursive);
	const auto& matrices = aspect->project()->children<Matrix>(ChildIndexFlag::Recursive);

	// xy-curves
	//  cannot be removed by the column observer, because it does not react
	//  on curve changes
	QVector<XYCurve*> curves;
	if (hasChildren)
		curves = aspect->children<XYCurve>(ChildIndexFlag::Recursive);
	else if (auto* curve = aspect->castTo<XYCurve>()) {
		// the object doesn't have any children -> one single aspect is being pasted.
		// check whether the object being pasted is a XYCurve and add it to the
		// list of curves to be retransformed
		curves << curve;
	}

	for (auto* curve : std::as_const(curves)) {
		if (!curve)
			continue;
		curve->setSuppressRetransform(true);

		auto* analysisCurve = dynamic_cast<XYAnalysisCurve*>(curve);
		if (analysisCurve) {
			RESTORE_COLUMN_POINTER(analysisCurve, xDataColumn, XDataColumn);
			RESTORE_COLUMN_POINTER(analysisCurve, yDataColumn, YDataColumn);
			RESTORE_COLUMN_POINTER(analysisCurve, y2DataColumn, Y2DataColumn);
			auto* fitCurve = dynamic_cast<XYFitCurve*>(curve);
			if (fitCurve) {
				RESTORE_COLUMN_POINTER(fitCurve, xErrorColumn, XErrorColumn);
				RESTORE_COLUMN_POINTER(fitCurve, yErrorColumn, YErrorColumn);
				RESTORE_POINTER(fitCurve, dataSourceHistogram, DataSourceHistogram, Histogram, histogramsAll);
			}
		} else {
			RESTORE_COLUMN_POINTER(curve, xColumn, XColumn);
			RESTORE_COLUMN_POINTER(curve, yColumn, YColumn);
			RESTORE_COLUMN_POINTER(curve->value(), column, Column);
			RESTORE_COLUMN_POINTER(curve->errorBar(), xPlusColumn, XPlusColumn);
			RESTORE_COLUMN_POINTER(curve->errorBar(), xMinusColumn, XMinusColumn);
			RESTORE_COLUMN_POINTER(curve->errorBar(), yPlusColumn, YPlusColumn);
			RESTORE_COLUMN_POINTER(curve->errorBar(), yMinusColumn, YMinusColumn);
		}

		if (analysisCurve)
			RESTORE_POINTER(analysisCurve, dataSourceCurve, DataSourceCurve, XYCurve, curvesAll);

		curve->setSuppressRetransform(false);
	}

	// assign to all markers the curves they need
	QVector<InfoElement*> elements;
	if (auto* infoElement = aspect->castTo<InfoElement>()) // check for the type first. InfoElement has children, but they are not relevant here
		elements << infoElement;
	else if (hasChildren)
		elements = aspect->children<InfoElement>(ChildIndexFlag::Recursive);

	for (auto* element : elements)
		element->assignCurve(curves);

	QVector<XYFunctionCurve*> functionCurves;
	if (auto* curve = aspect->castTo<XYFunctionCurve>()) // check for the type first. InfoElement has children, but they are not relevant here
		functionCurves << curve;
	else if (hasChildren)
		functionCurves = aspect->children<XYFunctionCurve>(ChildIndexFlag::Recursive);

	for (auto* functionCurve : functionCurves) {
		for (const auto* curve : std::as_const(curves))
			functionCurve->setFunctionVariableCurve(curve);
	}

	// axes
	const auto heatmapsAll = project->children<Heatmap>(ChildIndexFlag::Recursive);
	QVector<Axis*> axes;
	if (hasChildren)
		axes = aspect->children<Axis>(ChildIndexFlag::Recursive);
	else if (auto* axis = aspect->castTo<Axis>())
		axes << axis;

	for (auto* axis : axes) {
		if (!axis)
			continue;
		RESTORE_COLUMN_POINTER(axis, majorTicksColumn, MajorTicksColumn);
		RESTORE_COLUMN_POINTER(axis, minorTicksColumn, MinorTicksColumn);
		RESTORE_COLUMN_POINTER(axis, labelsTextColumn, LabelsTextColumn);
		RESTORE_POINTER(axis, heatmap, Heatmap, Heatmap, heatmapsAll);
	}

	// histograms
	QVector<Histogram*> hists;
	if (hasChildren)
		hists = aspect->children<Histogram>(ChildIndexFlag::Recursive);
	else if (auto* histogram = aspect->castTo<Histogram>())
		hists << histogram;

	for (auto* hist : hists) {
		if (!hist)
			continue;
		RESTORE_COLUMN_POINTER(hist, dataColumn, DataColumn);
		auto* value = hist->value();
		RESTORE_COLUMN_POINTER(value, column, Column);
		RESTORE_COLUMN_POINTER(hist->errorBar(), yPlusColumn, YPlusColumn);
		RESTORE_COLUMN_POINTER(hist->errorBar(), yMinusColumn, YMinusColumn);
	}

	// Heatmap
	QVector<Heatmap*> heatmaps;
	if (hasChildren)
		heatmaps = aspect->children<Heatmap>(ChildIndexFlag::Recursive);
	else if (aspect->type() == AspectType::Heatmap)
		heatmaps << static_cast<Heatmap*>(aspect);

	for (auto* heatmap : heatmaps) {
		if (!heatmap)
			continue;
		RESTORE_COLUMN_POINTER(heatmap, xColumn, XColumn);
		RESTORE_COLUMN_POINTER(heatmap, yColumn, YColumn);
		RESTORE_MATRIX_POINTER(heatmap, matrix, Matrix);
	}

	// QQ-plots
	QVector<QQPlot*> qqPlots;
	if (hasChildren)
		qqPlots = aspect->children<QQPlot>(ChildIndexFlag::Recursive);
	else if (auto* qqPlot = aspect->castTo<QQPlot>())
		qqPlots << qqPlot;

	for (auto* plot : qqPlots) {
		if (!plot)
			continue;
		RESTORE_COLUMN_POINTER(plot, dataColumn, DataColumn);
	}

	// KDE-plots
	QVector<KDEPlot*> kdePlots;
	if (hasChildren)
		kdePlots = aspect->children<KDEPlot>(ChildIndexFlag::Recursive);
	else if (auto* kdePlot = aspect->castTo<KDEPlot>())
		kdePlots << kdePlot;

	for (auto* plot : kdePlots) {
		if (!plot)
			continue;
		RESTORE_COLUMN_POINTER(plot, dataColumn, DataColumn);
	}

	// box plots
	QVector<BoxPlot*> boxPlots;
	if (hasChildren)
		boxPlots = aspect->children<BoxPlot>(ChildIndexFlag::Recursive);
	else if (auto* boxPlot = aspect->castTo<BoxPlot>())
		boxPlots << boxPlot;

	for (auto* boxPlot : boxPlots) {
		if (!boxPlot)
			continue;

		// initialize the array for the column pointers
		const auto& paths = boxPlot->dataColumnPaths();
		int count = paths.count();
		QVector<const AbstractColumn*> dataColumns;
		dataColumns.resize(count);

		// restore the pointers
		for (int i = 0; i < count; ++i) {
			dataColumns[i] = nullptr;
			const auto& path = paths.at(i);
			for (auto* column : columns) {
				if (!column)
					continue;
				if (column->path() == path) {
					dataColumns[i] = column;
					break;
				}
			}
		}

		boxPlot->setDataColumns(std::move(dataColumns));
	}

	// bar plots
	QVector<BarPlot*> barPlots;
	if (hasChildren)
		barPlots = aspect->children<BarPlot>(ChildIndexFlag::Recursive);
	else if (auto* barPlot = aspect->castTo<BarPlot>())
		barPlots << barPlot;

	for (auto* barPlot : barPlots) {
		if (!barPlot)
			continue;

		// initialize the array for the column pointers
		const auto& paths = barPlot->dataColumnPaths();
		int count = paths.count();
		QVector<const AbstractColumn*> dataColumns;
		dataColumns.resize(count);

		// restore the pointers
		for (int i = 0; i < count; ++i) {
			// data columns
			dataColumns[i] = nullptr;
			const auto& path = paths.at(i);
			for (auto* column : columns) {
				if (!column)
					continue;
				if (column->path() == path) {
					dataColumns[i] = column;
					break;
				}
			}

			// error bars
			if (auto* errorBar = barPlot->errorBarAt(i)) {
				RESTORE_COLUMN_POINTER(errorBar, yPlusColumn, YPlusColumn);
				RESTORE_COLUMN_POINTER(errorBar, yMinusColumn, YMinusColumn);
			} else {
				DEBUG(Q_FUNC_INFO << ", WARNING error bar " << i << " is missing")
			}
		}

		barPlot->setDataColumns(dataColumns);

		RESTORE_COLUMN_POINTER(barPlot, xColumn, XColumn);
	}

	// lollipop plots
	QVector<LollipopPlot*> lollipopPlots;
	if (hasChildren)
		lollipopPlots = aspect->children<LollipopPlot>(ChildIndexFlag::Recursive);
	else if (auto* lollipopPlot = aspect->castTo<LollipopPlot>())
		lollipopPlots << lollipopPlot;

	for (auto* lollipopPlot : lollipopPlots) {
		if (!lollipopPlot)
			continue;

		// initialize the array for the column pointers
		const auto& paths = lollipopPlot->dataColumnPaths();
		int count = paths.count();
		QVector<const AbstractColumn*> dataColumns;
		dataColumns.resize(count);

		// restore the pointers
		for (int i = 0; i < count; ++i) {
			dataColumns[i] = nullptr;
			const auto& path = paths.at(i);
			for (Column* column : columns) {
				if (!column)
					continue;
				if (column->path() == path) {
					dataColumns[i] = column;
					break;
				}
			}
		}

		lollipopPlot->setDataColumns(std::move(dataColumns));

		RESTORE_COLUMN_POINTER(lollipopPlot, xColumn, XColumn);
	}

	// process behavior charts/plots
	QVector<ProcessBehaviorChart*> pbPlots;
	if (hasChildren)
		pbPlots = aspect->children<ProcessBehaviorChart>(ChildIndexFlag::Recursive);
	else if (auto* pbPlot = aspect->castTo<ProcessBehaviorChart>())
		pbPlots << pbPlot;

	for (auto* plot : pbPlots) {
		if (!plot)
			continue;
		RESTORE_COLUMN_POINTER(plot, dataColumn, DataColumn);
		RESTORE_COLUMN_POINTER(plot, data2Column, Data2Column);
	}

	// run charts/plots
	QVector<RunChart*> runPlots;
	if (hasChildren)
		runPlots = aspect->children<RunChart>(ChildIndexFlag::Recursive);
	else if (auto* runPlot = aspect->castTo<RunChart>())
		runPlots << runPlot;

	for (auto* plot : runPlots) {
		if (!plot)
			continue;
		RESTORE_COLUMN_POINTER(plot, dataColumn, DataColumn);
	}

	// Pareto charts/plots
	QVector<ParetoChart*> paretoPlots;
	if (hasChildren)
		paretoPlots = aspect->children<ParetoChart>(ChildIndexFlag::Recursive);
	else if (auto* paretoPlot = aspect->castTo<ParetoChart>())
		paretoPlots << paretoPlot;

	for (auto* plot : paretoPlots) {
		if (!plot)
			continue;
		RESTORE_COLUMN_POINTER(plot, dataColumn, DataColumn);
	}

	// 3D plots - restore column pointers
	// Scatter3DPlot
	QVector<Scatter3DPlot*> scatter3DPlots;
	if (hasChildren)
		scatter3DPlots = aspect->children<Scatter3DPlot>(ChildIndexFlag::Recursive);
	else if (auto* plot = aspect->castTo<Scatter3DPlot>())
		scatter3DPlots << plot;

	for (auto* plot : scatter3DPlots) {
		if (!plot)
			continue;

		const QString& xPath = plot->xColumnPath();
		if (!xPath.isEmpty()) {
			for (auto* column : columns) {
				if (column && column->path() == xPath) {
					plot->setXColumn(column);
					break;
				}
			}
		}

		const QString& yPath = plot->yColumnPath();
		if (!yPath.isEmpty()) {
			for (auto* column : columns) {
				if (column && column->path() == yPath) {
					plot->setYColumn(column);
					break;
				}
			}
		}

		const QString& zPath = plot->zColumnPath();
		if (!zPath.isEmpty()) {
			for (auto* column : columns) {
				if (column && column->path() == zPath) {
					plot->setZColumn(column);
					break;
				}
			}
		}
	}

	// Surface3DPlot
	QVector<Surface3DPlot*> surface3DPlots;
	if (hasChildren)
		surface3DPlots = aspect->children<Surface3DPlot>(ChildIndexFlag::Recursive);
	else if (auto* plot = aspect->castTo<Surface3DPlot>())
		surface3DPlots << plot;

	for (auto* plot : surface3DPlots) {
		if (!plot)
			continue;

		const QString& xPath = plot->xColumnPath();
		if (!xPath.isEmpty()) {
			for (auto* column : columns) {
				if (column && column->path() == xPath) {
					plot->setXColumn(column);
					break;
				}
			}
		}

		const QString& yPath = plot->yColumnPath();
		if (!yPath.isEmpty()) {
			for (auto* column : columns) {
				if (column && column->path() == yPath) {
					plot->setYColumn(column);
					break;
				}
			}
		}

		const QString& zPath = plot->zColumnPath();
		if (!zPath.isEmpty()) {
			for (auto* column : columns) {
				if (column && column->path() == zPath) {
					plot->setZColumn(column);
					break;
				}
			}
		}

		// Restore matrix pointer
		const QString& matrixPath = plot->matrixPath();
		if (!matrixPath.isEmpty()) {
			for (auto* matrix : matrices) {
				if (matrix && matrix->path() == matrixPath) {
					plot->setMatrix(matrix);
					break;
				}
			}
		}
	}

	// Bar3DPlot
	QVector<Bar3DPlot*> bar3DPlots;
	if (hasChildren)
		bar3DPlots = aspect->children<Bar3DPlot>(ChildIndexFlag::Recursive);
	else if (auto* barPlot = aspect->castTo<Bar3DPlot>())
		bar3DPlots << barPlot;

	for (auto* barPlot : bar3DPlots) {
		if (!barPlot)
			continue;

		const auto& paths = barPlot->dataColumnPaths();
		int count = paths.count();
		QVector<const AbstractColumn*> dataColumns;
		dataColumns.resize(count);

		for (int i = 0; i < count; ++i) {
			dataColumns[i] = nullptr;
			const auto& path = paths.at(i);
			for (auto* column : columns) {
				if (!column)
					continue;
				if (column->path() == path) {
					dataColumns[i] = column;
					break;
				}
			}
		}

		barPlot->setDataColumns(std::move(dataColumns));
	}

	// spreadsheet
	QVector<Spreadsheet*> spreadsheets;
	if (hasChildren)
		spreadsheets = aspect->children<Spreadsheet>(ChildIndexFlag::Recursive);
	for (auto* linkingSpreadsheet : spreadsheets) {
		if (linkingSpreadsheet->linkedSpreadsheetPath().isEmpty())
			continue;
		for (const auto* toLinkedSpreadsheet : spreadsheets) {
			if (linkingSpreadsheet->linkedSpreadsheetPath() == toLinkedSpreadsheet->path())
				linkingSpreadsheet->setLinkedSpreadsheet(toLinkedSpreadsheet, true);
		}
	}

#ifndef SDK
	// hypothesis tests
	QVector<HypothesisTest*> tests;
	if (hasChildren)
		tests = aspect->children<HypothesisTest>(ChildIndexFlag::Recursive);
	else if (auto* hypTest = aspect->castTo<HypothesisTest>())
		tests << hypTest;

	for (auto* test : tests) {
		if (!test)
			continue;

		// initialize the array for the column pointers
		const auto& paths = test->dataColumnPaths();
		int count = paths.count();
		QVector<const AbstractColumn*> dataColumns;
		dataColumns.resize(count);

		// restore the pointers
		for (int i = 0; i < count; ++i) {
			dataColumns[i] = nullptr;
			const auto& path = paths.at(i);
			for (auto* column : columns) {
				if (!column)
					continue;
				if (column->path() == path) {
					dataColumns[i] = column;
					break;
				}
			}
		}

		test->setDataColumns(std::move(dataColumns));
	}
#endif

	// seasonal decompositions
	QVector<SeasonalDecomposition*> decompositions;
	if (hasChildren)
		decompositions = aspect->children<SeasonalDecomposition>(ChildIndexFlag::Recursive);
	else if (aspect->type() == AspectType::SeasonalDecomposition)
		decompositions << static_cast<SeasonalDecomposition*>(aspect);

	for (auto* decomposition : decompositions) {
		if (!decomposition)
			continue;
		RESTORE_COLUMN_POINTER(decomposition, xColumn, XColumn);
		RESTORE_COLUMN_POINTER(decomposition, yColumn, YColumn);
	}

	// if a column was calculated via a formula, restore the pointers to the variable columns defining the formula
	for (auto* col : columns) {
		for (Column* c : columns)
			col->setFormulaVariableColumn(c);
		col->finalizeLoad();
	}

	if (hasChildren && Project::xmlVersion() < 9) {
		const auto& plots = aspect->children<CartesianPlot>(ChildIndexFlag::Recursive);
		for (const auto* plot : plots) {
			const auto& childAxes = plot->children<Axis>(ChildIndexFlag::Recursive);
			for (auto* axis : childAxes) {
				const auto cSystem = plot->coordinateSystem(axis->coordinateSystemIndex());
				RangeT::Scale scale{RangeT::Scale::Linear};
				switch (axis->orientation()) {
				case Axis::Orientation::Horizontal:
					scale = plot->range(Dimension::X, cSystem->index(Dimension::X)).scale();
					break;
				case Axis::Orientation::Vertical:
					scale = plot->range(Dimension::Y, cSystem->index(Dimension::Y)).scale();
					break;
				case Axis::Orientation::Both:
					continue;
				}
				if (axis->scale() == scale) {
					axis->setUndoAware(false);
					axis->setRangeScale(true);
					axis->setUndoAware(true);
				}
			}
		}
	}
}

bool Project::readProjectAttributes(XmlStreamReader* reader) {
	Q_D(Project);
	const auto& attribs = reader->attributes();
	auto str = attribs.value(QStringLiteral("modificationTime")).toString();
	auto modificationTime = QDateTime::fromString(str, QStringLiteral("yyyy-dd-MM hh:mm:ss:zzz"));
	if (str.isEmpty() || !modificationTime.isValid()) {
		reader->raiseWarning(i18n("Invalid project modification time. Using current time."));
		d->modificationTime = QDateTime::currentDateTime();
	} else
		d->modificationTime = std::move(modificationTime);

	d->author = attribs.value(QStringLiteral("author")).toString();

	// state of the content dock widgets
	d->dockWidgetState = attribs.value(QStringLiteral("dockWidgetState")).toString();

	// state of the default dock widgets
	str = attribs.value(QStringLiteral("saveDefaultDockWidgetState")).toString();
	if (!str.isEmpty()) {
		d->saveDefaultDockWidgetState = str.toInt();

		if (d->saveDefaultDockWidgetState)
			d->defaultDockWidgetState = attribs.value(QStringLiteral("defaultDockWidgetState")).toString();
	}

	READ_INT_VALUE("compressed", fileCompression, bool);
	READ_INT_VALUE("saveData", saveData, bool);
	READ_INT_VALUE("saveCalculations", saveCalculations, bool);

	return true;
}

/*!
 * This static member variable will hold a pointer to the current project.
 * It starts out as nullptr but is updated in various places in MainWin.
 */
Project* Project::currentProject = nullptr;

/*!
 * This free function will return a pointer to the current project.
 * It was created for our scripting runtimes which need access to the current project.
 * So, our scripting runtimes can do something like:
 * 		project = project()
 * Having a singular function is less error prone than our former approach of manually
 * injecting the project variable into the scripting runtime.
 */
Project* project() {
	return Project::currentProject;
}
