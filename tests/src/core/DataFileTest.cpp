/*
 * DataFileTest.cpp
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

#include <QObject>
#include <QtTest>
#include <QTemporaryDir>
#include <QDir>
#include <QFileInfo>

#include "DataFile.h"

namespace
{

const QString ValidProjectHeader = R"xml(<?xml version="1.0"?>
<!DOCTYPE multimedia-project>
<lmms-project version="1.0" creator="LMMS" creatorversion="1.3.0" type="song" >
  <head timesig_numerator="4" mastervol="100" timesig_denominator="4" bpm="140" masterpitch="0" />
  <song>
  </song>
</lmms-project>
)xml";

const QString ProjectWithLocalPlugin = R"xml(<?xml version="1.0"?>
<!DOCTYPE multimedia-project>
<lmms-project version="1.0" creator="LMMS" creatorversion="1.3.0" type="song" >
  <head timesig_numerator="4" mastervol="100" timesig_denominator="4" bpm="140" masterpitch="0" />
  <song>
    <trackcontainer>
      <track muted="0" type="0" name="Test Track" >
        <instrumenttrack pan="0" mixch="0" pitch="0" basenote="57" vol="100" >
          <instrument name="someplugin" file="local:malicious.dll" >
          </instrument>
        </instrumenttrack>
      </track>
    </trackcontainer>
  </song>
</lmms-project>
)xml";

const QString ProjectWithAllowedLocalSample = R"xml(<?xml version="1.0"?>
<!DOCTYPE multimedia-project>
<lmms-project version="1.0" creator="LMMS" creatorversion="1.3.0" type="song" >
  <head timesig_numerator="4" mastervol="100" timesig_denominator="4" bpm="140" masterpitch="0" />
  <song>
    <trackcontainer>
      <track muted="0" type="2" name="Sample Track" >
        <sampletrack vol="100" >
          <sampleclip src="local:resources/sample.wav" pos="0" len="192" muted="0" />
        </sampletrack>
      </track>
    </trackcontainer>
  </song>
</lmms-project>
)xml";

const QString ProjectWithAudioFileProcessor = R"xml(<?xml version="1.0"?>
<!DOCTYPE multimedia-project>
<lmms-project version="1.0" creator="LMMS" creatorversion="1.3.0" type="song" >
  <head timesig_numerator="4" mastervol="100" timesig_denominator="4" bpm="140" masterpitch="0" />
  <song>
    <trackcontainer>
      <track muted="0" type="0" name="Test Track" >
        <instrumenttrack pan="0" mixch="0" pitch="0" basenote="57" vol="100" >
          <instrument name="audiofileprocessor" >
            <audiofileprocessor src="local:resources/sample.wav" />
          </instrument>
        </instrumenttrack>
      </track>
    </trackcontainer>
  </song>
</lmms-project>
)xml";

}

class DataFileTest : public QObject
{
	Q_OBJECT
private slots:
	void initTestCase()
	{
	}

	void cleanupTestCase()
	{
	}

	void testValidProjectLoadsSuccessfully()
	{
		using namespace lmms;

		QByteArray data = ValidProjectHeader.toUtf8();
		DataFile df(data);

		QVERIFY(!df.head().isNull());
		QVERIFY(!df.content().isNull());
		QCOMPARE(df.type(), DataFile::Type::SongProject);
	}

	void testInvalidXmlDoesNotCrash()
	{
		using namespace lmms;

		QByteArray invalidData = "This is not valid XML";
		DataFile df(invalidData);

		QVERIFY(df.head().isNull());
	}

	void testHasLocalPlugins_DetectsMaliciousLocalPaths()
	{
		using namespace lmms;

		QByteArray data = ProjectWithLocalPlugin.toUtf8();
		DataFile df(data);

		QVERIFY(!df.head().isNull());
		QVERIFY(df.hasLocalPlugins());
	}

	void testHasLocalPlugins_AllowsSampleClipLocalPaths()
	{
		using namespace lmms;

		QByteArray data = ProjectWithAllowedLocalSample.toUtf8();
		DataFile df(data);

		QVERIFY(!df.head().isNull());
		QVERIFY(!df.hasLocalPlugins());
	}

	void testHasLocalPlugins_AllowsAudioFileProcessorLocalPaths()
	{
		using namespace lmms;

		QByteArray data = ProjectWithAudioFileProcessor.toUtf8();
		DataFile df(data);

		QVERIFY(!df.head().isNull());
		QVERIFY(!df.hasLocalPlugins());
	}

	void testHasLocalPlugins_CaseInsensitiveDetection()
	{
		using namespace lmms;

		QString projectWithUpperCaseLocal = R"xml(<?xml version="1.0"?>
<!DOCTYPE multimedia-project>
<lmms-project version="1.0" creator="LMMS" creatorversion="1.3.0" type="song" >
  <head timesig_numerator="4" mastervol="100" timesig_denominator="4" bpm="140" masterpitch="0" />
  <song>
    <trackcontainer>
      <track muted="0" type="0" name="Test Track" >
        <instrumenttrack pan="0" mixch="0" pitch="0" basenote="57" vol="100" >
          <instrument name="someplugin" file="LOCAL:malicious.dll" >
          </instrument>
        </instrumenttrack>
      </track>
    </trackcontainer>
  </song>
</lmms-project>
)xml";

		QByteArray data = projectWithUpperCaseLocal.toUtf8();
		DataFile df(data);

		QVERIFY(!df.head().isNull());
		QVERIFY(df.hasLocalPlugins());
	}

	void testHasLocalPlugins_RecursiveDetection()
	{
		using namespace lmms;

		QString projectWithNestedLocalPlugin = R"xml(<?xml version="1.0"?>
<!DOCTYPE multimedia-project>
<lmms-project version="1.0" creator="LMMS" creatorversion="1.3.0" type="song" >
  <head timesig_numerator="4" mastervol="100" timesig_denominator="4" bpm="140" masterpitch="0" />
  <song>
    <trackcontainer>
      <track muted="0" type="0" name="Test Track" >
        <instrumenttrack pan="0" mixch="0" pitch="0" basenote="57" vol="100" >
          <fxchain numofeffects="1" enabled="1" >
            <effect name="ladspaeffect" >
              <key>
                <attribute name="plugin" value="someeffect" />
                <attribute name="file" value="local:malicious.so" />
              </key>
            </effect>
          </fxchain>
        </instrumenttrack>
      </track>
    </trackcontainer>
  </song>
</lmms-project>
)xml";

		QByteArray data = projectWithNestedLocalPlugin.toUtf8();
		DataFile df(data);

		QVERIFY(!df.head().isNull());
		QVERIFY(df.hasLocalPlugins());
	}

	void testCopyResources_FailsOnNonExistentFile()
	{
		using namespace lmms;

		QTemporaryDir tempDir;
		QVERIFY(tempDir.isValid());

		QString resourcesDir = tempDir.filePath("resources");
		QDir().mkdir(resourcesDir);

		QString projectWithNonExistentSample = R"xml(<?xml version="1.0"?>
<!DOCTYPE multimedia-project>
<lmms-project version="1.0" creator="LMMS" creatorversion="1.3.0" type="song" >
  <head timesig_numerator="4" mastervol="100" timesig_denominator="4" bpm="140" masterpitch="0" />
  <song>
    <trackcontainer>
      <track muted="0" type="2" name="Sample Track" >
        <sampletrack vol="100" >
          <sampleclip src="/nonexistent/path/sample.wav" pos="0" len="192" muted="0" />
        </sampletrack>
      </track>
    </trackcontainer>
  </song>
</lmms-project>
)xml";

		QByteArray data = projectWithNonExistentSample.toUtf8();
		DataFile df(data);

		QVERIFY(!df.head().isNull());
		QVERIFY(!df.copyResources(resourcesDir));
	}

	void testProjectTypeDetection()
	{
		using namespace lmms;

		QByteArray data = ValidProjectHeader.toUtf8();
		DataFile df(data);

		QCOMPARE(df.type(), DataFile::Type::SongProject);
	}

	void testEmptyDataFile()
	{
		using namespace lmms;

		QByteArray emptyData;
		DataFile df(emptyData);

		QVERIFY(df.head().isNull());
	}
};

QTEST_GUILESS_MAIN(DataFileTest)
#include "DataFileTest.moc"
