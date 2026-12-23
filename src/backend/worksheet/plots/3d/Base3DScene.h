#ifndef BASE3DSCENE_H
#define BASE3DSCENE_H

#include <backend/worksheet/WorksheetElementContainer.h>

class Base3DScenePrivate;
class Q3DSurfaceWidgetItem;
class Q3DScatterWidgetItem;
class Q3DBarsWidgetItem;

class Base3DScene : public WorksheetElementContainer {
	Q_OBJECT
public:
	enum Type {
		Scatter,
		Surface,
		Bar,
	};
	explicit Base3DScene(const QString& name, Base3DScenePrivate*, Base3DScene::Type, AspectType);
	enum ShadowQuality { None = 0, Low = 1, Medium = 2, High = 3, SoftLow = 4, SoftMedium = 5, SoftHigh = 6 };
	enum Theme {
		Qt = 0,
		PrimaryColors = 1,
		StoneMoss = 2,
		ArmyBlue = 3,
		Retro = 4,
		Ebony = 5,
		Isabelle = 6,
	};

	BASIC_D_ACCESSOR_DECL(Base3DScene::ShadowQuality, shadowQuality, ShadowQuality)
	BASIC_D_ACCESSOR_DECL(Base3DScene::Theme, theme, Theme)
	BASIC_D_ACCESSOR_DECL(int, zoomLevel, ZoomLevel)
	BASIC_D_ACCESSOR_DECL(int, xRotation, XRotation)
	BASIC_D_ACCESSOR_DECL(int, yRotation, YRotation)
	BASIC_D_ACCESSOR_DECL(Base3DScene::Type, type, Type)
	BASIC_D_ACCESSOR_DECL(bool, orthoProjection, OrthoProjection)

	void setRect(const QRectF&) override;
	void setPrevRect(const QRectF&) override;

	Q3DSurfaceWidgetItem* m_surface{nullptr};
	Q3DScatterWidgetItem* m_scatter{nullptr};
	Q3DBarsWidgetItem* m_bar{nullptr};
	typedef Base3DScenePrivate Private;

private:
	Q_DECLARE_PRIVATE(Base3DScene)

protected:
	void handleResize(double horizontalRatio, double verticalRatio, bool pageResize = false) override;
	void retransform() override;
	virtual void restorePlotColors() {
	} // Override in subclasses to restore custom colors after theme change
Q_SIGNALS:
	void themeChanged(Base3DScene::Theme);
	void shadowQualityChanged(Base3DScene::ShadowQuality);
	void xRotationChanged(int);
	void yRotationChanged(int);
	void zoomLevelChanged(int);
	void orthoProjectionChanged(bool);
	void rectChanged(QRectF&);
};

#endif // BASE3DSCENE_H
