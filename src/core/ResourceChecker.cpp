/*
 * ResourceChecker.cpp - implementation of class ResourceChecker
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

#include "ResourceChecker.h"

#include <QFileInfo>
#include <QDir>
#include <QCoreApplication>

#include "ConfigManager.h"
#include "DataFile.h"
#include "PathUtil.h"
#include "PluginFactory.h"

namespace lmms
{

QString MissingResource::typeToString() const
{
	return ResourceChecker::resourceTypeToString(type);
}

QString MissingResource::toDisplayString() const
{
	QString str;
	switch (type)
	{
		case ResourceType::SampleFile:
			str = QCoreApplication::translate("ResourceChecker", "Sample not found: %1").arg(originalPath);
			break;
		case ResourceType::PresetFile:
			str = QCoreApplication::translate("ResourceChecker", "Preset not found: %1").arg(originalPath);
			break;
		case ResourceType::Plugin:
			str = QCoreApplication::translate("ResourceChecker", "Plugin not found: %1").arg(originalPath);
			break;
		case ResourceType::ExternalAudio:
			str = QCoreApplication::translate("ResourceChecker", "External audio not found: %1").arg(originalPath);
			break;
	}
	if (!elementName.isEmpty())
	{
		str += QCoreApplication::translate("ResourceChecker", " (in %1)").arg(elementName);
	}
	return str;
}

void ResourceCheckResult::addMissingResource(const MissingResource& resource)
{
	missingResources.append(resource);
	missingCount++;
	switch (resource.type)
	{
		case ResourceType::SampleFile:
			sampleMissing++;
			break;
		case ResourceType::PresetFile:
			presetMissing++;
			break;
		case ResourceType::Plugin:
			pluginMissing++;
			break;
		case ResourceType::ExternalAudio:
			externalAudioMissing++;
			break;
	}
}

QString ResourceCheckResult::summary() const
{
	QStringList parts;
	if (sampleMissing > 0)
	{
		parts.append(QCoreApplication::translate("ResourceChecker", "%1 sample(s)").arg(sampleMissing));
	}
	if (presetMissing > 0)
	{
		parts.append(QCoreApplication::translate("ResourceChecker", "%1 preset(s)").arg(presetMissing));
	}
	if (pluginMissing > 0)
	{
		parts.append(QCoreApplication::translate("ResourceChecker", "%1 plugin(s)").arg(pluginMissing));
	}
	if (externalAudioMissing > 0)
	{
		parts.append(QCoreApplication::translate("ResourceChecker", "%1 external audio file(s)").arg(externalAudioMissing));
	}
	
	if (parts.isEmpty())
	{
		return QCoreApplication::translate("ResourceChecker", "No missing resources found.");
	}
	
	return QCoreApplication::translate("ResourceChecker", "Missing resources: %1").arg(parts.join(", "));
}

ResourceCheckSettings ResourceCheckSettings::loadFromConfig()
{
	ResourceCheckSettings settings;
	auto* cm = ConfigManager::inst();
	
	settings.enabled = cm->value("resourcecheck", "enabled", "1").toInt() != 0;
	settings.checkSamples = cm->value("resourcecheck", "checksamples", "1").toInt() != 0;
	settings.checkPresets = cm->value("resourcecheck", "checkpresets", "1").toInt() != 0;
	settings.checkPlugins = cm->value("resourcecheck", "checkplugins", "1").toInt() != 0;
	settings.checkExternalAudio = cm->value("resourcecheck", "checkexternalaudio", "1").toInt() != 0;
	settings.checkOnLoad = cm->value("resourcecheck", "checkonload", "1").toInt() != 0;
	settings.checkOnSave = cm->value("resourcecheck", "checkonsave", "0").toInt() != 0;
	
	QString paths = cm->value("resourcecheck", "searchpaths", "");
	if (!paths.isEmpty())
	{
		settings.additionalSearchPaths = paths.split(";", Qt::SkipEmptyParts);
	}
	
	return settings;
}

void ResourceCheckSettings::saveToConfig() const
{
	auto* cm = ConfigManager::inst();
	
	cm->setValue("resourcecheck", "enabled", enabled ? "1" : "0");
	cm->setValue("resourcecheck", "checksamples", checkSamples ? "1" : "0");
	cm->setValue("resourcecheck", "checkpresets", checkPresets ? "1" : "0");
	cm->setValue("resourcecheck", "checkplugins", checkPlugins ? "1" : "0");
	cm->setValue("resourcecheck", "checkexternalaudio", checkExternalAudio ? "1" : "0");
	cm->setValue("resourcecheck", "checkonload", checkOnLoad ? "1" : "0");
	cm->setValue("resourcecheck", "checkonsave", checkOnSave ? "1" : "0");
	cm->setValue("resourcecheck", "searchpaths", additionalSearchPaths.join(";"));
}

ResourceChecker::ResourceChecker(const ResourceCheckSettings& settings) :
	m_settings(settings)
{
}

QString ResourceChecker::resourceTypeToString(ResourceType type)
{
	switch (type)
	{
		case ResourceType::SampleFile:
			return QCoreApplication::translate("ResourceChecker", "Sample File");
		case ResourceType::PresetFile:
			return QCoreApplication::translate("ResourceChecker", "Preset File");
		case ResourceType::Plugin:
			return QCoreApplication::translate("ResourceChecker", "Plugin");
		case ResourceType::ExternalAudio:
			return QCoreApplication::translate("ResourceChecker", "External Audio");
	}
	return QString();
}

bool ResourceChecker::fileExists(const QString& path)
{
	if (path.isEmpty()) { return false; }
	
	QString absPath = PathUtil::toAbsolute(path);
	return QFileInfo::exists(absPath);
}

QStringList ResourceChecker::suggestLocations(const QString& originalPath, ResourceType type,
	const QString& projectPath)
{
	QStringList suggestions;
	QFileInfo fi(originalPath);
	QString fileName = fi.fileName();
	
	auto* cm = ConfigManager::inst();
	
	if (!projectPath.isEmpty())
	{
		QDir projectDir(projectPath);
		QString projectRelative = projectDir.absoluteFilePath(fileName);
		if (projectRelative != originalPath && !suggestions.contains(projectRelative))
		{
			suggestions.append(projectRelative);
		}
	}
	
	switch (type)
	{
		case ResourceType::SampleFile:
		case ResourceType::ExternalAudio:
			suggestions.append(cm->factorySamplesDir() + fileName);
			suggestions.append(cm->userSamplesDir() + fileName);
			break;
		case ResourceType::PresetFile:
			suggestions.append(cm->factoryPresetsDir() + fileName);
			suggestions.append(cm->userPresetsDir() + fileName);
			break;
		case ResourceType::Plugin:
			suggestions.append(cm->vstDir() + QDir::separator() + fileName);
			suggestions.append(cm->ladspaDir() + QDir::separator() + fileName);
			break;
	}
	
	for (const auto& path : cm->value("resourcecheck", "searchpaths", "").split(";", Qt::SkipEmptyParts))
	{
		QDir customDir(path);
		QString customPath = customDir.absoluteFilePath(fileName);
		if (!suggestions.contains(customPath))
		{
			suggestions.append(customPath);
		}
	}
	
	QStringList existingSuggestions;
	for (const auto& path : suggestions)
	{
		if (QFileInfo::exists(path))
		{
			existingSuggestions.append(path);
		}
	}
	
	return existingSuggestions;
}

ResourceCheckResult ResourceChecker::checkProject(const DataFile& dataFile, const QString& projectPath)
{
	ResourceCheckResult result;
	
	if (!m_settings.enabled)
	{
		return result;
	}
	
	QString actualProjectPath = projectPath;
	if (actualProjectPath.isEmpty() && !dataFile.fileName().isEmpty())
	{
		actualProjectPath = QFileInfo(dataFile.fileName()).absolutePath();
	}
	
	checkElementResources(dataFile.content(), result, actualProjectPath);
	
	return result;
}

ResourceCheckResult ResourceChecker::checkProjectPath(const QString& projectFilePath)
{
	DataFile dataFile(projectFilePath);
	if (dataFile.head().isNull())
	{
		ResourceCheckResult result;
		return result;
	}
	return checkProject(dataFile, QFileInfo(projectFilePath).absolutePath());
}

void ResourceChecker::checkElementResources(const QDomElement& element, ResourceCheckResult& result,
	const QString& projectPath)
{
	QString tagName = element.tagName();
	
	if (m_settings.checkSamples || m_settings.checkExternalAudio)
	{
		static const auto& elementsWithResources = DataFile::ELEMENTS_WITH_RESOURCES;
		for (const auto& item : elementsWithResources)
		{
			if (tagName == item.first)
			{
				for (const auto& attr : item.second)
				{
					if (element.hasAttribute(attr))
					{
						QString src = element.attribute(attr);
						if (!src.isEmpty() && !src.startsWith("data:"))
						{
							ResourceType type = (tagName == "sampleclip") ? 
								ResourceType::SampleFile : ResourceType::ExternalAudio;
							
							if ((type == ResourceType::SampleFile && m_settings.checkSamples) ||
								(type == ResourceType::ExternalAudio && m_settings.checkExternalAudio))
							{
								checkSampleResource(src, tagName, result, projectPath);
							}
						}
					}
				}
			}
		}
	}
	
	if (m_settings.checkPlugins && tagName == "instrument")
	{
		QString pluginName = element.attribute("name");
		if (!pluginName.isEmpty())
		{
			checkPluginResource(pluginName, result);
		}
	}
	
	if (m_settings.checkPlugins && element.hasAttribute("plugin"))
	{
		QString pluginName = element.attribute("plugin");
		if (!pluginName.isEmpty())
		{
			checkPluginResource(pluginName, result);
		}
	}
	
	QDomNodeList children = element.childNodes();
	for (int i = 0; i < children.size(); ++i)
	{
		QDomElement childElement = children.at(i).toElement();
		if (!childElement.isNull())
		{
			checkElementResources(childElement, result, projectPath);
		}
	}
}

void ResourceChecker::checkSampleResource(const QString& src, const QString& elementName,
	ResourceCheckResult& result, const QString& projectPath)
{
	result.totalResourcesChecked++;
	
	if (!fileExists(src))
	{
		MissingResource resource;
		resource.type = (elementName == "sampleclip") ? 
			ResourceType::SampleFile : ResourceType::ExternalAudio;
		resource.originalPath = src;
		resource.elementName = elementName;
		resource.suggestedLocations = suggestLocations(src, resource.type, projectPath);
		
		result.addMissingResource(resource);
	}
}

void ResourceChecker::checkPluginResource(const QString& pluginName, ResourceCheckResult& result)
{
	result.totalResourcesChecked++;
	
	auto* pf = getPluginFactory();
	if (pf->pluginInfo(pluginName.toUtf8().constData()).isNull())
	{
		MissingResource resource;
		resource.type = ResourceType::Plugin;
		resource.originalPath = pluginName;
		resource.elementName = "instrument";
		resource.suggestedLocations = suggestLocations(pluginName, ResourceType::Plugin);
		
		result.addMissingResource(resource);
	}
}

void ResourceChecker::checkPresetResource(const QString& presetName, ResourceCheckResult& result)
{
	result.totalResourcesChecked++;
	
	QString presetPath = presetName;
	if (!presetPath.endsWith(".xpf", Qt::CaseInsensitive))
	{
		presetPath += ".xpf";
	}
	
	if (!fileExists(presetPath))
	{
		MissingResource resource;
		resource.type = ResourceType::PresetFile;
		resource.originalPath = presetName;
		resource.suggestedLocations = suggestLocations(presetPath, ResourceType::PresetFile);
		
		result.addMissingResource(resource);
	}
}

} // namespace lmms
