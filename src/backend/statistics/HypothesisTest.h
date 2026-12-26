/***************************************************************************
	File                 : HypothesisTest.cpp
	Project              : LabPlot
	Description          : Hypothesis Test
	--------------------------------------------------------------------
	SPDX-FileCopyrightText: 2023-2026 Alexander Semke <alexander.semke@web.de>
	SPDX-FileCopyrightText: 2025 Kuntal Bar <barkuntal6@gmail.com>
	SPDX-FileCopyrightText: 2025 Israel Galadima <izzygaladima@gmail.com>

	SPDX-License-Identifier: GPL-2.0-or-later
***************************************************************************/

#ifndef HYPOTHESISTEST_H
#define HYPOTHESISTEST_H

#include "backend/core/AbstractPart.h"

#include <QPair>

class AbstractColumn;
class HypothesisTestPrivate;
class HypothesisTestView;
class QActionGroup;

extern "C" {
#include "backend/nsl/nsl_statistical_test.h"
}

#ifdef SDK
#include "labplot_export.h"
class LABPLOT_EXPORT HypothesisTest : public AbstractPart {
#else
class HypothesisTest : public AbstractPart {
#endif
	Q_OBJECT

public:
	explicit HypothesisTest(const QString&);
	~HypothesisTest() override;

	enum class Test {
		t_test_one_sample,
		t_test_two_sample,
		t_test_two_sample_paired,
		t_test_welch,
		one_way_anova,
		one_way_anova_repeated,
		mann_whitney_u_test,
		kruskal_wallis_test,
		wilcoxon_test,
		friedman_test,
		chisq_independence,
		chisq_goodness_of_fit,
		log_rank_test,
		mann_kendall_test,
		wald_wolfowitz_runs_test,
		ramirez_runger_test
	};

	HypothesisTestView* view() const;
	bool exportView() const override;
	bool printView() override;
	bool printPreview() const override;

	void save(QXmlStreamWriter*) const override;
	bool load(XmlStreamReader*, bool preview) override;

	// getters and setter
	const QVector<const AbstractColumn*>& dataColumns() const;
	void setDataColumns(const QVector<const AbstractColumn*>&);
	const QVector<QString>& dataColumnPaths() const;

	QString resultHtml() const;
	QString resultText() const;

	void setTestMean(double);
	double testMean() const;

	void setSignificanceLevel(double);
	double significanceLevel() const;

	void setTail(nsl_stats_tail_type);
	nsl_stats_tail_type tail() const;

	void setTest(Test);
	Test test() const;

	void setAutoRecalculate(bool);
	bool autoRecalculate() const;

	void recalculate();

	static QPair<int, int> variableCount(Test);
	static int hypothesisCount(Test);
	static QVector<QPair<QString, QString>> hypothesisText(Test);
	static QString testName(Test);

	static void fillAddNewHypothesisTest(QMenu*, QActionGroup*);
	typedef HypothesisTestPrivate Private;

Q_SIGNALS:
	void changed();
	void autoRecalculateChanged(bool);
	void requestProjectContextMenu(QMenu*);

private:
	Q_DECLARE_PRIVATE(HypothesisTest)
	HypothesisTestPrivate* const d_ptr;

protected:
	void handleAspectUpdated(const QString& aspectPath, const AbstractAspect* element) override;
	QWidget* createView() const override;
};

#endif // HYPOTHESISTEST_H
