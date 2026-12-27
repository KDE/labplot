/***************************************************************************
	File                 : Scatter3DScene.h
	Project              : LabPlot
	Description          : 3D Scatter Scene
	--------------------------------------------------------------------
	SPDX-FileCopyrightText: 2026 Alexander Semke <alexander.semke@web.de>
	SPDX-License-Identifier: GPL-2.0-or-later
***************************************************************************/

#ifndef SCATTER3DSCENE_H
#define SCATTER3DSCENE_H

#include "Base3DScene.h"
#include "backend/core/AbstractColumn.h"

class Scatter3DScenePrivate;

class Scatter3DScene : public Base3DScene {
	Q_OBJECT
public:
	Scatter3DScene(const QString& name, bool loading = false);
	~Scatter3DScene() override;

	void save(QXmlStreamWriter*) const override;
	bool load(XmlStreamReader*, bool preview) override;
	void finalizeLoad();
	void init(bool transform = true);
	void finalizeAdd() override;
	void retransform() override;

	POINTER_D_ACCESSOR_DECL(const AbstractColumn, xColumn, XColumn)
	POINTER_D_ACCESSOR_DECL(const AbstractColumn, yColumn, YColumn)
	POINTER_D_ACCESSOR_DECL(const AbstractColumn, zColumn, ZColumn)
	CLASS_D_ACCESSOR_DECL(QString, xColumnPath, XColumnPath)
	CLASS_D_ACCESSOR_DECL(QString, yColumnPath, YColumnPath)
	CLASS_D_ACCESSOR_DECL(QString, zColumnPath, ZColumnPath)
	typedef Scatter3DScenePrivate Private;
	void recalc();

	QMenu* createContextMenu() override;

public Q_SLOTS:
	void addPlot();

private:
	void handleChildAdded(const AbstractAspect*);
	void handleChildRemoved(const AbstractAspect*);

private Q_SLOTS:
	void xColumnAboutToBeRemoved(const AbstractAspect*);
	void yColumnAboutToBeRemoved(const AbstractAspect*);
	void zColumnAboutToBeRemoved(const AbstractAspect*);

protected:
	void handleResize(double horizontalRatio, double verticalRatio, bool pageResize = false) override;
	void restorePlotColors() override;

private:
	Q_DECLARE_PRIVATE(Scatter3DScene)

Q_SIGNALS:
	// General-Tab
	void xColumnChanged(const AbstractColumn*);
	void yColumnChanged(const AbstractColumn*);
	void zColumnChanged(const AbstractColumn*);
};

#endif // SCATTER3DSCENE_H
