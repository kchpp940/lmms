/*
 * PathUtilTest.cpp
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
 * Unit tests for PathUtil pure functions that don't require:
 * - ConfigManager initialization
 * - File system access
 * - Engine or GUI
 */

#include <QObject>
#include <QtTest>

#include "PathUtil.h"

class PathUtilTest : public QObject
{
	Q_OBJECT
private slots:
	void BasePrefixTests()
	{
		using namespace lmms;

		QCOMPARE(PathUtil::basePrefix(PathUtil::Base::Absolute), QString(""));
		QCOMPARE(PathUtil::basePrefix(PathUtil::Base::ProjectDir), QString("userprojects:"));
		QCOMPARE(PathUtil::basePrefix(PathUtil::Base::FactoryProjects), QString("factoryprojects:"));
		QCOMPARE(PathUtil::basePrefix(PathUtil::Base::FactorySample), QString("factorysample:"));
		QCOMPARE(PathUtil::basePrefix(PathUtil::Base::UserSample), QString("usersample:"));
		QCOMPARE(PathUtil::basePrefix(PathUtil::Base::UserVST), QString("uservst:"));
		QCOMPARE(PathUtil::basePrefix(PathUtil::Base::Preset), QString("preset:"));
		QCOMPARE(PathUtil::basePrefix(PathUtil::Base::FactoryPresets), QString("factorypreset:"));
		QCOMPARE(PathUtil::basePrefix(PathUtil::Base::UserLADSPA), QString("userladspa:"));
		QCOMPARE(PathUtil::basePrefix(PathUtil::Base::DefaultLADSPA), QString("defaultladspa:"));
		QCOMPARE(PathUtil::basePrefix(PathUtil::Base::UserSoundfont), QString("usersoundfont:"));
		QCOMPARE(PathUtil::basePrefix(PathUtil::Base::DefaultSoundfont), QString("defaultsoundfont:"));
		QCOMPARE(PathUtil::basePrefix(PathUtil::Base::UserGIG), QString("usergig:"));
		QCOMPARE(PathUtil::basePrefix(PathUtil::Base::DefaultGIG), QString("defaultgig:"));
		QCOMPARE(PathUtil::basePrefix(PathUtil::Base::LocalDir), QString("local:"));
	}

	void BaseLookupTests()
	{
		using namespace lmms;

		QCOMPARE(PathUtil::baseLookup(""), PathUtil::Base::Absolute);
		QCOMPARE(PathUtil::baseLookup("/absolute/path"), PathUtil::Base::Absolute);
		QCOMPARE(PathUtil::baseLookup("relative/path"), PathUtil::Base::Absolute);

		QCOMPARE(PathUtil::baseLookup("userprojects:test.mmp"), PathUtil::Base::ProjectDir);
		QCOMPARE(PathUtil::baseLookup("factorysample:drums/kick.ogg"), PathUtil::Base::FactorySample);
		QCOMPARE(PathUtil::baseLookup("local:resources/sample.wav"), PathUtil::Base::LocalDir);
		QCOMPARE(PathUtil::baseLookup("usersample:myvocals.wav"), PathUtil::Base::UserSample);
	}

	void StripPrefixTests()
	{
		using namespace lmms;

		QCOMPARE(PathUtil::stripPrefix(""), QString(""));
		QCOMPARE(PathUtil::stripPrefix("/absolute/path"), QString("/absolute/path"));
		QCOMPARE(PathUtil::stripPrefix("factorysample:drums/kick.ogg"), QString("drums/kick.ogg"));
		QCOMPARE(PathUtil::stripPrefix("local:resources/sample.wav"), QString("resources/sample.wav"));
		QCOMPARE(PathUtil::stripPrefix("userprojects:song.mmp"), QString("song.mmp"));

		QCOMPARE(PathUtil::stripPrefix("factorysample:drums\\\\kick.ogg"), QString("drums/kick.ogg"));
	}

	void CleanNameTests()
	{
		using namespace lmms;

		QCOMPARE(PathUtil::cleanName(""), QString(""));
		QCOMPARE(PathUtil::cleanName("drums/kick.ogg"), QString("kick"));
		QCOMPARE(PathUtil::cleanName("factorysample:drums/kick.ogg"), QString("kick"));
		QCOMPARE(PathUtil::cleanName("local:resources/sample.wav"), QString("sample"));
		QCOMPARE(PathUtil::cleanName("/absolute/path/to/song.mmp"), QString("song"));

		QCOMPARE(PathUtil::cleanName("song.with.multiple.dots.mmpz"), QString("song.with.multiple.dots"));
	}

	void EmptyPathTests()
	{
		using namespace lmms;

		QString empty = QString("");

		QCOMPARE(PathUtil::stripPrefix(""), empty);
		QCOMPARE(PathUtil::cleanName(""), empty);

		QCOMPARE(PathUtil::baseLookup(""), PathUtil::Base::Absolute);
	}
};

QTEST_GUILESS_MAIN(PathUtilTest)
#include "PathUtilTest.moc"
