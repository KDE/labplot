/*
    File                 : PlotTemplateManager.h
    Project              : LabPlot
    Description          : manager for built-in plot templates
    --------------------------------------------------------------------
    SPDX-FileCopyrightText: 2026 Alexander Semke <alexander.semke@web.de>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#ifndef PLOTTEMPLATEMANAGER_H
#define PLOTTEMPLATEMANAGER_H

#include <QMap>
#include <QPixmap>

class PlotTemplateManager {
public:
    static PlotTemplateManager* instance();

    QStringList collectionNames() const;
    QString collectionDescription(const QString& collectionName) const;
    QStringList templateNames(const QString& collectionName);
    QPixmap thumbnail(const QString& templateName) const;
    QString description(const QString& templateName) const;
    QString path(const QString& templateName) const;

private:
    PlotTemplateManager();
    ~PlotTemplateManager();

    void loadCollections();
    void loadTemplates(const QString& collectionName);

    static PlotTemplateManager* m_instance;

    QString m_templatesDir;
    QMap<QString, QString> m_collections; // key = collection name, value = description
    QMap<QString, QStringList> m_templates; // key = collection name, value = list of template names
    QMap<QString, QString> m_descriptions; // key = template name, value = description
    QMap<QString, QPixmap> m_thumbnails; // key = template name, value = thumbnail pixmap
    QMap<QString, QString> m_paths; // key = template name, value = file path
};

#endif // PLOTTEMPLATEMANAGER_H
