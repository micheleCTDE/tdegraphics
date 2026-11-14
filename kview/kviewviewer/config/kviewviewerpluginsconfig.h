/*  This file is part of the KDE project
    Copyright (C) 2003 Matthias Kretz <kretz@kde.org>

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

#ifndef KVIEWVIEWERPLUGINSCONFIG_H
#define KVIEWVIEWERPLUGINSCONFIG_H

#include <ksettings/pluginpage.h>

class TDEConfig;

class KViewViewerPluginsConfig : public KSettings::PluginPage
{
	TQ_OBJECT
  
	public:
		KViewViewerPluginsConfig( TQWidget * parent, const char * name = nullptr, const TQStringList & args = TQStringList() );
		~KViewViewerPluginsConfig();
	private:
		TDEConfig * m_config;
};
#endif // KVIEWVIEWERPLUGINSCONFIG_H
