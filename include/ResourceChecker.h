/*
 * ResourceChecker.h - class for checking missing resources in LMMS projects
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

#ifndef LMMS_RESOURCE_CHECKER_H
#define LMMS_RESOURCE_CHECKER_H

#include <QString>
#include <QStringList>
#include <QVector>

#include "lmms_export.h"

namespace lmms
{

class DataFile;

enum class ResourceType
{
	SampleFile,
	PresetFile,
	Plugin,
	ExternalAudio
};

struct LMMS_EXPORT MissingResource
{
	ResourceType type;
	QString originalPath;
	QStringList suggestedLocations;
	QString elementName;
	int lineNumber;

	MissingResource() :
		type(ResourceType::SampleFile),
		lineNumber(-1)
	{
	}

	MissingResource(ResourceType t, const QString& path, const QString& elem = QString()) :
		type(t),
		originalPath(path),
		elementName(elem),
		lineNumber(-1)
	{
	}

	QString typeToString() const;
	QString toDisplayString() const;
};

using MissingResourceList = QVector<MissingResource>;

struct LMMS_EXPORT ResourceCheckResult
{
	MissingResourceList missingResources;
	int totalResourcesChecked;
	int missingCount;
	int sampleMissing;
	int presetMissing;
	int pluginMissing;
	int externalAudioMissing;

	ResourceCheckResult() :
		totalResourcesChecked(0),
		missingCount(0),
		sampleMissing(0),
		presetMissing(0),
		pluginMissing(0),
		externalAudioMissing(0)
	{
	}

	bool hasMissingResources() const { return missingCount > 0; }
	void addMissingResource(const MissingResource& resource);
	QString summary() const;
};

struct LMMS_EXPORT ResourceCheckSettings
{
	bool enabled;
	bool checkSamples;
	bool checkPresets;
	bool checkPlugins;
	bool checkExternalAudio;
	bool checkOnLoad;
	bool checkOnSave;
	QStringList additionalSearchPaths;

	ResourceCheckSettings() :
		enabled(true),
		checkSamples(true),
		checkPresets(true),
		checkPlugins(true),
		checkExternalAudio(true),
		checkOnLoad(true),
		checkOnSave(false)
	{
	}

	static ResourceCheckSettings loadFromConfig();
	void saveToConfig() const;
};

class LMMS_EXPORT ResourceChecker
{
public:
	explicit ResourceChecker(const ResourceCheckSettings& settings = ResourceCheckSettings());
	~ResourceChecker() = default;

	ResourceCheckResult checkProject(const DataFile& dataFile, const QString& projectPath = QString());
	ResourceCheckResult checkProjectPath(const QString& projectFilePath);

	void setSettings(const ResourceCheckSettings& settings) { m_settings = settings; }
	const ResourceCheckSettings& settings() const { return m_settings; }

	static QString resourceTypeToString(ResourceType type);
	static bool fileExists(const QString& path);
	static QStringList suggestLocations(const QString& originalPath, ResourceType type,
		const QString& projectPath = QString());

private:
	ResourceCheckSettings m_settings;

	void checkElementResources(const QDomElement& element, ResourceCheckResult& result,
		const QString& projectPath);
	void checkSampleResource(const QString& src, const QString& elementName,
		ResourceCheckResult& result, const QString& projectPath);
	void checkPresetResource(const QString& presetName, ResourceCheckResult& result);
	void checkPluginResource(const QString& pluginName, ResourceCheckResult& result);
};

} // namespace lmms

#endif // LMMS_RESOURCE_CHECKER_H
