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

	void testOldRelativeUpgrade_EmptyPath()
	{
		using namespace lmms;

		QString emptyPath = "";
		QString result = PathUtil::oldRelativeUpgrade(emptyPath);

		QCOMPARE(result, PathUtil::basePrefix(PathUtil::Base::Absolute));
	}

	void testBasePrefix_AllBases()
	{
		using namespace lmms;

		QCOMPARE(PathUtil::basePrefix(PathUtil::Base::Absolute), QString(""));
		QCOMPARE(PathUtil::basePrefix(PathUtil::Base::ProjectDir), QStringLiteral("userprojects:"));
		QCOMPARE(PathUtil::basePrefix(PathUtil::Base::FactoryProjects), QStringLiteral("factoryprojects:"));
		QCOMPARE(PathUtil::basePrefix(PathUtil::Base::FactorySample), QStringLiteral("factorysample:"));
		QCOMPARE(PathUtil::basePrefix(PathUtil::Base::UserSample), QStringLiteral("usersample:"));
		QCOMPARE(PathUtil::basePrefix(PathUtil::Base::UserVST), QStringLiteral("uservst:"));
		QCOMPARE(PathUtil::basePrefix(PathUtil::Base::Preset), QStringLiteral("preset:"));
		QCOMPARE(PathUtil::basePrefix(PathUtil::Base::FactoryPresets), QStringLiteral("factorypreset:"));
		QCOMPARE(PathUtil::basePrefix(PathUtil::Base::UserLADSPA), QStringLiteral("userladspa:"));
		QCOMPARE(PathUtil::basePrefix(PathUtil::Base::DefaultLADSPA), QStringLiteral("defaultladspa:"));
		QCOMPARE(PathUtil::basePrefix(PathUtil::Base::UserSoundfont), QStringLiteral("usersoundfont:"));
		QCOMPARE(PathUtil::basePrefix(PathUtil::Base::DefaultSoundfont), QStringLiteral("defaultsoundfont:"));
		QCOMPARE(PathUtil::basePrefix(PathUtil::Base::UserGIG), QStringLiteral("usergig:"));
		QCOMPARE(PathUtil::basePrefix(PathUtil::Base::DefaultGIG), QStringLiteral("defaultgig:"));
		QCOMPARE(PathUtil::basePrefix(PathUtil::Base::LocalDir), QStringLiteral("local:"));
	}

	void testBaseLookup_AbsolutePath()
	{
		using namespace lmms;

#ifdef LMMS_BUILD_WIN32
		QString absPath = "C:\\absolute\\path\\to\\file.wav";
#else
		QString absPath = "/absolute/path/to/file.wav";
#endif
		QCOMPARE(PathUtil::baseLookup(absPath), PathUtil::Base::Absolute);
	}

	void testBaseLookup_PrefixedPaths()
	{
		using namespace lmms;

		QCOMPARE(PathUtil::baseLookup("factorysample:drums/kick.wav"), PathUtil::Base::FactorySample);
		QCOMPARE(PathUtil::baseLookup("usersample:myrecording.wav"), PathUtil::Base::UserSample);
		QCOMPARE(PathUtil::baseLookup("local:resources/sample.wav"), PathUtil::Base::LocalDir);
		QCOMPARE(PathUtil::baseLookup("uservst:myplugin.dll"), PathUtil::Base::UserVST);
	}

	void testStripPrefix_PrefixedPath()
	{
		using namespace lmms;

		QString prefixed = "factorysample:drums/kick.wav";
		QString stripped = PathUtil::stripPrefix(prefixed);

		QCOMPARE(stripped, QString("drums/kick.wav"));
	}

	void testStripPrefix_NonPrefixedPath()
	{
		using namespace lmms;

		QString nonPrefixed = "drums/kick.wav";
		QString stripped = PathUtil::stripPrefix(nonPrefixed);

		QCOMPARE(stripped, nonPrefixed);
	}

	void testSerializePath_WindowsToUnix()
	{
		using namespace lmms;

		QString windowsPath = "path\\to\\file.wav";
		QString normalized = PathUtil::stripPrefix(windowsPath);

		QVERIFY(!normalized.contains("\\"));
		QVERIFY(normalized.contains("/"));
	}

	void testToAbsolute_AbsolutePathUnchanged()
	{
		using namespace lmms;

#ifdef LMMS_BUILD_WIN32
		QString absPath = "C:\\Windows\\system32\\drivers\\etc\\hosts";
#else
		QString absPath = "/etc/hosts";
#endif
		QString result = PathUtil::toAbsolute(absPath);

		QCOMPARE(result, absPath);
	}

	void testCleanName_ExtractsFilename()
	{
		using namespace lmms;

		QString prefixed = "factorysample:drums/kick01.ogg";
		QString name = PathUtil::cleanName(prefixed);

		QCOMPARE(name, QString("kick01"));
	}

	void testCleanName_EmptyPath()
	{
		using namespace lmms;

		QCOMPARE(PathUtil::cleanName(""), QString(""));
	}
};

QTEST_GUILESS_MAIN(RelativePathsTest)
#include "RelativePathsTest.moc"
