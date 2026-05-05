/*
 * DataFileTest.cpp
 *
 * Copyright (c) 2026 LMMS Team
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
 *
 * Unit tests for DataFile that don't require:
 * - ConfigManager initialization
 * - Engine or GUI
 * - Plugin scanning
 * - Audio backend
 *
 * Tests covered:
 * - XML parsing failure
 * - hasLocalPlugins (local: security interception and whitelist)
 * - copyResources failure semantics (missing resources)
 */

#include <QObject>
#include <QtTest>
#include <QTemporaryDir>

#include "DataFile.h"
#include "PathUtil.h"

class DataFileTest : public QObject
{
	Q_OBJECT
private slots:
	void XmlParsingFailure_InvalidXml()
	{
		using namespace lmms;

		QByteArray invalidXml = "invalid xml <root> <<< ";
		DataFile df(invalidXml);

		QVERIFY(df.content().isNull());
		QVERIFY(df.head().isNull());
		QCOMPARE(df.type(), DataFile::Type::Unknown);
	}

	void XmlParsingFailure_EmptyData()
	{
		using namespace lmms;

		QByteArray emptyData;
		DataFile df(emptyData);

		QVERIFY(df.content().isNull());
		QVERIFY(df.head().isNull());
	}

	void XmlParsingFailure_MalformedStructure()
	{
		using namespace lmms;

		QByteArray malformedXml = R"(<?xml version="1.0"?>
			<lmms-project version="1.0" type="song">
			<head>
		)";
		DataFile df(malformedXml);

