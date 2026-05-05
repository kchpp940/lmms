/*
 * ResourceResolver.h - unified resource path resolution and existence checking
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

#ifndef LMMS_RESOURCE_RESOLVER_H
#define LMMS_RESOURCE_RESOLVER_H

#include "lmms_export.h"

#include <QString>
#include <QFileInfo>

#include "ErrorCollector.h"

namespace lmms
{

namespace PathUtil { enum class Base; }

class LMMS_EXPORT ResourceResolver
{
public:
	enum class ResolveStatus
	{
		Success,
		NotFound,
		InvalidPath,
		NotAccessible
	};

	struct ResolveResult
	{
		ResolveStatus status;
		QString absolutePath;
		QString originalPath;
		QString errorMessage;

		explicit operator bool() const { return status == ResolveStatus::Success; }
	};

	explicit ResourceResolver(IErrorCollector* errorCollector = nullptr);

	void setErrorCollector(IErrorCollector* errorCollector);
	IErrorCollector* getErrorCollector() const;

	ResolveResult resolveSample(const QString& path,
		const QString& errorContext = QStringLiteral("Sample not found"));

	ResolveResult resolvePluginResource(const QString& path,
		const QString& errorContext = QStringLiteral("Resource not found"));

	ResolveResult resolvePath(const QString& path);

	static QString toAbsolute(const QString& path, bool* error = nullptr);
	static bool exists(const QString& absolutePath);
	static QFileInfo fileInfo(const QString& absolutePath);

	static ResourceResolver& instance();

	static bool checkSampleExistsAndCollectError(
		const QString& path,
		const QString& errorContext = QStringLiteral("Sample not found"));

private:
	IErrorCollector* m_errorCollector;

	void collectErrorIfNeeded(const QString& message);
	ResolveResult createResult(ResolveStatus status, const QString& originalPath,
		const QString& absolutePath = QString(), const QString& errorMessage = QString());
};

} // namespace lmms

#endif // LMMS_RESOURCE_RESOLVER_H
