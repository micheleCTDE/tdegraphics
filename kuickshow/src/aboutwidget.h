/* This file is part of the KDE project
   Copyright (C) 1998-2002 Carsten Pfeiffer <pfeiffer@kde.org>

   This program is free software; you can redistribute it and/or
   modify it under the terms of the GNU General Public
   License as published by the Free Software Foundation, version 2.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
    General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program; see the file COPYING.  If not, write to
   the Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
   Boston, MA 02110-1301, USA.
*/

#ifndef ABOUTWIDGET_H
#define ABOUTWIDGET_H

#include <tqevent.h>
#include <tqvbox.h>

class KURLWidget;

class AboutWidget : public TQVBox
{
    TQ_OBJECT
  

public:
    AboutWidget(TQWidget *parent = nullptr, const char *name = nullptr);

protected:
    ~AboutWidget();
    bool eventFilter( TQObject*, TQEvent * );

private:
    KURLWidget *m_homepage;

};

#endif
