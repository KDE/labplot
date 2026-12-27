/*
	File                 : Axis3DDock.h
	Project              : LabPlot
	Description          : widget for Axis3D properties
	--------------------------------------------------------------------
	SPDX-FileCopyrightText: 2026 Alexander Semke <alexander.semke@web.de>
	SPDX-License-Identifier: GPL-2.0-or-later
*/

#ifndef AXIS3DDOCK_H
#define AXIS3DDOCK_H

#include "BaseDock.h"
#include "backend/worksheet/plots/3d/Axis3D.h"

#include "ui_axis3ddock.h"

class Axis3D;
class AspectTreeModel;
class TreeViewComboBox;

class Axis3DDock : public BaseDock {
	Q_OBJECT

public:
	explicit Axis3DDock(QWidget* parent);
	void setAxes(const QList<Axis3D*>& axes);

private:
	void updateUiVisibility();
	void load();
	void loadConfig(KConfig&);

private Q_SLOTS:
	void retranslateUi() override;

	// SLOTs for changes triggered in Axis3DDock
	void minRangeChanged(double);
	void maxRangeChanged(double);
	void autoRangeChanged(bool);
	void segmentCountChanged(int);
	void subSegmentCountChanged(int);
	void titleChanged(const QString&);
	void titleVisibleChanged(bool);
	void titleFixedChanged(bool);
	void titleOffsetChanged(double);
	void labelsVisibleChanged(bool);
	void labelAutoAngleChanged(double);
	void reversedChanged(bool);
	void formatChanged(int);

	// SLOTs for changes triggered in Axis3D
	void axisMinRangeChanged(double);
	void axisMaxRangeChanged(double);
	void axisAutoRangeChanged(bool);
	void axisSegmentCountChanged(qsizetype);
	void axisSubSegmentCountChanged(qsizetype);
	void axisTitleChanged(const QString&);
	void axisTitleVisibleChanged(bool);
	void axisTitleFixedChanged(bool);
	void axisTitleOffsetChanged(float);
	void axisLabelsVisibleChanged(bool);
	void axisLabelAutoAngleChanged(float);
	void axisReversedChanged(bool);
	void axisFormatChanged(Axis3D::Format);

private:
	Ui::Axis3DDock ui;
	QList<Axis3D*> m_axes;
	Axis3D* m_axis{nullptr};
};

#endif // AXIS3DDOCK_H
