/*
 * DataFileTest.cpp
 *
 * Copyright (c) 2025 LMMS Team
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
 */

#include <QObject>
#include <QtTest>

#include "DataFile.h"

class DataFileTest : public QObject
{
	Q_OBJECT
private slots:

	void testInvalidXmlParsing()
	{
		using namespace lmms;

		QByteArray invalidXml = "<lmms-project><invalid";
		DataFile df(invalidXml);

		QCOMPARE(df.type(), DataFile::Type::Unknown);
		QVERIFY(df.content().isNull());
	}

	void testEmptyDataParsing()
	{
		using namespace lmms;

		QByteArray emptyData;
		DataFile df(emptyData);

		QCOMPARE(df.type(), DataFile::Type::Unknown);
	}

	void testMalformedXmlAttributes()
	{
		using namespace lmms;

		QByteArray malformedXml =
			"<?xml version=\"1.0\"?>"
			"<lmms-project version=\"invalid\" type=\"song\" creator=\"LMMS\">"
			"<head/>"
			"<song/>"
			"</lmms-project>";
		DataFile df(malformedXml);

		QCOMPARE(df.type(), DataFile::Type::SongProject);
	}

	void testHasLocalPlugins_WhitelistedElements()
	{
		using namespace lmms;

		QByteArray xmlWithSampleClip =
			"<?xml version=\"1.0\"?>"
			"<lmms-project version=\"38\" type=\"song\" creator=\"LMMS\">"
			"<head/>"
			"<song>"
			"<sampleclip src=\"local:resources/test.ogg\"/>"
			"<audiofileprocessor src=\"local:resources/audio.wav\"/>"
			"</song>"
			"</lmms-project>";
		DataFile df(xmlWithSampleClip);

		QVERIFY(!df.hasLocalPlugins());
	}

	void testHasLocalPlugins_MaliciousPlugin()
	{
		using namespace lmms;

		QByteArray xmlWithMaliciousPlugin =
			"<?xml version=\"1.0\"?>"
			"<lmms-project version=\"38\" type=\"song\" creator=\"LMMS\">"
			"<head/>"
			"<song>"
			"<effect name=\"ladspaeffect\">"
			"<key file=\"local:malicious.so\"/>"
			"</effect>"
			"</song>"
			"</lmms-project>";
		DataFile df(xmlWithMaliciousPlugin);

		QVERIFY(df.hasLocalPlugins());
	}

	void testHasLocalPlugins_MaliciousVst()
	{
		using namespace lmms;

		QByteArray xmlWithLocalVst =
			"<?xml version=\"1.0\"?>"
			"<lmms-project version=\"38\" type=\"song\" creator=\"LMMS\">"
			"<head/>"
			"<song>"
			"<instrument name=\"vestige\">"
			"<vestige plugin=\"local:evil.dll\"/>"
			"</instrument>"
			"</song>"
			"</lmms-project>";
		DataFile df(xmlWithLocalVst);

		QVERIFY(df.hasLocalPlugins());
	}

	void testHasLocalPlugins_NestedMaliciousElement()
	{
		using namespace lmms;

		QByteArray xmlWithNestedLocal =
			"<?xml version=\"1.0\"?>"
			"<lmms-project version=\"38\" type=\"song\" creator=\"LMMS\">"
			"<head/>"
			"<song>"
			"<sampleclip src=\"factorysample:drums/kick.ogg\">"
			"<effect name=\"vestige\">"
			"<vestige plugin=\"local:nested_evil.dll\"/>"
			"</effect>"
			"</sampleclip>"
			"</song>"
			"</lmms-project>";
		DataFile df(xmlWithNestedLocal);

		QVERIFY(df.hasLocalPlugins());
	}

	void testHasLocalPlugins_CaseInsensitive()
	{
		using namespace lmms;

		QByteArray xmlWithCaseVariant =
			"<?xml version=\"1.0\"?>"
			"<lmms-project version=\"38\" type=\"song\" creator=\"LMMS\">"
			"<head/>"
			"<song>"
			"<instrument name=\"vestige\">"
			"<vestige plugin=\"LOCAL:CaseInsensitive.dll\"/>"
			"</instrument>"
			"</song>"
			"</lmms-project>";
		DataFile df(xmlWithCaseVariant);

		QVERIFY(df.hasLocalPlugins());
	}

	void testHasLocalPlugins_NoLocalPaths()
	{
		using namespace lmms;

		QByteArray xmlWithNoLocalPaths =
			"<?xml version=\"1.0\"?>"
			"<lmms-project version=\"38\" type=\"song\" creator=\"LMMS\">"
			"<head/>"
			"<song>"
			"<sampleclip src=\"factorysample:drums/kick.ogg\"/>"
			"<audiofileprocessor src=\"usersample:custom.wav\"/>"
			"<instrument name=\"tripleoscillator\"/>"
			"</song>"
			"</lmms-project>";
		DataFile df(xmlWithNoLocalPaths);

		QVERIFY(!df.hasLocalPlugins());
	}

	void testValidProjectStructure()
	{
		using namespace lmms;

		QByteArray validXml =
			"<?xml version=\"1.0\"?>"
			"<lmms-project version=\"38\" type=\"song\" creator=\"LMMS\" creatorversion=\"1.3.0\">"
			"<head timesig_numerator=\"4\" timesig_denominator=\"4\" mastervol=\"100\"/>"
			"<song>"
			"<trackcontainer/>"
			"</song>"
			"</lmms-project>";
		DataFile df(validXml);

		QCOMPARE(df.type(), DataFile::Type::SongProject);
		QVERIFY(!df.content().isNull());
		QVERIFY(!df.head().isNull());
	}
};

QTEST_GUILESS_MAIN(DataFileTest)
#include "DataFileTest.moc"
