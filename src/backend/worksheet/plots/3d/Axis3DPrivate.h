#ifndef AXIS3DPRIVATE_H
#define AXIS3DPRIVATE_H

#include <backend/core/AspectPrivate.h>
#include <backend/worksheet/WorksheetElementPrivate.h>
#include <backend/worksheet/plots/3d/Axis3D.h>

class WorksheetElementPrivate;
class AbstractAspectPrivate;
class Axis3DPrivate {
public:
	explicit Axis3DPrivate(Axis3D* owner);
	Axis3D* const q{nullptr};
	Axis3D::Format axisFormat;
	Axis3D::Type type;
	Axis3D::AxisType axisType{Axis3D::Value};
	QString name() const;
	float minRange;
	float maxRange;
	bool autoRange{true};
	QString title;
	bool titleVisible;
	bool titleFixed;
	float titleOffset;
	bool labelsVisible;
	float labelAutoAngle;
	bool reversed;
	qsizetype segmentCount;
	qsizetype subSegmentCount;
	QString formatToString(Axis3D::Format format);
	void updateTitle();
	void updateTitleVisible();
	void updateTitleFixed();
	void updateTitleOffset();
	void updateLabelsVisible();
	void updateLabelAutoAngle();
	void updateReversed();
	void updateMaxRange();
	void updateMinRange();
	void updateAutoRange();
	void updateSegmentCount();
	void updateSubSegmentCount();
	void updateFormat();
};

#endif // AXIS3DPRIVATE_H
