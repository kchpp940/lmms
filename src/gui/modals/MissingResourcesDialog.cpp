/*
 * MissingResourcesDialog.cpp - implementation of class MissingResourcesDialog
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

#include "MissingResourcesDialog.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QDialogButtonBox>
#include <QPushButton>
#include <QHeaderView>
#include <QCheckBox>
#include <QClipboard>
#include <QApplication>
#include <QMenu>
#include <QAction>
#include <QMessageBox>

#include "ConfigManager.h"

namespace lmms::gui
{

MissingResourcesDialog::MissingResourcesDialog(const ResourceCheckResult& result,
	MissingResourcesDialogMode mode, QWidget* parent) :
	QDialog(parent),
	m_result(result),
	m_mode(mode),
	m_shouldProceed(false),
	m_dontShowAgain(false)
{
	setWindowTitle(tr("Missing Resources"));
	setMinimumSize(600, 400);
	resize(650, 450);
	
	setupUI();
	populateTree();
}

void MissingResourcesDialog::setupUI()
{
	auto* mainLayout = new QVBoxLayout(this);
	
	QString summaryText;
	switch (m_mode)
	{
		case MissingResourcesDialogMode::Info:
			summaryText = tr("The following resources were not found when loading the project:");
			break;
		case MissingResourcesDialogMode::ConfirmSave:
			summaryText = tr("The project contains missing resources. Do you want to save anyway?");
			break;
		case MissingResourcesDialogMode::ConfirmLoad:
			summaryText = tr("The following resources were not found. The project may not play correctly:");
			break;
	}
	
	m_summaryLabel = new QLabel(m_result.summary());
	m_summaryLabel->setStyleSheet("font-weight: bold; font-size: 14px;");
	mainLayout->addWidget(m_summaryLabel);
	
	mainLayout->addWidget(new QLabel(summaryText));
	
	m_resourcesTree = new QTreeWidget(this);
	m_resourcesTree->setHeaderLabels({
		tr("Type"),
		tr("Resource"),
		tr("Location / Element"),
		tr("Suggested Locations")
	});
	m_resourcesTree->header()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
	m_resourcesTree->header()->setSectionResizeMode(1, QHeaderView::Stretch);
	m_resourcesTree->header()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
	m_resourcesTree->header()->setSectionResizeMode(3, QHeaderView::Stretch);
	m_resourcesTree->setAlternatingRowColors(true);
	m_resourcesTree->setSelectionMode(QAbstractItemView::ExtendedSelection);
	m_resourcesTree->setContextMenuPolicy(Qt::CustomContextMenu);
	
	connect(m_resourcesTree, &QTreeWidget::itemDoubleClicked,
			this, &MissingResourcesDialog::onItemDoubleClicked);
	
	connect(m_resourcesTree, &QTreeWidget::customContextMenuRequested,
			this, [this](const QPoint& pos) {
		QModelIndex index = m_resourcesTree->indexAt(pos);
		if (index.isValid())
		{
			QMenu menu;
			QAction* copyPathAction = menu.addAction(tr("Copy Path to Clipboard"));
			if (copyPathAction == menu.exec(m_resourcesTree->viewport()->mapToGlobal(pos)))
			{
				QTreeWidgetItem* item = m_resourcesTree->currentItem();
				if (item)
				{
					QApplication::clipboard()->setText(item->text(1));
				}
			}
		}
	});
	
	mainLayout->addWidget(m_resourcesTree, 1);
	
	m_buttonBox = new QDialogButtonBox(this);
	
	switch (m_mode)
	{
		case MissingResourcesDialogMode::Info:
			m_buttonBox->setStandardButtons(QDialogButtonBox::Ok);
			connect(m_buttonBox, &QDialogButtonBox::accepted, this, &QDialog::accept);
			break;
			
		case MissingResourcesDialogMode::ConfirmSave:
		case MissingResourcesDialogMode::ConfirmLoad:
			m_proceedButton = new QPushButton(tr("Proceed Anyway"), this);
			m_cancelButton = new QPushButton(tr("Cancel"), this);
			
			m_buttonBox->addButton(m_proceedButton, QDialogButtonBox::ActionRole);
			m_buttonBox->addButton(m_cancelButton, QDialogButtonBox::RejectRole);
			
			connect(m_proceedButton, &QPushButton::clicked,
					this, &MissingResourcesDialog::onProceedClicked);
			connect(m_cancelButton, &QPushButton::clicked,
					this, &MissingResourcesDialog::onCancelClicked);
			break;
	}
	
	mainLayout->addWidget(m_buttonBox);
	
	if (m_mode == MissingResourcesDialogMode::ConfirmSave || 
		m_mode == MissingResourcesDialogMode::ConfirmLoad)
	{
		auto* dontShowAgainBox = new QCheckBox(tr("Don't show this warning again for this session"));
		connect(dontShowAgainBox, &QCheckBox::toggled,
				this, &MissingResourcesDialog::onDontShowAgainToggled);
		mainLayout->addWidget(dontShowAgainBox);
	}
}

void MissingResourcesDialog::populateTree()
{
	m_resourcesTree->clear();
	
	for (const auto& mr : m_result.missingResources)
	{
		auto* item = new QTreeWidgetItem(m_resourcesTree);
		
		item->setText(0, ResourceChecker::resourceTypeToString(mr.type));
		item->setText(1, mr.originalPath);
		item->setText(2, mr.elementName);
		
		if (!mr.suggestedLocations.isEmpty())
		{
			item->setText(3, mr.suggestedLocations.first());
			item->setToolTip(3, mr.suggestedLocations.join("\n"));
		}
		else
		{
			item->setText(3, tr("No suggestions available"));
		}
		
		item->setData(0, Qt::UserRole, QVariant::fromValue(static_cast<int>(mr.type)));
	}
}

QString MissingResourcesDialog::getResourceTypeIcon(ResourceType type)
{
	switch (type)
	{
		case ResourceType::SampleFile:
			return QStringLiteral("audio");
		case ResourceType::PresetFile:
			return QStringLiteral("preset");
		case ResourceType::Plugin:
			return QStringLiteral("plugin");
		case ResourceType::ExternalAudio:
			return QStringLiteral("audio");
	}
	return QString();
}

void MissingResourcesDialog::onProceedClicked()
{
	m_shouldProceed = true;
	accept();
}

void MissingResourcesDialog::onCancelClicked()
{
	m_shouldProceed = false;
	reject();
}

void MissingResourcesDialog::onDontShowAgainToggled(bool checked)
{
	m_dontShowAgain = checked;
}

void MissingResourcesDialog::onItemDoubleClicked(QTreeWidgetItem* item, int column)
{
	if (!item) { return; }
	
	QString path = item->text(1);
	QString suggested = item->text(3);
	
	QString info = tr("Resource: %1\n\nType: %2\nElement: %3\n\n")
		.arg(path, item->text(0), item->text(2));
	
	if (!suggested.isEmpty() && suggested != tr("No suggestions available"))
	{
		info += tr("Suggested location: %1").arg(suggested);
	}
	
	QMessageBox::information(this, tr("Resource Details"), info);
}

bool MissingResourcesDialog::showIfMissing(const ResourceCheckResult* result,
	MissingResourcesDialogMode mode, QWidget* parent)
{
	if (!result || !result->hasMissingResources())
	{
		return true;
	}
	
	MissingResourcesDialog dialog(*result, mode, parent);
	if (dialog.exec() == QDialog::Accepted)
	{
		if (mode == MissingResourcesDialogMode::Info)
		{
			return true;
		}
		return dialog.shouldProceed();
	}
	
	return false;
}

} // namespace lmms::gui
