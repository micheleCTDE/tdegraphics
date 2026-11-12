/*
    tdeiconedit - a small graphics drawing program for the KDE
    Copyright ( C ) 1998  Thomas Tanghus ( tanghus@kde.org )
    Copyright ( C ) 2002  Nadeem Hasan ( nhasan@kde.org )

    This program is free software; you can redistribute it and/or
    modify it under the terms of the GNU General Public
    License as published by the Free Software Foundation; either
    version 2 of the License, or ( at your option ) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
    General Public License for more details.

    You should have received a copy of the GNU Library General Public License
    along with this library; see the file COPYING.LIB.  If not, write to
    the Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
    Boston, MA 02110-1301, USA.
*/

#ifndef PALLETTETOOLBAR_H
#define PALLETTETOOLBAR_H

#include <tdetoolbar.h>

class TQBoxLayout;
class TQLabel;
class KSysColors;
class KCustomColors;

class PaletteToolBar : public TDEToolBar
{
  TQ_OBJECT
  

  public:
    PaletteToolBar( TQWidget *parent, const char *name = nullptr );

  signals:
    void newColor( uint c );

  public slots:
    virtual void setOrientation( TQt::Orientation o );
    void previewChanged( const TQPixmap &p );
    void addColors( uint n, uint *c );
    void addColor( uint color );
    void setPreviewBackground( TQPixmap pixmap );
    void setPreviewBackground( const TQColor& colour );
    void currentColorChanged(uint color);

  private:
    TQBoxLayout *m_layout;
    TQLabel *m_lblPreview;
    TQLabel *m_currentColorView;
    KSysColors *m_sysColors;
    KCustomColors *m_customColors;
};

#endif // PALLETTETOOLBAR_H
