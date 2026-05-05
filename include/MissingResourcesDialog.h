/*
 * MissingResourcesDialog.h - declaration of class MissingResourcesDialog
 *                           for displaying missing resources in LMMS projects
 *
 * Copyright (c) 2024 LMMS Development Team
 *
 * This file is part of LMMS - https://lmms.io
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * General Public License for more details.
 *
 * You should have received a copy of the GNU General Public
 * License along with this program (see COPYING); if not, write to the
 * Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA 02110-1301 USA.
 */

#ifndef LMMS_GUI_MISSING_RESOURCES_DIALOG_H
#define LMMS_GUI_MISSING_RESOURCES_DIALOG_H

#include <QDialog>

#include "ResourceChecker.h"

class QLabel;
class QTreeWidget;
class QTreeWidgetItem;
class QDialogButtonBox;
class QPushButton;

namespace lmms::gui
{

enum class MissingResourcesDialogMode
{
	Info,
	ConfirmSave,
	ConfirmLoad
};

class MissingResourcesDialog : public QDialog
{
	Q_OBJECT
public:
	MissingResourcesDialog(const ResourceCheckResult& result, 
		MissingResourcesDialogMode mode = MissingResourcesDialogMode::Info,
		QWidget* parent = nullptr);
	~MissingResourcesDialog() override = default;

	bool shouldProceed() const { return m_shouldProceed; }
	bool dontShowAgain() const { return m_dontShowAgain; }

	static bool showIfMissing(const ResourceCheckResult* result,
		MissingResourcesDialogMode mode = MissingResourcesDialogMode::Info,
		QWidget* parent = nullptr);

protected slots:
	void onProceedClicked();
	void onCancelClicked();
	void onDontShowAgainToggled(bool checked);
	void onItemDoubleClicked(QTreeWidgetItem* item, int column);

private:
	void setupUI();
	void populateTree();
	QString getResourceTypeIcon(ResourceType type);

	const ResourceCheckResult& m_result;
	MissingResourcesDialogMode m_mode;
	bool m_shouldProceed;
	bool m_dontShowAgain;

	QLabel* m_summaryLabel;
	QTreeWidget* m_resourcesTree;
	QDialogButtonBox* m_buttonBox;
	QPushButton* m_proceedButton;
	QPushButton* m_cancelButton;
};

} // namespace lmms::gui

#endif // LMMS_GUI_MISSING_RESOURCES_DIALOG_H
