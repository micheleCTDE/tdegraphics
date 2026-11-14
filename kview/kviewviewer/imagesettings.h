/*  This file is part of the KDE project
    Copyright (C) 2002 Matthias Kretz <kretz@kde.org>

    This program is free software; you can redistribute it and/or modify
    it under the terms of the GNU General Public License version 2
    as published by the Free Software Foundation.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program; if not, write to the Free Software
    Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.

*/

#ifndef IMAGESETTINGS_H
#define IMAGESETTINGS_H

#include <tdeprint/kprintdialogpage.h>

class TQCheckBox;

class ImageSettings : public KPrintDialogPage
{
	TQ_OBJECT
  
	public:
		ImageSettings( TQWidget * parent = nullptr, const char * name = nullptr );
		~ImageSettings();

		void setOptions( const TQMap<TQString, TQString> & opts );
		void getOptions( TQMap<TQString, TQString> & opts, bool include_def = false );
		bool isValid( TQString & msg );

	private:
		TQCheckBox * m_pFitImage;
		TQCheckBox * m_pCenter;
};
#endif // IMAGESETTINGS_H
