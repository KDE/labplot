/***************************************************************************
	File                 : Surface3DPlot.h
	Project              : LabPlot
	Description          : 3D Surface Plot
	--------------------------------------------------------------------
	SPDX-FileCopyrightText: 2026 Alexander Semke <alexander.semke@web.de>
	SPDX-License-Identifier: GPL-2.0-or-later
***************************************************************************/

#ifndef SURFACE3DPLOT_H
#define SURFACE3DPLOT_H

#include "backend/worksheet/WorksheetElement.h"

class Surface3DPlotPrivate;
class AbstractColumn;
class Matrix;
class QSurface3DSeries;
class KConfig;

class Surface3DPlot : public WorksheetElement {
	Q_OBJECT
public:
	explicit Surface3DPlot(const QString& name);
	~Surface3DPlot() override;

	enum DrawMode {
		DrawWireframe = 1,
		DrawSurface = 2,
		DrawWireframeSurface = 3,
	};

	enum DataSource {
		DataSource_Spreadsheet = 0,
		DataSource_Matrix = 1,
		DataSource_Empty = 2,
	};

	enum ColorType {
		SingleColor,
		ColorMap,
	};

	BASIC_D_ACCESSOR_DECL(Surface3DPlot::DrawMode, drawMode, DrawMode)
	BASIC_D_ACCESSOR_DECL(Surface3DPlot::DataSource, dataSource, DataSource)
	BASIC_D_ACCESSOR_DECL(Surface3DPlot::ColorType, colorType, ColorType)
	BASIC_D_ACCESSOR_DECL(bool, flatShading, FlatShading)
	BASIC_D_ACCESSOR_DECL(bool, smooth, Smooth)
	BASIC_D_ACCESSOR_DECL(QColor, color, Color)
	BASIC_D_ACCESSOR_DECL(QString, colorMap, ColorMap)

	POINTER_D_ACCESSOR_DECL(const AbstractColumn, xColumn, XColumn)
	POINTER_D_ACCESSOR_DECL(const AbstractColumn, yColumn, YColumn)
	POINTER_D_ACCESSOR_DECL(const AbstractColumn, zColumn, ZColumn)

	QString xColumnPath() const;
	QString yColumnPath() const;
	QString zColumnPath() const;
	POINTER_D_ACCESSOR_DECL(const Matrix, matrix, Matrix)
	QString matrixPath() const;

	QSurface3DSeries* series() const;

	void save(QXmlStreamWriter*) const override;
	bool load(XmlStreamReader*, bool preview) override;

	void loadThemeConfig(const KConfig&) override;
	void saveThemeConfig(const KConfig&) override;

	void handleResize(double horizontalRatio, double verticalRatio, bool pageResize = false) override;
	void retransform() override;

	typedef Surface3DPlotPrivate Private;

Q_SIGNALS:
	void drawModeChanged(Surface3DPlot::DrawMode);
	void sourceTypeChanged(Surface3DPlot::DataSource);
	void colorTypeChanged(Surface3DPlot::ColorType);
	void flatShadingChanged(bool);
	void smoothChanged(bool);
	void colorChanged(QColor);
	void colorMapChanged(QString);
	void xColumnChanged(const AbstractColumn*);
	void yColumnChanged(const AbstractColumn*);
	void zColumnChanged(const AbstractColumn*);
	void matrixChanged(const Matrix*);

private:
	Q_DECLARE_PRIVATE(Surface3DPlot)
};

#endif // SURFACE3DPLOT_H
