/*
 * ResourceCheckerTest.cpp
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

#include <QObject>
#include <QtTest>
#include <QTemporaryFile>
#include <QDir>

#include "ResourceChecker.h"
#include "ConfigManager.h"
#include "DataFile.h"

namespace lmms
{

class ResourceCheckerTest : public QObject
{
	Q_OBJECT
private slots:
	void initTestCase()
	{
	}

	void cleanupTestCase()
	{
	}

	void testResourceTypeToString()
	{
		QCOMPARE(ResourceChecker::resourceTypeToString(ResourceType::SampleFile), 
			QStringLiteral("Sample File"));
		QCOMPARE(ResourceChecker::resourceTypeToString(ResourceType::PresetFile), 
			QStringLiteral("Preset File"));
		QCOMPARE(ResourceChecker::resourceTypeToString(ResourceType::Plugin), 
			QStringLiteral("Plugin"));
		QCOMPARE(ResourceChecker::resourceTypeToString(ResourceType::ExternalAudio), 
			QStringLiteral("External Audio"));
	}

	void testMissingResourceDisplayString()
	{
		MissingResource mr(ResourceType::SampleFile, "/path/to/sample.wav", "sampleclip");
		QVERIFY(mr.toDisplayString().contains("sample.wav"));
		QVERIFY(mr.toDisplayString().contains("sampleclip"));
	}

	void testResourceCheckResult()
	{
		ResourceCheckResult result;
		QVERIFY(!result.hasMissingResources());
		QCOMPARE(result.missingCount, 0);
		QCOMPARE(result.totalResourcesChecked, 0);

		MissingResource mr1(ResourceType::SampleFile, "/test/sample1.wav");
		MissingResource mr2(ResourceType::Plugin, "nonexistent_plugin");
		
		result.addMissingResource(mr1);
		result.addMissingResource(mr2);

		QVERIFY(result.hasMissingResources());
		QCOMPARE(result.missingCount, 2);
		QCOMPARE(result.sampleMissing, 1);
		QCOMPARE(result.pluginMissing, 1);
		QVERIFY(result.summary().contains("sample"));
		QVERIFY(result.summary().contains("plugin"));
	}

	void testResourceCheckSettingsDefault()
	{
		ResourceCheckSettings settings;
		QVERIFY(settings.enabled);
		QVERIFY(settings.checkSamples);
		QVERIFY(settings.checkPresets);
		QVERIFY(settings.checkPlugins);
		QVERIFY(settings.checkExternalAudio);
		QVERIFY(settings.checkOnLoad);
		QVERIFY(!settings.checkOnSave);
	}

	void testResourceCheckSettingsLoadSave()
	{
		ResourceCheckSettings original;
		original.enabled = false;
		original.checkSamples = false;
		original.checkPresets = false;
		original.checkPlugins = true;
		original.checkExternalAudio = true;
		original.checkOnLoad = false;
		original.checkOnSave = true;
		original.additionalSearchPaths = QStringList() << "/custom/path1" << "/custom/path2";

		original.saveToConfig();

		ResourceCheckSettings loaded = ResourceCheckSettings::loadFromConfig();
		
		QCOMPARE(loaded.enabled, original.enabled);
		QCOMPARE(loaded.checkSamples, original.checkSamples);
		QCOMPARE(loaded.checkPresets, original.checkPresets);
		QCOMPARE(loaded.checkPlugins, original.checkPlugins);
		QCOMPARE(loaded.checkExternalAudio, original.checkExternalAudio);
		QCOMPARE(loaded.checkOnLoad, original.checkOnLoad);
		QCOMPARE(loaded.checkOnSave, original.checkOnSave);
	}

	void testResourceCheckerCreation()
	{
		ResourceCheckSettings settings;
		settings.enabled = true;
		settings.checkSamples = true;
		settings.checkPlugins = false;

		ResourceChecker checker(settings);
		QCOMPARE(checker.settings().enabled, settings.enabled);
		QCOMPARE(checker.settings().checkSamples, settings.checkSamples);
		QCOMPARE(checker.settings().checkPlugins, settings.checkPlugins);
	}

	void testFileExists()
	{
		QTemporaryFile tempFile;
		QVERIFY(tempFile.open());
		QString tempPath = tempFile.fileName();
		tempFile.close();

		QVERIFY(ResourceChecker::fileExists(tempPath));
		QVERIFY(!ResourceChecker::fileExists("/nonexistent/path/to/file.wav"));
		QVERIFY(!ResourceChecker::fileExists(""));
	}

	void testSuggestLocations()
	{
		QString testFile = "test_sample.wav";
		
		QStringList suggestions = ResourceChecker::suggestLocations(
			testFile, ResourceType::SampleFile, "/test/project");
		
		QVERIFY(!suggestions.contains(""));
	}

	void testCheckEmptyProject()
	{
		DataFile dataFile(DataFile::Type::SongProject);
		
		ResourceCheckSettings settings;
		ResourceChecker checker(settings);
		
		ResourceCheckResult result = checker.checkProject(dataFile);
		
		QVERIFY(!result.hasMissingResources());
		QCOMPARE(result.missingCount, 0);
	}

	void testDisabledChecker()
	{
		ResourceCheckSettings settings;
		settings.enabled = false;
		
		ResourceChecker checker(settings);
		DataFile dataFile(DataFile::Type::SongProject);
		
		ResourceCheckResult result = checker.checkProject(dataFile);
		
		QVERIFY(!result.hasMissingResources());
		QCOMPARE(result.totalResourcesChecked, 0);
	}
};

} // namespace lmms

QTEST_GUILESS_MAIN(lmms::ResourceCheckerTest)
#include "ResourceCheckerTest.moc"
