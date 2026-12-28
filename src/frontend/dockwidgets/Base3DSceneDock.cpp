/***************************************************************************
	File                 : Base3DSceneDock.cpp
	Project              : LabPlot
	Description          : widget for Base3DScene properties
	--------------------------------------------------------------------
	SPDX-FileCopyrightText: 2026 Alexander Semke <alexander.semke@web.de>
	SPDX-License-Identifier: GPL-2.0-or-later
***************************************************************************/

#include "Base3DSceneDock.h"

#include <KLocalizedString>

Base3DSceneDock::Base3DSceneDock(QWidget* parent)
	: BaseDock(parent) {
	ui.setupUi(this);
	setBaseWidgets(ui.leName, ui.teComment);
	setVisibilityWidgets(ui.chkVisible);
	this->retranslateUi();

	// SIGNALs/SLOTs - Scene properties
	connect(ui.slXRot, &QSlider::valueChanged, this, &Base3DSceneDock::xRotationChanged);
	connect(ui.sbXRot, QOverload<int>::of(&QSpinBox::valueChanged), this, &Base3DSceneDock::xRotationChanged);
	connect(ui.slYRot, &QSlider::valueChanged, this, &Base3DSceneDock::yRotationChanged);
	connect(ui.sbYRot, QOverload<int>::of(&QSpinBox::valueChanged), this, &Base3DSceneDock::yRotationChanged);
	connect(ui.slZoom, &QSlider::valueChanged, this, &Base3DSceneDock::zoomLevelChanged);
	connect(ui.sbZoom, QOverload<int>::of(&QSpinBox::valueChanged), this, &Base3DSceneDock::zoomLevelChanged);
	connect(ui.cbTheme, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &Base3DSceneDock::themeChanged);
	connect(ui.cbShadowQuality, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &Base3DSceneDock::shadowQualityChanged);
	connect(ui.cbProjection, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &Base3DSceneDock::projectionChanged);

	// Keep slider and spinbox synchronized
	connect(ui.slXRot, &QSlider::valueChanged, ui.sbXRot, &QSpinBox::setValue);
	connect(ui.sbXRot, QOverload<int>::of(&QSpinBox::valueChanged), ui.slXRot, &QSlider::setValue);
	connect(ui.slYRot, &QSlider::valueChanged, ui.sbYRot, &QSpinBox::setValue);
	connect(ui.sbYRot, QOverload<int>::of(&QSpinBox::valueChanged), ui.slYRot, &QSlider::setValue);
	connect(ui.slZoom, &QSlider::valueChanged, ui.sbZoom, &QSpinBox::setValue);
	connect(ui.sbZoom, QOverload<int>::of(&QSpinBox::valueChanged), ui.slZoom, &QSlider::setValue);
}

void Base3DSceneDock::setScenes(const QList<Base3DScene*>& scenes) {
	CONDITIONAL_LOCK_RETURN;
	m_scenes = scenes;
	m_scene = m_scenes.first();
	setAspects(scenes);

	// Show properties of the first scene
	ui.chkVisible->setChecked(m_scene->isVisible());
	ui.slXRot->setValue(m_scene->xRotation());
	ui.sbXRot->setValue(m_scene->xRotation());
	ui.slYRot->setValue(m_scene->yRotation());
	ui.sbYRot->setValue(m_scene->yRotation());
	ui.slZoom->setValue(m_scene->zoomLevel());
	ui.sbZoom->setValue(m_scene->zoomLevel());
	ui.cbTheme->setCurrentIndex(static_cast<int>(m_scene->theme()));
	ui.cbShadowQuality->setCurrentIndex(static_cast<int>(m_scene->shadowQuality()));
	ui.cbProjection->setCurrentIndex(m_scene->orthoProjection() ? 1 : 0);

	// SIGNALs/SLOTs - connect to scene changes
	for (auto* scene : m_scenes) {
		connect(scene, &Base3DScene::xRotationChanged, this, &Base3DSceneDock::sceneXRotationChanged);
		connect(scene, &Base3DScene::yRotationChanged, this, &Base3DSceneDock::sceneYRotationChanged);
		connect(scene, &Base3DScene::zoomLevelChanged, this, &Base3DSceneDock::sceneZoomChanged);
		connect(scene, &Base3DScene::themeChanged, this, &Base3DSceneDock::sceneThemeChanged);
		connect(scene, &Base3DScene::shadowQualityChanged, this, &Base3DSceneDock::sceneShadowsQualityChanged);
		connect(scene, &Base3DScene::orthoProjectionChanged, this, &Base3DSceneDock::sceneProjectionChanged);
	}

	CONDITIONAL_RETURN_NO_LOCK;
	load();
}

