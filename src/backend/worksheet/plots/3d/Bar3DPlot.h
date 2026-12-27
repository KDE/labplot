/***************************************************************************
	File                 : Bar3DPlot.h
	Project              : LabPlot
	Description          : 3D Bar Plot
	--------------------------------------------------------------------
	SPDX-FileCopyrightText: 2026 Alexander Semke <alexander.semke@web.de>
	SPDX-License-Identifier: GPL-2.0-or-later
***************************************************************************/

#ifndef BAR3DPLOT_H
#define BAR3DPLOT_H

#include "backend/worksheet/WorksheetElement.h"

class Bar3DPlotPrivate;
class AbstractColumn;
class QBar3DSeries;
class KConfig;

class Bar3DPlot : public WorksheetElement {
	Q_OBJECT
public:
	explicit Bar3DPlot(const QString& name);
	~Bar3DPlot() override;

	QVector<const AbstractColumn*> dataColumns() const;
	QVector<QString> dataColumnPaths() const;
	void setDataColumns(const QVector<const AbstractColumn*>&);

	QVector<QColor> colors() const;
	void setColors(const QVector<QColor>&);

	QVector<QBar3DSeries*> seriesList() const;
	void clearSeriesList();
	void addSeries(QBar3DSeries*);

	void save(QXmlStreamWriter*) const override;
	bool load(XmlStreamReader*, bool preview) override;

	void loadThemeConfig(const KConfig&) override;
	void saveThemeConfig(const KConfig&) override;

	void handleResize(double horizontalRatio, double verticalRatio, bool pageResize = false) override;
	void retransform() override;

	typedef Bar3DPlotPrivate Private;

Q_SIGNALS:
	void colorsChanged(const QVector<QColor>&);
	void dataColumnsChanged(const QVector<const AbstractColumn*>&);

private:
	Q_DECLARE_PRIVATE(Bar3DPlot)
};

#endif // BAR3DPLOT_H
