/*
 * ResourceResolver.cpp - unified resource path resolution and existence checking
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
 *
 */

#include "ResourceResolver.h"

#include <QFileInfo>
#include <QCoreApplication>
#include <QDebug>

#include "PathUtil.h"
#include "Engine.h"
#include "Song.h"

namespace lmms
{

ResourceResolver::ResourceResolver(IErrorCollector* errorCollector)
	: m_errorCollector(errorCollector)
{
}

void ResourceResolver::setErrorCollector(IErrorCollector* errorCollector)
{
	m_errorCollector = errorCollector;
}

IErrorCollector* ResourceResolver::getErrorCollector() const
{
	if (m_errorCollector)
	{
		return m_errorCollector;
	}
	return Engine::getSong();
}

ResourceResolver::ResolveResult ResourceResolver::resolveSample(
	const QString& path,
	const QString& errorContext)
{
	auto result = resolvePath(path);
	if (!result)
	{
		result.errorMessage = QString("%1: %2").arg(errorContext, path);
		collectErrorIfNeeded(result.errorMessage);
	}
	return result;
}

ResourceResolver::ResolveResult ResourceResolver::resolvePluginResource(
	const QString& path,
	const QString& errorContext)
{
	return resolveSample(path, errorContext);
}

ResourceResolver::ResolveResult ResourceResolver::resolvePath(const QString& path)
{
	if (path.isEmpty())
	{
		return createResult(ResolveStatus::InvalidPath, path, QString(),
			QCoreApplication::translate("ResourceResolver", "Empty path"));
	}

	bool pathError = false;
	QString absolutePath = toAbsolute(path, &pathError);

	if (pathError)
	{
		return createResult(ResolveStatus::InvalidPath, path, absolutePath,
			QCoreApplication::translate("ResourceResolver", "Failed to resolve path: %1").arg(path));
	}

	if (!exists(absolutePath))
	{
		return createResult(ResolveStatus::NotFound, path, absolutePath,
			QCoreApplication::translate("ResourceResolver", "File not found: %1").arg(absolutePath));
	}

	return createResult(ResolveStatus::Success, path, absolutePath);
}

QString ResourceResolver::toAbsolute(const QString& path, bool* error)
{
	return PathUtil::toAbsolute(path, error);
}

bool ResourceResolver::exists(const QString& absolutePath)
{
	return QFileInfo::exists(absolutePath);
}

QFileInfo ResourceResolver::fileInfo(const QString& absolutePath)
{
	return QFileInfo(absolutePath);
}

void ResourceResolver::collectErrorIfNeeded(const QString& message)
{
	if (IErrorCollector* ec = getErrorCollector())
	{
		ec->collectError(message);
	}
	else
	{
		qWarning() << "ResourceResolver error (no collector available):" << message;
	}
}

ResourceResolver::ResolveResult ResourceResolver::createResult(
	ResolveStatus status,
	const QString& originalPath,
	const QString& absolutePath,
	const QString& errorMessage)
{
	ResolveResult result;
	result.status = status;
	result.originalPath = originalPath;
	result.absolutePath = absolutePath;
	result.errorMessage = errorMessage;
	return result;
}

ResourceResolver& ResourceResolver::instance()
{
	static ResourceResolver s_instance;
	return s_instance;
}

bool ResourceResolver::checkSampleExistsAndCollectError(
	const QString& path,
	const QString& errorContext)
{
	auto result = instance().resolveSample(path, errorContext);
	return static_cast<bool>(result);
}

} // namespace lmms
