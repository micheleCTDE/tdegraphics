/* poppler-qt.h: qt interface to poppler
 * Copyright (C) 2005, Albert Astals Cid <aacid@kde.org>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2, or (at your option)
 * any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street - Fifth Floor, Boston, MA 02110-1301, USA.
 */

#include "poppler-qt.h"
#include "poppler-private.h"

namespace Poppler {

FontInfo::FontInfo( const FontInfoData &fid )
{
	data = new FontInfoData(fid);
}

FontInfo::FontInfo( const FontInfo &fi )
{
	data = new FontInfoData(*fi.data);
}

FontInfo::FontInfo()
{
	data = new FontInfoData();
}

FontInfo::~FontInfo()
{
	delete data;
}

const TQString &FontInfo::name() const
{
	return data->fontName;
}

const TQString &FontInfo::substituteName() const
{
	return data->fontSubstituteName;
}

const TQString &FontInfo::file() const
{
	return data->fontFile;
}

bool FontInfo::isEmbedded() const
{
	return data->isEmbedded;
}

bool FontInfo::isSubset() const
{
	return data->isSubset;
}

FontInfo::Type FontInfo::type() const
{
	return data->type;
}

}
