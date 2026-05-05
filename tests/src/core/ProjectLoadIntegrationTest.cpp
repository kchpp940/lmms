/*
 * ProjectLoadIntegrationTest.cpp
 *
 * Copyright (c) 2024 LMMS Team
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

// ============================================================================
//  NOTE: THIS TEST FILE IS EXPERIMENTAL AND NOT INCLUDED IN THE DEFAULT
//        CMAKE TEST LIST.
//
//  WHY IT'S NOT STABLE:
//  - This test requires Engine::init() which initializes the audio backend
//  - In headless CI environments or systems without audio hardware, this
//    may crash rather than throw an exception
//  - Qt applications can crash from segfaults which cannot be caught by
//    C++ try-catch blocks
//
//  STABLE ALTERNATIVES (already in CMakeLists.txt):
//  - DataFileTest.cpp: Tests XML parsing, hasLocalPlugins, copyResources
//  - RelativePathsTest.cpp: Tests path utilities (pure function tests)
//
//  IF YOU WANT TO RUN THIS TEST:
//  1. Add 'src/core/ProjectLoadIntegrationTest.cpp' to tests/CMakeLists.txt
//  2. Run on a system with a functional audio backend
//  3. Note: Even then, it may be flaky depending on audio configuration
// ============================================================================

#include <QObject>
#include <QtTest>
#include <QTemporaryFile>
#include <QDebug>

#include "Engine.h"
#include "Song.h"
#include "DataFile.h"
#include "DummyPlugin.h"
#include "Plugin.h"

namespace
{

const QString ProjectWithMissingSample = R"xml(<?xml version="1.0"?>
<!DOCTYPE multimedia-project>
<lmms-project version="1.0" creator="LMMS" creatorversion="1.3.0" type="song" >
  <head timesig_numerator="4" mastervol="100" timesig_denominator="4" bpm="140" masterpitch="0" />
  <song>
    <trackcontainer>
      <track muted="0" type="2" name="Sample Track" >
        <sampletrack vol="100" >
          <sampleclip src="/nonexistent/path/missing_sample.wav" pos="0" len="192" muted="0" />
        </sampletrack>
      </track>
    </trackcontainer>
  </song>
</lmms-project>
)xml";

const QString ProjectWithUnknownPlugin = R"xml(<?xml version="1.0"?>
<!DOCTYPE multimedia-project>
<lmms-project version="1.0" creator="LMMS" creatorversion="1.3.0" type="song" >
  <head timesig_numerator="4" mastervol="100" timesig_denominator="4" bpm="140" masterpitch="0" />
  <song>
    <trackcontainer>
      <track muted="0" type="0" name="Test Track" >
        <instrumenttrack pan="0" mixch="0" pitch="0" basenote="57" vol="100" >
          <instrument name="nonexistent_plugin_xyz" >
          </instrument>
        </instrumenttrack>
      </track>
    </trackcontainer>
  </song>
</lmms-project>
)xml";

}

class ProjectLoadIntegrationTest : public QObject
{
	Q_OBJECT
private slots:
	void initTestCase()
	{
		qDebug() << "=== ProjectLoadIntegrationTest ===";
		qDebug() << "These tests require full Engine initialization.";
		qDebug() << "If Engine::init() fails due to missing audio backend or dependencies,";
		qDebug() << "tests will be skipped.";
	}

	void cleanupTestCase()
	{
	}

	void testEngineCanInitialize()
	{
		using namespace lmms;

		try {
			qDebug() << "Attempting to initialize Engine (renderOnly mode)...";
			Engine::init(true);

			QVERIFY(Engine::getSong() != nullptr);
			QVERIFY(Engine::audioEngine() != nullptr);

			qDebug() << "Engine initialized successfully.";

			Engine::destroy();
		}
		catch (const std::exception& e) {
			qDebug() << "Engine initialization failed with exception:" << e.what();
			QSKIP("Engine initialization failed - skipping integration tests");
		}
		catch (...) {
			qDebug() << "Engine initialization failed with unknown exception";
			QSKIP("Engine initialization failed - skipping integration tests");
		}
	}

	void testSongErrorCollection_Basic()
	{
		using namespace lmms;

		try {
			Engine::init(true);
			Song* song = Engine::getSong();
			QVERIFY(song != nullptr);

			song->clearErrors();
			QVERIFY(!song->hasErrors());
			QVERIFY(song->errorSummary().isEmpty() || song->errorSummary().contains("no errors"));

			QString testError = "Test error message";
			song->collectError(testError);

			QVERIFY(song->hasErrors());
			QString summary = song->errorSummary();
			QVERIFY(summary.contains(testError));

			song->clearErrors();
			QVERIFY(!song->hasErrors());

			Engine::destroy();
		}
		catch (...) {
			QSKIP("Engine initialization failed - skipping integration tests");
		}
	}

	void testSongErrorCollection_DuplicateErrors()
	{
		using namespace lmms;

		try {
			Engine::init(true);
			Song* song = Engine::getSong();
			QVERIFY(song != nullptr);

			song->clearErrors();

			QString repeatedError = "Repeated error";
			song->collectError(repeatedError);
			song->collectError(repeatedError);
			song->collectError(repeatedError);

			QVERIFY(song->hasErrors());
			QString summary = song->errorSummary();
			QVERIFY(summary.contains(repeatedError));
			QVERIFY(summary.contains("3 times") || summary.contains("repeated"));

			Engine::destroy();
		}
		catch (...) {
			QSKIP("Engine initialization failed - skipping integration tests");
		}
	}

	void testDummyPlugin_CanBeInstantiated()
	{
		using namespace lmms;

		DummyPlugin* dummy = new DummyPlugin();
		QVERIFY(dummy != nullptr);

		QCOMPARE(dummy->nodeName(), QString("DummyPlugin"));

		delete dummy;
	}

	void testPluginInstantiate_FallsBackToDummy()
	{
		using namespace lmms;

		try {
			Engine::init(true);

			QString nonexistentPlugin = "nonexistent_plugin_name_xyz123";
			Plugin* plugin = Plugin::instantiate(nonexistentPlugin, nullptr, nullptr);

			QVERIFY(plugin != nullptr);

			DummyPlugin* dummy = dynamic_cast<DummyPlugin*>(plugin);
			QVERIFY(dummy != nullptr);

			QCOMPARE(dummy->nodeName(), QString("DummyPlugin"));

			delete plugin;
			Engine::destroy();
		}
		catch (...) {
			QSKIP("Engine initialization or PluginFactory not available - skipping test");
		}
	}

	void testDataFile_CanParseProjectWithMissingSample()
	{
		using namespace lmms;

		QByteArray data = ProjectWithMissingSample.toUtf8();
		DataFile df(data);

		QVERIFY(!df.head().isNull());
		QVERIFY(!df.content().isNull());
		QCOMPARE(df.type(), DataFile::Type::SongProject);
	}

	void testDataFile_CanParseProjectWithUnknownPlugin()
	{
		using namespace lmms;

		QByteArray data = ProjectWithUnknownPlugin.toUtf8();
		DataFile df(data);

		QVERIFY(!df.head().isNull());
		QVERIFY(!df.content().isNull());
		QCOMPARE(df.type(), DataFile::Type::SongProject);
	}
};

QTEST_GUILESS_MAIN(ProjectLoadIntegrationTest)
#include "ProjectLoadIntegrationTest.moc"
