/*
 * RelativePathsTest.cpp
 *
 * Copyright (c) 2017 Tres Finocchiaro <tres/dot/finocchiaro/at/gmail.com>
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

#include "ConfigManager.h"
#include "PathUtil.h"

class RelativePathsTest : public QObject
{
	Q_OBJECT
private slots:
	void PathUtilComparisonTests()
	{
		using namespace lmms;

		QFileInfo fi(ConfigManager::inst()->factorySamplesDir() + "/drums/kick01.ogg");
		QVERIFY(fi.exists());

		QString absPath = fi.absoluteFilePath();
		QString oldRelPath = "drums/kick01.ogg";
		QString relPath = PathUtil::basePrefix(PathUtil::Base::FactorySample) + "drums/kick01.ogg";
		QString fuzPath = absPath;
		fuzPath.replace(relPath, "drums/.///kick01.ogg");

		//Test nicely formatted paths
		QCOMPARE(PathUtil::toShortestRelative(absPath), relPath);
		QCOMPARE(PathUtil::toAbsolute(relPath), absPath);

		//Test upgrading old paths
		QCOMPARE(PathUtil::toShortestRelative(oldRelPath), relPath);
		QCOMPARE(PathUtil::toAbsolute(oldRelPath), absPath);

		//Test weird but valid paths
		QCOMPARE(PathUtil::toShortestRelative(fuzPath), relPath);
		QCOMPARE(PathUtil::toAbsolute(fuzPath), absPath);

		//Empty paths should stay empty
		QString empty = QString("");
		QCOMPARE(PathUtil::stripPrefix(""), empty);
		QCOMPARE(PathUtil::cleanName(""), empty);
		QCOMPARE(PathUtil::toAbsolute(""), empty);
		QCOMPARE(PathUtil::toShortestRelative(""), empty);
	}

	void testBasePrefix()
	{
		using namespace lmms::PathUtil;

		QCOMPARE(basePrefix(Base::Absolute), QString(""));
		QCOMPARE(basePrefix(Base::ProjectDir), QString("userprojects:"));
		QCOMPARE(basePrefix(Base::FactoryProjects), QString("factoryprojects:"));
		QCOMPARE(basePrefix(Base::FactorySample), QString("factorysample:"));
		QCOMPARE(basePrefix(Base::UserSample), QString("usersample:"));
		QCOMPARE(basePrefix(Base::UserVST), QString("uservst:"));
		QCOMPARE(basePrefix(Base::Preset), QString("preset:"));
		QCOMPARE(basePrefix(Base::FactoryPresets), QString("factorypreset:"));
		QCOMPARE(basePrefix(Base::UserLADSPA), QString("userladspa:"));
		QCOMPARE(basePrefix(Base::DefaultLADSPA), QString("defaultladspa:"));
		QCOMPARE(basePrefix(Base::UserSoundfont), QString("usersoundfont:"));
		QCOMPARE(basePrefix(Base::DefaultSoundfont), QString("defaultsoundfont:"));
		QCOMPARE(basePrefix(Base::UserGIG), QString("usergig:"));
		QCOMPARE(basePrefix(Base::DefaultGIG), QString("defaultgig:"));
		QCOMPARE(basePrefix(Base::LocalDir), QString("local:"));
	}

	void testBaseLookup()
	{
		using namespace lmms::PathUtil;

		QCOMPARE(baseLookup(""), Base::Absolute);
		QCOMPARE(baseLookup("/absolute/path"), Base::Absolute);
		QCOMPARE(baseLookup("C:\\Windows\\Path"), Base::Absolute);
		QCOMPARE(baseLookup("factorysample:drums/kick.ogg"), Base::FactorySample);
		QCOMPARE(baseLookup("usersample:custom.wav"), Base::UserSample);
		QCOMPARE(baseLookup("local:resources/audio.ogg"), Base::LocalDir);
		QCOMPARE(baseLookup("uservst:plugins/MyPlugin.dll"), Base::UserVST);
		QCOMPARE(baseLookup("preset:MyPreset.xpf"), Base::Preset);
		QCOMPARE(baseLookup("userprojects:MySong.mmp"), Base::ProjectDir);
	}

	void testBaseLookup_CaseInsensitive()
	{
		using namespace lmms::PathUtil;

		QCOMPARE(baseLookup("FACTORYSAMPLE:drums/kick.ogg"), Base::FactorySample);
		QCOMPARE(baseLookup("Local:resources/audio.ogg"), Base::LocalDir);
		QCOMPARE(baseLookup("USERSample:custom.wav"), Base::UserSample);
	}

	void testStripPrefix()
	{
		using namespace lmms::PathUtil;

		QCOMPARE(stripPrefix(""), QString(""));
		QCOMPARE(stripPrefix("factorysample:drums/kick.ogg"), QString("drums/kick.ogg"));
		QCOMPARE(stripPrefix("local:resources/audio.ogg"), QString("resources/audio.ogg"));
		QCOMPARE(stripPrefix("/absolute/path"), QString("/absolute/path"));
		QCOMPARE(stripPrefix("no_prefix/relative/path"), QString("no_prefix/relative/path"));
	}

	void testSerializePath()
	{
		using namespace lmms::PathUtil;

		QCOMPARE(serializePath(""), QString(""));
		QCOMPARE(serializePath("C:\\Windows\\Path\\File.ogg"), QString("C:/Windows/Path/File.ogg"));
		QCOMPARE(serializePath("\\path\\to\\file"), QString("/path/to/file"));
		QCOMPARE(serializePath("forward/slashes/okay"), QString("forward/slashes/okay"));
		QCOMPARE(serializePath("mixed\\\\slashes/here"), QString("mixed//slashes/here"));
	}

	void testCleanName()
	{
		using namespace lmms::PathUtil;

		QCOMPARE(cleanName(""), QString(""));
		QCOMPARE(cleanName("/path/to/audio.ogg"), QString("audio"));
		QCOMPARE(cleanName("factorysample:drums/kick01.ogg"), QString("kick01"));
		QCOMPARE(cleanName("C:\\Users\\Name\\audio.wav"), QString("audio"));
		QCOMPARE(cleanName("no_extension"), QString("no_extension"));
		QCOMPARE(cleanName("path/to/file.with.multiple.dots.ogg"), QString("file.with.multiple.dots"));
	}

	void testEmptyPathEdgeCases()
	{
		using namespace lmms::PathUtil;

		QCOMPARE(stripPrefix(""), QString(""));
		QCOMPARE(cleanName(""), QString(""));
		QCOMPARE(serializePath(""), QString(""));
		QCOMPARE(baseLookup(""), Base::Absolute);
		QCOMPARE(basePrefix(Base::Absolute), QString(""));
	}

	void testPathWithOnlyPrefix()
	{
		using namespace lmms::PathUtil;

		QCOMPARE(stripPrefix("local:"), QString(""));
		QCOMPARE(stripPrefix("factorysample:"), QString(""));
		QCOMPARE(baseLookup("local:"), Base::LocalDir);
		QCOMPARE(baseLookup("factorysample:"), Base::FactorySample);
	}

	void testUnrecognizedPrefixTreatedAsAbsolute()
	{
		using namespace lmms::PathUtil;

		QCOMPARE(baseLookup("unknownprefix:something"), Base::Absolute);
		QCOMPARE(baseLookup("invalid:path"), Base::Absolute);
		QCOMPARE(stripPrefix("unknownprefix:something"), QString("unknownprefix:something"));
	}
};

QTEST_GUILESS_MAIN(RelativePathsTest)
#include "RelativePathsTest.moc"