void Base3DSceneDock::retranslateUi() {
	ui.cbTheme->clear();
	ui.cbTheme->addItem(i18n("Qt"));
	ui.cbTheme->addItem(i18n("Primary Colors"));
	ui.cbTheme->addItem(i18n("Stone Moss"));
	ui.cbTheme->addItem(i18n("Army Blue"));
	ui.cbTheme->addItem(i18n("Retro"));
	ui.cbTheme->addItem(i18n("Ebony"));
	ui.cbTheme->addItem(i18n("Isabelle"));

	ui.cbShadowQuality->clear();
	ui.cbShadowQuality->addItem(i18n("None"));
	ui.cbShadowQuality->addItem(i18n("Low"));
	ui.cbShadowQuality->addItem(i18n("Medium"));
	ui.cbShadowQuality->addItem(i18n("High"));
	ui.cbShadowQuality->addItem(i18n("Soft Low"));
	ui.cbShadowQuality->addItem(i18n("Soft Medium"));
	ui.cbShadowQuality->addItem(i18n("Soft High"));

	ui.cbProjection->clear();
	ui.cbProjection->addItem(i18n("Perspective"));
	ui.cbProjection->addItem(i18n("Orthographic"));
}

//*************************************************************
//******* SLOTs for changes triggered in Base3DSceneDock *****
//*************************************************************
void Base3DSceneDock::xRotationChanged(int value) {
	CONDITIONAL_LOCK_RETURN;
	for (auto* scene : m_scenes)
		scene->setXRotation(value);
}

void Base3DSceneDock::yRotationChanged(int value) {
	CONDITIONAL_LOCK_RETURN;
	for (auto* scene : m_scenes)
		scene->setYRotation(value);
}

void Base3DSceneDock::zoomLevelChanged(int value) {
	CONDITIONAL_LOCK_RETURN;
	for (auto* scene : m_scenes)
		scene->setZoomLevel(value);
}

void Base3DSceneDock::themeChanged(int index) {
	CONDITIONAL_LOCK_RETURN;
	auto theme = static_cast<Base3DScene::Theme>(index);
	for (auto* scene : m_scenes)
		scene->setTheme(theme);
}

void Base3DSceneDock::shadowQualityChanged(int index) {
	CONDITIONAL_LOCK_RETURN;
	auto quality = static_cast<Base3DScene::ShadowQuality>(index);
	for (auto* scene : m_scenes)
		scene->setShadowQuality(quality);
}

void Base3DSceneDock::projectionChanged(int index) {
	CONDITIONAL_LOCK_RETURN;
	for (auto* scene : m_scenes)
		scene->setOrthoProjection(index == 1);
}

//*************************************************************
//******** SLOTs for changes triggered in Base3DScene ********
//*************************************************************
void Base3DSceneDock::sceneXRotationChanged(int value) {
	CONDITIONAL_LOCK_RETURN;
	ui.slXRot->setValue(value);
	ui.sbXRot->setValue(value);
}

void Base3DSceneDock::sceneYRotationChanged(int value) {
	CONDITIONAL_LOCK_RETURN;
	ui.slYRot->setValue(value);
	ui.sbYRot->setValue(value);
}

void Base3DSceneDock::sceneZoomChanged(int value) {
	CONDITIONAL_LOCK_RETURN;
	ui.slZoom->setValue(value);
	ui.sbZoom->setValue(value);
}

void Base3DSceneDock::sceneThemeChanged(Base3DScene::Theme theme) {
	CONDITIONAL_LOCK_RETURN;
	ui.cbTheme->setCurrentIndex(static_cast<int>(theme));
}

void Base3DSceneDock::sceneShadowsQualityChanged(Base3DScene::ShadowQuality quality) {
	CONDITIONAL_LOCK_RETURN;
	ui.cbShadowQuality->setCurrentIndex(static_cast<int>(quality));
}

void Base3DSceneDock::sceneProjectionChanged(bool ortho) {
	CONDITIONAL_LOCK_RETURN;
	ui.cbProjection->setCurrentIndex(ortho ? 1 : 0);
}

//*************************************************************
//************************* Settings **************************
//*************************************************************
void Base3DSceneDock::load() {
	// Nothing to load from config for now
}

void Base3DSceneDock::loadConfig(KConfig& config) {
	Q_UNUSED(config)
	// Future: load default scene settings
}