		QVERIFY(df.content().isNull());
		QVERIFY(df.head().isNull());
	}

	void HasLocalPlugins_NoLocalPaths_ReturnsFalse()
	{
		using namespace lmms;

		QByteArray xml = R"(<?xml version="1.0"?>
			<lmms-project version="1.0" type="song">
			<head/>
			<song>
				<trackcontainer>
					<track type="0">
						<instrumenttrack>
							<instrument name="tripleoscillator"/>
						</instrumenttrack>
					</track>
				</trackcontainer>
			</song>
			</lmms-project>
		)";

		DataFile df(xml);
		QVERIFY(!df.content().isNull());
		QCOMPARE(df.hasLocalPlugins(), false);
	}

	void HasLocalPlugins_WhitelistedSampleClip_ReturnsFalse()
	{
		using namespace lmms;

		QByteArray xml = R"(<?xml version="1.0"?>
			<lmms-project version="1.0" type="song">
			<head/>
			<song>
				<trackcontainer>
					<track type="2">
						<sampletrack>
							<sampleclip src="local:resources/drums/kick.wav" pos="0" len="192"/>
						</sampletrack>
					</track>
				</trackcontainer>
			</song>
			</lmms-project>
		)";

		DataFile df(xml);
		QVERIFY(!df.content().isNull());

		QCOMPARE(df.hasLocalPlugins(), false);
	}

	void HasLocalPlugins_WhitelistedAudioFileProcessor_ReturnsFalse()
	{
		using namespace lmms;

		QByteArray xml = R"(<?xml version="1.0"?>
			<lmms-project version="1.0" type="song">
			<head/>
			<song>
				<trackcontainer>
					<track type="0">
						<instrumenttrack>
							<instrument name="audiofileprocessor">
								<audiofileprocessor src="local:resources/vocals.wav"/>
							</instrument>
						</instrumenttrack>
					</track>
				</trackcontainer>
			</song>
			</lmms-project>
		)";

		DataFile df(xml);
		QVERIFY(!df.content().isNull());

		QCOMPARE(df.hasLocalPlugins(), false);
	}

	void HasLocalPlugins_NonWhitelistedLocalPath_ReturnsTrue()
	{
		using namespace lmms;

		QByteArray xml = R"(<?xml version="1.0"?>
			<lmms-project version="1.0" type="song">
			<head/>
			<song>
				<trackcontainer>
					<track type="0">
						<instrumenttrack>
							<instrument name="vestige">
								<vestige plugin="local:plugins/malicious.dll"/>
							</instrument>
						</instrumenttrack>
					</track>
				</trackcontainer>
			</song>
			</lmms-project>
		)";

		DataFile df(xml);
		QVERIFY(!df.content().isNull());

		QCOMPARE(df.hasLocalPlugins(), true);
	}

	void HasLocalPlugins_LocalPathInEffect_ReturnsTrue()
	{
		using namespace lmms;

		QByteArray xml = R"(<?xml version="1.0"?>
			<lmms-project version="1.0" type="song">
			<head/>
			<song>
				<mixer>
					<mixerchannel num="1">
						<fxchain numofeffects="1" enabled="1">
							<effect name="ladspaeffect">
								<key>
									<attribute name="plugin" value="SomeEffect"/>
									<attribute name="file" value="local:plugins/custom.so"/>
								</key>
							</effect>
						</fxchain>
					</mixerchannel>
				</mixer>
			</song>
			</lmms-project>
		)";

		DataFile df(xml);
		QVERIFY(!df.content().isNull());

		QCOMPARE(df.hasLocalPlugins(), true);
	}

	void HasLocalPlugins_CaseInsensitiveLocalPrefix_ReturnsTrue()
	{
		using namespace lmms;

		QByteArray xml = R"(<?xml version="1.0"?>
			<lmms-project version="1.0" type="song">
			<head/>
			<song>
				<trackcontainer>
					<track type="0">
						<instrumenttrack>
							<instrument name="vestige">
								<vestige plugin="LOCAL:plugins/malicious.dll"/>
							</instrument>
						</instrumenttrack>
					</track>
				</trackcontainer>
			</song>
			</lmms-project>
		)";

		DataFile df(xml);
		QVERIFY(!df.content().isNull());

		QCOMPARE(df.hasLocalPlugins(), true);
	}

	void HasLocalPlugins_NestedLocalPath_ReturnsTrue()
	{
		using namespace lmms;

		QByteArray xml = R"(<?xml version="1.0"?>
			<lmms-project version="1.0" type="song">
			<head/>
			<song>
				<trackcontainer>
					<track type="0">
						<instrumenttrack>
							<instrument name="tripleoscillator">
								<tripleoscillator/>
							</instrument>
							<fxchain numofeffects="1" enabled="1">
								<effect name="ladspaeffect">
									<key>
										<attribute name="plugin" value="Effect"/>
										<attribute name="file" value="local:plugins/effect.so"/>
									</key>
								</effect>
							</fxchain>
						</instrumenttrack>
					</track>
				</trackcontainer>
			</song>
			</lmms-project>
		)";

		DataFile df(xml);
		QVERIFY(!df.content().isNull());

		QCOMPARE(df.hasLocalPlugins(), true);
	}

	void CopyResources_MissingResource_ReturnsFalse()
	{
		using namespace lmms;

		QByteArray xml = R"(<?xml version="1.0"?>
			<lmms-project version="1.0" type="song">
			<head/>
			<song>
				<trackcontainer>
					<track type="2">
						<sampletrack>
							<sampleclip src="/nonexistent/path/drums/kick.wav" pos="0" len="192"/>
						</sampletrack>
					</track>
				</trackcontainer>
			</song>
			</lmms-project>
		)";

		DataFile df(xml);
		QVERIFY(!df.content().isNull());

		QTemporaryDir tempDir;
		QString resourcesDir = tempDir.filePath("resources");

		QCOMPARE(df.copyResources(resourcesDir), false);
	}

	void CopyResources_MultipleResourcesFirstMissing_ReturnsFalse()
	{
		using namespace lmms;

		QByteArray xml = R"(<?xml version="1.0"?>
			<lmms-project version="1.0" type="song">
			<head/>
			<song>
				<trackcontainer>
					<track type="2">
						<sampletrack>
							<sampleclip src="/nonexistent/path/first.wav" pos="0" len="192"/>
							<sampleclip src="/nonexistent/path/second.wav" pos="192" len="192"/>
						</sampletrack>
					</track>
				</trackcontainer>
			</song>
			</lmms-project>
		)";

		DataFile df(xml);
		QVERIFY(!df.content().isNull());

		QTemporaryDir tempDir;
		QString resourcesDir = tempDir.filePath("resources");

		QCOMPARE(df.copyResources(resourcesDir), false);
	}

	void CopyResources_NoResources_ReturnsTrue()
	{
		using namespace lmms;

		QByteArray xml = R"(<?xml version="1.0"?>
			<lmms-project version="1.0" type="song">
		<head/>
			<song>
				<trackcontainer>
					<track type="0">
						<instrumenttrack>
							<instrument name="tripleoscillator">
								<tripleoscillator/>
							</instrument>
						</instrumenttrack>
					</track>
				</trackcontainer>
			</song>
			</lmms-project>
		)";

		DataFile df(xml);
		QVERIFY(!df.content().isNull());

		QTemporaryDir tempDir;
		QString resourcesDir = tempDir.filePath("resources");

		QCOMPARE(df.copyResources(resourcesDir), true);
	}

	void BasePrefixConsistency_ForLocalDir()
	{
		using namespace lmms;

		QCOMPARE(PathUtil::basePrefix(PathUtil::Base::LocalDir), QString("local:"));

		QByteArray xmlWithLocal = R"(<?xml version="1.0"?>
			<lmms-project version="1.0" type="song">
			<head/>
			<song>
				<trackcontainer>
					<track type="0">
						<instrumenttrack>
							<instrument name="vestige">
								<vestige plugin="local:plugins/test.dll"/>
							</instrument>
						</instrumenttrack>
					</track>
				</trackcontainer>
			</song>
			</lmms-project>
		)";

		DataFile df(xmlWithLocal);
		QVERIFY(!df.content().isNull());
		QCOMPARE(df.hasLocalPlugins(), true);
	}
};

QTEST_GUILESS_MAIN(DataFileTest)
#include "DataFileTest.moc"
