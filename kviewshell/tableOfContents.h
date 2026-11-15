/***************************************************************************
 *   Copyright (C) 2005 by Wilfried Huss                                   *
 *   Wilfried.Huss@gmx.at                                                  *
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 *   This program is distributed in the hope that it will be useful,       *
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of        *
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the         *
 *   GNU General Public License for more details.                          *
 *                                                                         *
 *   You should have received a copy of the GNU General Public License     *
 *   along with this program; if not, write to the                         *
 *   Free Software Foundation, Inc.,                                       *
 *   51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.             *
 ***************************************************************************/

#ifndef TABLEOFCONTENTS_H
#define TABLEOFCONTENTS_H

#include "anchor.h"

#include <tdelistview.h>

class Bookmark;


class TocItem : public TDEListViewItem
{
public:
  TocItem(TocItem* parent);
  TocItem(TQListView* parent);

  void setAnchor(const Anchor & _anchor) { anchor = _anchor; }
  Anchor getAnchor() { return anchor; }

private:
  Anchor anchor;
};


class TableOfContents : public TDEListView
{
TQ_OBJECT
  

public:
  TableOfContents(TQWidget* parent);
  virtual ~TableOfContents();

  void setContents(const TQPtrList<Bookmark>& bookmarks);

  void writeSettings();
  void readSettings();

signals:
  void gotoPage(const Anchor&);

private:
  void addItems(const TQPtrList<Bookmark>& bookmarks, TocItem* parent = nullptr);

private slots:
  void itemClicked(TQListViewItem*);
};

#endif
