/*
 * ErrorCollector.h - interface for collecting errors during project loading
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

#ifndef LMMS_ERROR_COLLECTOR_H
#define LMMS_ERROR_COLLECTOR_H

#include "lmms_export.h"

#include <QString>

namespace lmms
{

class LMMS_EXPORT IErrorCollector
{
public:
	virtual ~IErrorCollector() = default;

	virtual void collectError(const QString& error) = 0;
	virtual bool hasErrors() const = 0;
	virtual void clearErrors() = 0;
	virtual QString errorSummary() const = 0;
};

} // namespace lmms

#endif // LMMS_ERROR_COLLECTOR_H
