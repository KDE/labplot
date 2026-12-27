/*
	File                 : Axis3DDock.cpp
	Project              : LabPlot
	Description          : widget for Axis3D properties
	--------------------------------------------------------------------
	SPDX-FileCopyrightText: 2026 Alexander Semke <alexander.semke@web.de>

	SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "Axis3DDock.h"
#include "TreeViewComboBox.h"
#include "backend/core/AbstractColumn.h"
#include "backend/worksheet/plots/3d/Surface3DScene.h"
#include <backend/core/AspectTreeModel.h>

Axis3DDock::Axis3DDock(QWidget* parent)
	: BaseDock(parent) {
	ui.setupUi(this);
	setVisibilityWidgets(ui.chkVisible);
	this->retranslateUi();

	ui.dsbMinRange->setMinimum(-std::numeric_limits<double>::max());
	ui.dsbMinRange->setMinimum(-std::numeric_limits<double>::max());

	// SIGNALs/SLOTs
	connect(ui.leName, &QLineEdit::textChanged, this, &Axis3DDock::titleChanged);
	connect(ui.chkAutoRange, &QCheckBox::toggled, this, &Axis3DDock::autoRangeChanged);
	connect(ui.dsbMinRange, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &Axis3DDock::minRangeChanged);
	connect(ui.dsbMaxRange, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &Axis3DDock::maxRangeChanged);
	connect(ui.sbMajorTicksNumber, QOverload<int>::of(&QSpinBox::valueChanged), this, &Axis3DDock::segmentCountChanged);
	connect(ui.sbMinorTicksNumber, QOverload<int>::of(&QSpinBox::valueChanged), this, &Axis3DDock::subSegmentCountChanged);
	connect(ui.cbXLabelFormat, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &Axis3DDock::formatChanged);

	// Title & Labels tab
	connect(ui.leTitle, &QLineEdit::textChanged, this, &Axis3DDock::titleChanged);
	connect(ui.chkTitleVisible, &QCheckBox::toggled, this, &Axis3DDock::titleVisibleChanged);
	connect(ui.chkTitleFixed, &QCheckBox::toggled, this, &Axis3DDock::titleFixedChanged);
	connect(ui.dsbTitleOffset, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &Axis3DDock::titleOffsetChanged);
	connect(ui.chkLabelsVisible, &QCheckBox::toggled, this, &Axis3DDock::labelsVisibleChanged);
	connect(ui.dsbLabelAutoAngle, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &Axis3DDock::labelAutoAngleChanged);
	connect(ui.chkReversed, &QCheckBox::toggled, this, &Axis3DDock::reversedChanged);
}

void Axis3DDock::setAxes(const QList<Axis3D*>& axes) {
	CONDITIONAL_LOCK_RETURN;
	m_axes = axes;
	m_axis = m_axes.first();
	// Load properties of the first axis
	load();

	for (auto* axis : m_axes) {
		connect(axis, &Axis3D::minRangeChanged, this, &Axis3DDock::axisMinRangeChanged);
		connect(axis, &Axis3D::maxRangeChanged, this, &Axis3DDock::axisMaxRangeChanged);
		connect(axis, &Axis3D::autoRangeChanged, this, &Axis3DDock::axisAutoRangeChanged);
		connect(axis, &Axis3D::segmentCountChanged, this, &Axis3DDock::axisSegmentCountChanged);
		connect(axis, &Axis3D::subSegmentCountChanged, this, &Axis3DDock::axisSubSegmentCountChanged);
		connect(axis, &Axis3D::titleChanged, this, &Axis3DDock::axisTitleChanged);
		connect(axis, &Axis3D::titleVisibleChanged, this, &Axis3DDock::axisTitleVisibleChanged);
		connect(axis, &Axis3D::titleFixedChanged, this, &Axis3DDock::axisTitleFixedChanged);
		connect(axis, &Axis3D::titleOffsetChanged, this, &Axis3DDock::axisTitleOffsetChanged);
		connect(axis, &Axis3D::labelsVisibleChanged, this, &Axis3DDock::axisLabelsVisibleChanged);
		connect(axis, &Axis3D::labelAutoAngleChanged, this, &Axis3DDock::axisLabelAutoAngleChanged);
		connect(axis, &Axis3D::reversedChanged, this, &Axis3DDock::axisReversedChanged);
		connect(axis, &Axis3D::axisFormatChanged, this, &Axis3DDock::axisFormatChanged);
	}
}

void Axis3DDock::updateUiVisibility() {
	// Implement UI visibility update logic here
}

void Axis3DDock::load() {
	ui.leName->setText(m_axis->title());
	ui.chkAutoRange->setChecked(m_axis->autoRange());
	ui.dsbMinRange->setValue(m_axis->minRange());
	ui.dsbMaxRange->setValue(m_axis->maxRange());
	ui.dsbMinRange->setEnabled(!m_axis->autoRange());
	ui.dsbMaxRange->setEnabled(!m_axis->autoRange());
	ui.sbMajorTicksNumber->setValue(m_axis->segmentCount());
	ui.sbMinorTicksNumber->setValue(m_axis->subSegmentCount());
	ui.cbXLabelFormat->setCurrentIndex(static_cast<int>(m_axis->axisFormat()));

	// Title & Labels tab
	ui.leTitle->setText(m_axis->title());
	ui.chkTitleVisible->setChecked(m_axis->titleVisible());
	ui.chkTitleFixed->setChecked(m_axis->titleFixed());
	ui.dsbTitleOffset->setValue(m_axis->titleOffset());
	ui.chkLabelsVisible->setChecked(m_axis->labelsVisible());
	ui.dsbLabelAutoAngle->setValue(m_axis->labelAutoAngle());
	ui.chkReversed->setChecked(m_axis->reversed());
}

void Axis3DDock::loadConfig(KConfig&) {
	// Implement loading from config logic here
}

void Axis3DDock::retranslateUi() {
	ui.cbXLabelFormat->clear();
	ui.cbXLabelFormat->insertItem(Axis3D::Format::Format_Decimal, i18n("Numeric"));
	ui.cbXLabelFormat->insertItem(Axis3D::Format::Format_Scientific, i18n("Scientific"));
	ui.cbXLabelFormat->insertItem(Axis3D::Format::Format_MultiplierOfPi, i18n("Multiple of Pi"));
	ui.cbXLabelFormat->insertItem(Axis3D::Format::Format_PowerOf10, i18n("Power of 10"));
	ui.cbXLabelFormat->insertItem(Axis3D::Format::Format_PowerOf2, i18n("Power of 2"));
	ui.cbXLabelFormat->insertItem(Axis3D::Format::Format_PowerOfE, i18n("Power of e"));

	// Tooltips for Title & Labels tab
	ui.chkTitleFixed->setToolTip(i18n("If checked, the title maintains a fixed orientation.\nIf unchecked, the title rotates to face the camera as the view angle changes."));
	ui.dsbTitleOffset->setToolTip(i18n("Distance of the title from the axis.\nPositive values move the title away from the axis, negative values move it closer."));
	ui.dsbLabelAutoAngle->setToolTip(i18n("Maximum angle (in degrees) that labels can automatically rotate when the camera angle changes.\nSet to 0 to disable automatic rotation."));
	ui.chkReversed->setToolTip(i18n("Reverse the axis direction, swapping the positions of minimum and maximum values."));
}

// SLOTs for changes triggered in Axis3DDock
void Axis3DDock::titleChanged(const QString& text) {
	CONDITIONAL_LOCK_RETURN;
	for (auto* axis : m_axes) {
		axis->setTitle(text);
	}
}

void Axis3DDock::autoRangeChanged(bool enabled) {
	CONDITIONAL_LOCK_RETURN;
	for (auto* axis : m_axes) {
		axis->setAutoRange(enabled);
	}
	// Enable/disable manual range controls
	ui.dsbMinRange->setEnabled(!enabled);
	ui.dsbMaxRange->setEnabled(!enabled);
}

void Axis3DDock::minRangeChanged(double value) {
	CONDITIONAL_LOCK_RETURN;
	for (auto* axis : m_axes) {
		axis->setMinRange(value);
	}
}
void Axis3DDock::maxRangeChanged(double value) {
	CONDITIONAL_LOCK_RETURN;
	for (auto* axis : m_axes) {
		axis->setMaxRange(value);
	}
}

void Axis3DDock::segmentCountChanged(int count) {
	CONDITIONAL_LOCK_RETURN;
	for (auto* axis : m_axes) {
		axis->setSegmentCount(count);
	}
}

void Axis3DDock::subSegmentCountChanged(int count) {
	CONDITIONAL_LOCK_RETURN;
	for (auto* axis : m_axes) {
		axis->setSubSegmentCount(count);
	}
}

void Axis3DDock::formatChanged(int index) {
	CONDITIONAL_LOCK_RETURN;
	Axis3D::Format newFormat = static_cast<Axis3D::Format>(index);
	for (auto* axis : m_axes) {
		axis->setAxisFormat(newFormat);
	}
}

void Axis3DDock::titleVisibleChanged(bool visible) {
	CONDITIONAL_LOCK_RETURN;
	for (auto* axis : m_axes) {
		axis->setTitleVisible(visible);
	}
}

void Axis3DDock::titleFixedChanged(bool fixed) {
	CONDITIONAL_LOCK_RETURN;
	for (auto* axis : m_axes) {
		axis->setTitleFixed(fixed);
	}
}

void Axis3DDock::titleOffsetChanged(double offset) {
	CONDITIONAL_LOCK_RETURN;
	for (auto* axis : m_axes) {
		axis->setTitleOffset(offset);
	}
}

void Axis3DDock::labelsVisibleChanged(bool visible) {
	CONDITIONAL_LOCK_RETURN;
	for (auto* axis : m_axes) {
		axis->setLabelsVisible(visible);
	}
}

void Axis3DDock::labelAutoAngleChanged(double angle) {
	CONDITIONAL_LOCK_RETURN;
	for (auto* axis : m_axes) {
		axis->setLabelAutoAngle(angle);
	}
}

void Axis3DDock::reversedChanged(bool reversed) {
	CONDITIONAL_LOCK_RETURN;
	for (auto* axis : m_axes) {
		axis->setReversed(reversed);
	}
}

// SLOTs for changes triggered in Axis3D
void Axis3DDock::axisMinRangeChanged(double value) {
	CONDITIONAL_LOCK_RETURN;
	ui.dsbMinRange->setValue(value);
	ui.dsbMaxRange->setMinimum(value);
}

void Axis3DDock::axisMaxRangeChanged(double value) {
	CONDITIONAL_LOCK_RETURN;
	ui.dsbMaxRange->setValue(value);
	ui.dsbMinRange->setMaximum(value);
}

void Axis3DDock::axisAutoRangeChanged(bool enabled) {
	CONDITIONAL_LOCK_RETURN;
	ui.chkAutoRange->setChecked(enabled);
	ui.dsbMinRange->setEnabled(!enabled);
	ui.dsbMaxRange->setEnabled(!enabled);
}

void Axis3DDock::axisSegmentCountChanged(qsizetype count) {
	CONDITIONAL_LOCK_RETURN;
	ui.sbMajorTicksNumber->setValue(count);
}

void Axis3DDock::axisSubSegmentCountChanged(qsizetype count) {
	CONDITIONAL_LOCK_RETURN;
	ui.sbMinorTicksNumber->setValue(count);
}

void Axis3DDock::axisTitleChanged(const QString& text) {
	CONDITIONAL_LOCK_RETURN;
	ui.leName->setText(text);
	ui.leTitle->setText(text);
}

void Axis3DDock::axisTitleVisibleChanged(bool visible) {
	CONDITIONAL_LOCK_RETURN;
	ui.chkTitleVisible->setChecked(visible);
}

void Axis3DDock::axisTitleFixedChanged(bool fixed) {
	CONDITIONAL_LOCK_RETURN;
	ui.chkTitleFixed->setChecked(fixed);
}

void Axis3DDock::axisTitleOffsetChanged(float offset) {
	CONDITIONAL_LOCK_RETURN;
	ui.dsbTitleOffset->setValue(offset);
}

void Axis3DDock::axisLabelsVisibleChanged(bool visible) {
	CONDITIONAL_LOCK_RETURN;
	ui.chkLabelsVisible->setChecked(visible);
}

void Axis3DDock::axisLabelAutoAngleChanged(float angle) {
	CONDITIONAL_LOCK_RETURN;
	ui.dsbLabelAutoAngle->setValue(angle);
}

void Axis3DDock::axisReversedChanged(bool reversed) {
	CONDITIONAL_LOCK_RETURN;
	ui.chkReversed->setChecked(reversed);
}

void Axis3DDock::axisFormatChanged(Axis3D::Format format) {
	CONDITIONAL_LOCK_RETURN;
	ui.cbXLabelFormat->setCurrentIndex(static_cast<int>(format));
}
