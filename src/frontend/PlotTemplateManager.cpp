/*      
    File                 : PlotTemplateManager.cpp
    Project              : LabPlot
    Description          : manager for built-in plot templates
    --------------------------------------------------------------------
    SPDX-FileCopyrightText: 2026 Alexander Semke <alexander.semke@web.de>
    SPDX-License-Identifier: GPL-2.0-or-later
*/  

#include "frontend/PlotTemplateManager.h"
#include "backend/lib/macros.h"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>
#include <QXmlStreamReader>

PlotTemplateManager* PlotTemplateManager::m_instance{nullptr};

/*!
    \class PlotTemplateManager
    \brief Manager for built-in plot templates shipped with the application.

    \ingroup frontend
*/
PlotTemplateManager::PlotTemplateManager() {
#ifdef PLOT_TEMPLATES_PATH
    m_templatesDir = QStringLiteral(PLOT_TEMPLATES_PATH);
#else
    m_templatesDir = QStandardPaths::locate(QStandardPaths::AppDataLocation, QLatin1String("plot_templates"), QStandardPaths::LocateDirectory);
#endif
    loadCollections();
}

PlotTemplateManager::~PlotTemplateManager() = default;

PlotTemplateManager* PlotTemplateManager::instance() {
    if (!m_instance)
        m_instance = new PlotTemplateManager();
    return m_instance;
}

QStringList PlotTemplateManager::collectionNames() const {
    return m_collections.keys();
}

QString PlotTemplateManager::collectionDescription(const QString& name) const {
    return m_collections.value(name);
}

/*!
 * \brief Returns the list of template names for the collection \c collectionName.
 * If the name is empty, returns templates from all collections.
 */
QStringList PlotTemplateManager::templateNames(const QString& collectionName) {
    if (!collectionName.isEmpty()) {
        loadTemplates(collectionName);
        return m_templates.value(collectionName);
    }

    // empty collection name - load and return all templates
    for (const auto& name : m_collections.keys())
        loadTemplates(name);

    QStringList names;
    for (const auto& list : m_templates)
        names << list;
    return names;
}

/*!
 * \brief Loads the templates for the specified collection.
 */
void PlotTemplateManager::loadTemplates(const QString& collectionName) {
    if (m_templates.contains(collectionName))
        return; // already loaded

    QStringList names;
    const QString collectionPath = m_templatesDir + QLatin1Char('/') + collectionName;
    QDirIterator it(collectionPath, QStringList() << QLatin1String("*.labplot_template"), QDir::Files);

    while (it.hasNext()) {
        const QString& filePath = it.next();
        const QString& name = QFileInfo(filePath).baseName();
        names << name;
        m_paths[name] = filePath;

        // parse the template file to extract thumbnail and description
        QFile file(filePath);
        if (!file.open(QIODevice::ReadOnly))
            continue;

        QXmlStreamReader reader(&file);
        while (!reader.atEnd()) {
            reader.readNext();

            if (reader.isStartElement()) {
                if (reader.name() == QLatin1String("PlotTemplate")) {
                    // extract thumbnail
                    const QString thumbBase64 = reader.attributes().value(QLatin1String("thumbnail")).toString();
                    if (!thumbBase64.isEmpty()) {
                        QByteArray ba = QByteArray::fromBase64(thumbBase64.toLatin1());
                        QPixmap pixmap;
                        pixmap.loadFromData(ba);
                        m_thumbnails[name] = std::move(pixmap);
                    }
                } else if (reader.name() == QLatin1String("comment")) {
                    m_descriptions[name] = reader.readElementText();
                    break; // got what we need
                }
            }
        }
        file.close();
    }

    m_templates[collectionName] = std::move(names);
}

QPixmap PlotTemplateManager::thumbnail(const QString& name) const {
    return m_thumbnails.value(name);
}

QString PlotTemplateManager::description(const QString& name) const {
    return m_descriptions.value(name);
}

QString PlotTemplateManager::path(const QString& name) const {
    return m_paths.value(name);
}

/*!
 * \brief Loads the collection definitions from the JSON file.
 */
void PlotTemplateManager::loadCollections() {
    const QString fileName = m_templatesDir + QLatin1String("/PlotTemplateCollections.json");
    QFile file(fileName);

    if (!file.open(QIODevice::ReadOnly)) {
        QDEBUG("Couldn't open the plot template collections file " << fileName);
        return;
    }

    QJsonDocument document = QJsonDocument::fromJson(file.readAll());
    file.close();

    if (!document.isArray()) {
        QDEBUG("Invalid definition of " << fileName);
        return;
    }

    for (const QJsonValueRef col : document.array()) {
        const QJsonObject& collection = col.toObject();
        const QString& name = collection[QLatin1String("name")].toString();
        const QString& desc = collection[QLatin1String("description")].toString();
        m_collections[name] = desc;
    }
}
