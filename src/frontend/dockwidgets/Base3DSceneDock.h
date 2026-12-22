/***************************************************************************
	File                 : Base3DSceneDock.h
	Project              : LabPlot
	Description          : widget for Base3DScene properties (container)
	--------------------------------------------------------------------
	SPDX-FileCopyrightText: 2026 Alexander Semke <alexander.semke@web.de>
	SPDX-License-Identifier: GPL-2.0-or-later
***************************************************************************/

#ifndef BASE3DSCENEDOCK_H
#define BASE3DSCENEDOCK_H

#include "BaseDock.h"
#include "backend/worksheet/plots/3d/Base3DScene.h"

#include "ui_base3dscenedock.h"

class Base3DSceneDock : public BaseDock {
	Q_OBJECT

public:
	explicit Base3DSceneDock(QWidget*);
	void setScenes(const QList<Base3DScene*>&);

private Q_SLOTS:
	void retranslateUi();

	// SLOTs for changes triggered in Base3DSceneDock
	void xRotationChanged(int);
	void yRotationChanged(int);
	void zoomLevelChanged(int);
	void themeChanged(int);
	void shadowQualityChanged(int);
	void orthoProjectionChanged(bool);

	// SLOTs for changes triggered in Base3DScene
	void sceneXRotationChanged(int);
	void sceneYRotationChanged(int);
	void sceneZoomChanged(int);
	void sceneThemeChanged(Base3DScene::Theme);
	void sceneShadowsQualityChanged(Base3DScene::ShadowQuality);
	void sceneOrthoProjectionChanged(bool);

private:
	Ui::Base3DSceneDock ui;
	QList<Base3DScene*> m_scenes;
	Base3DScene* m_scene{nullptr};

	void load();
	void loadConfig(KConfig&);
};

#endif // BASE3DSCENEDOCK_H
