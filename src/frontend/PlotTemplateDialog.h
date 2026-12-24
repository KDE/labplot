/*
	File                 : PlotTemplateDialog.h
	Project              : LabPlot
	Description          : dialog to load user-defined and built-in plot templates
	--------------------------------------------------------------------
	SPDX-FileCopyrightText: 2022 Martin Marmsoler <martin.marmsoler@gmail.com>
	SPDX-FileCopyrightText: 2022-2026 Alexander Semke <alexander.semke@web.de>
	SPDX-License-Identifier: GPL-2.0-or-later
*/

#ifndef PLOTTEMPLATEDIALOG_H
#define PLOTTEMPLATEDIALOG_H

#include <QAbstractListModel>
#include <QDialog>

class Worksheet;
class TemplateListModel;
class CartesianPlot;
class KUrlComboBox;
class KMessageWidget;
class PlotTemplateManager;
class QStandardItemModel;

namespace Ui {
class PlotTemplateDialog;
}

class PlotTemplateDialog : public QDialog {
	Q_OBJECT

public:
	explicit PlotTemplateDialog(QWidget* parent = nullptr);
	void updateErrorMessage(const QString&);
	~PlotTemplateDialog();

	QString templatePath() const;
	void showPreview();
	static const QString format;
	static QString defaultTemplateInstallPath();
	static CartesianPlot* loadTemplate(const QString& templatePath, QString* errorMessage = nullptr, QByteArray* thumbnailData = nullptr);
	CartesianPlot* generatePlot();

protected:
	bool eventFilter(QObject*, QEvent*) override;

private:
	void chooseTemplateSearchPath();
	void listViewTemplateChanged(const QModelIndex& current, const QModelIndex& previous);
	void treeViewTemplateChanged(const QModelIndex& current, const QModelIndex& previous);
	void changePreviewSource(int row);
	void customTemplatePathChanged(const QString&);
	void updateThumbnail();
	void loadBuiltinTemplates();

private:
	Ui::PlotTemplateDialog* ui;
	Worksheet* m_worksheet{nullptr};
	QWidget* m_worksheetView{nullptr};
	KUrlComboBox* m_cbCustomFolder;
	KMessageWidget* m_messageWidget{nullptr};
	TemplateListModel* mTemplateListModelDefault;
	TemplateListModel* mTemplateListModelCustom;
	QStandardItemModel* m_builtinModel{nullptr};
	PlotTemplateManager* m_builtinManager{nullptr};
	QByteArray m_thumbnailData;
	bool mLoading{false};
};

class TemplateListModel : public QAbstractListModel {
public:
	explicit TemplateListModel(QObject* parent = nullptr);
	explicit TemplateListModel(const QString& searchPath, QObject* parent = nullptr);
	void setSearchPath(const QString& searchPath);
	virtual QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
	virtual int rowCount(const QModelIndex& parent = QModelIndex()) const override;
	const QString& searchPath() {
		return mSearchPath;
	}

	enum Roles {
		FilenameRole = Qt::ItemDataRole::UserRole + 1,
		FilePathRole,
	};

	struct File {
		QString path; // path with file name and extension. Used to create plot
		QString fileName; // file name only without extension. Visible part in the view
	};

private:
	QVector<File> mFiles;
	QString mSearchPath;
};

#endif // PLOTTEMPLATEDIALOG_H
