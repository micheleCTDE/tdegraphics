/*
    Copyright (C) 2001-2003 KSVG Team
	This file is part of the KDE project

    This library is free software; you can redistribute it and/or
    modify it under the terms of the GNU Library General Public
    License as published by the Free Software Foundation; either
    version 2 of the License, or (at your option) any later version.

    This library is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
    Library General Public License for more details.

    You should have received a copy of the GNU Library General Public License
    along with this library; see the file COPYING.LIB.  If not, write to
    the Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
    Boston, MA 02110-1301, USA.
*/

#ifndef KSVGFactory_H
#define KSVGFactory_H

#include <tdeparts/factory.h>
#include <tdeparts/browserextension.h>

class TDEAboutData;
class TDEInstance;

class KSVGPluginFactory : public KParts::Factory
{
TQ_OBJECT
  
public:
	KSVGPluginFactory(TQObject *parent = nullptr, const char *name = nullptr);
	virtual ~KSVGPluginFactory();
	
	virtual KParts::Part *createPartObject(TQWidget *parentWidget = nullptr, const char *widgetName = nullptr, TQObject *parent = nullptr, const char *name = nullptr, const char *classname = "KParts::Part", const TQStringList &args = TQStringList());
	
	static TDEInstance *instance();

private:
	static TDEInstance *s_instance;
	static TDEAboutData *s_about;
};

class KSVGPluginBrowserExtension : public KParts::BrowserExtension
{
TQ_OBJECT
  
friend class KSVGPlugin;

public:
	KSVGPluginBrowserExtension(KSVGPlugin *parent);
	virtual ~KSVGPluginBrowserExtension();
};

#endif
