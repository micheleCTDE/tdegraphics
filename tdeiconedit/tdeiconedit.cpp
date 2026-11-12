/*
    tdeiconedit - a small graphics drawing program for the KDE
    Copyright (C) 1998  Thomas Tanghus (tanghus@kde.org)

    This program is free software; you can redistribute it and/or
    modify it under the terms of the GNU General Public
    License as published by the Free Software Foundation; either
    version 2 of the License, or (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
    General Public License for more details.

    You should have received a copy of the GNU Library General Public License
    along with this library; see the file COPYING.LIB.  If not, write to
    the Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
    Boston, MA 02110-1301, USA.
*/

#include <tqwhatsthis.h>
#include <tqtooltip.h>

#include <tdepopupmenu.h>
#include <kstdaction.h>
#include <tdeconfig.h>
#include <tdelocale.h>
#include <tdemessagebox.h>
#include <kdebug.h>

#include "tdeiconedit.h"
#include "palettetoolbar.h"

WindowList TDEIconEdit::windowList;

TDEIconEdit::TDEIconEdit(const TQImage image, const char *name)
 : TDEMainWindow(nullptr, name)
{
    init();
    img = image;
    img.detach();
    grid->load(&img);
    grid->setModified(true);
}

TDEIconEdit::TDEIconEdit(KURL url, const char *name)
 : TDEMainWindow(nullptr, name)
{
    init();
    icon->open(&img, url);
}

void TDEIconEdit::init()
{
  setMinimumSize( 600, 540 );

  windowList.append(this);
  setCaption(tdeApp->caption());

  m_paletteToolBar = nullptr;
  statusbar = nullptr;

  history = new KCommandHistory( actionCollection(), true );

  gridview = new KGridView(&img, history, this);
  grid = gridview->grid();
  icon = new TDEIconEditIcon(this, &grid->image());

  setAcceptDrops(true);

  setupActions();
  setupStatusBar();
  setStandardToolBarMenuEnabled( true );

  createGUI();

  connect(this, TQ_SIGNAL(newname(const TQString &)),
           TQ_SLOT( slotUpdateStatusName(const TQString &)));

  connect( icon, TQ_SIGNAL( saved()), TQ_SLOT(slotSaved()));
  connect( icon, TQ_SIGNAL( loaded(TQImage *)), grid, TQ_SLOT(load(TQImage *)));
  connect( icon, TQ_SIGNAL(opennewwin(const TQString &)),
           TQ_SLOT(slotNewWin(const TQString &)));
  connect(icon, TQ_SIGNAL(newname(const TQString &)),
           TQ_SLOT( slotUpdateStatusName(const TQString &)));
  connect(icon, TQ_SIGNAL(newmessage(const TQString &)),
           TQ_SLOT( slotUpdateStatusMessage(const TQString &)));
  connect(icon, TQ_SIGNAL(addrecent(const TQString &)),
           TQ_SLOT( addRecent(const TQString &)));

  connect( m_paletteToolBar, TQ_SIGNAL( newColor(uint)),
     grid, TQ_SLOT(setColorSelection(uint)));

  connect( grid, TQ_SIGNAL( changed(const TQPixmap &) ),
      m_paletteToolBar, TQ_SLOT( previewChanged(const TQPixmap &) ) );
  connect( grid, TQ_SIGNAL( addingcolor(uint) ),
      m_paletteToolBar, TQ_SLOT(addColor(uint)));
  connect( grid, TQ_SIGNAL( colorschanged(uint, uint*) ),
      m_paletteToolBar, TQ_SLOT(addColors(uint, uint*)));

  connect(grid, TQ_SIGNAL(sizechanged(int, int)),
           TQ_SLOT( slotUpdateStatusSize(int, int)));
  connect(grid, TQ_SIGNAL(poschanged(int, int)),
           TQ_SLOT( slotUpdateStatusPos(int, int)));
  connect(grid, TQ_SIGNAL(scalingchanged(int)),
           TQ_SLOT( slotUpdateStatusScaling(int)));
  connect(grid, TQ_SIGNAL(scalingchanged(int)),
           TQ_SLOT( slotUpdateZoom(int)));
  connect( grid, TQ_SIGNAL( addingcolor(uint) ),
           TQ_SLOT(slotUpdateStatusColors(uint)));
  connect(grid, TQ_SIGNAL(colorschanged(uint, uint*)),
           TQ_SLOT( slotUpdateStatusColors(uint, uint*)));
  connect(grid, TQ_SIGNAL(newmessage(const TQString &)),
           TQ_SLOT( slotUpdateStatusMessage(const TQString &)));
  connect(grid, TQ_SIGNAL(clipboarddata(bool)),
           TQ_SLOT( slotUpdatePaste(bool)));
  connect(grid, TQ_SIGNAL(colorSelected(uint)),
           m_paletteToolBar, TQ_SLOT(currentColorChanged(uint)));
  connect(grid, TQ_SIGNAL(modifiedchanged(bool)),
           TQ_SLOT( slotUpdateStatusModified(bool)));
  gridview->checkClipboard(); //Not very elegant, but fixes a buglet

  connect(grid, TQ_SIGNAL(selecteddata(bool)), TQ_SLOT( slotUpdateCopy(bool)));

  kdDebug(4640) << "Updating statusbar" << endl;
  slotUpdateStatusSize(grid->cols(), grid->rows());
  slotUpdateStatusScaling(grid->scaling());

  slotUpdateZoom( grid->scaling() );

  if(icon->url().length())
    slotUpdateStatusName(icon->url());
  else
    slotUpdateStatusName(i18n("Untitled"));

  slotUpdateCopy(false);

  uint *c = nullptr, n = 0;
  n = grid->getColors(c);
  slotUpdateStatusColors(n, c);

  setCentralWidget(gridview);

  applyMainWindowSettings( tdeApp->config(), "MainWindowSettings" );
  updateProperties();

  updateAccels();
  show();
  moveDockWindow( m_paletteToolBar, TQt::DockRight, true, 0 );
}

TDEIconEdit::~TDEIconEdit()
{
    windowList.remove(this);

    if (windowList.count() < 1)
    {
        tdeApp->quit();
    }
}

bool TDEIconEdit::queryClose()
{
    bool cancel = false;
    if (grid->isModified())
    {
        int r = KMessageBox::warningYesNoCancel(this,
	    i18n("The current file has been modified.\nDo you want to save it?"), TQString(), KStdGuiItem::save(), KStdGuiItem::discard());

        switch(r)
        {
            case KMessageBox::Yes:
                if (!icon->save(&grid->image()))
                {
                    cancel = true;
                }
                break;
            case KMessageBox::Cancel:
                cancel = true;
                break;
            case KMessageBox::No:
            default:
                break;
        }
    }

    if(!cancel)
    {
        writeConfig();
    }
    return (!cancel);
}

// this is for exit by request of the session manager
void TDEIconEdit::saveProperties(TDEConfig *config )
{
    kdDebug(4640) << "TDEIconEdit::saveProperties" << endl;

    config->writePathEntry("Name", icon->url());
}

// this is for instances opened by the session manager
void TDEIconEdit::readProperties(TDEConfig *config)
{
    kdDebug(4640) << "TDEIconEdit::readProperties" << endl;

    TQString entry = config->readPathEntry("Name"); // no default
    if (entry.isEmpty())  return;
    icon->open(&grid->image(), KURL::fromPathOrURL( entry ));
}

/*
    this is for normal exits or request from "Options->Save options".
*/
void TDEIconEdit::writeConfig()
{
    TDEConfig *config = tdeApp->config();
    m_actRecent->saveEntries( tdeApp->config() );

    TDEIconEditProperties::self()->save();

    saveMainWindowSettings( config, "MainWindowSettings" );
}

TQSize TDEIconEdit::sizeHint() const
{
    if(gridview)
        return gridview->sizeHint();
    else
        return TQSize(-1, -1);
}

void TDEIconEdit::setupActions()
{
  kdDebug(4640) << "setupActions" << endl;

  TDEAction *action;
  TDERadioAction *toolAction;
  TDEShortcut cut;

  // File Menu
  action = new TDEAction(i18n("New &Window"), "window-new", cut,
      this,  TQ_SLOT(slotNewWin()), actionCollection(), "file_new_window");
  action->setWhatsThis(i18n("New window\n\nOpens a new icon editor window."));

  action = KStdAction::openNew(this, TQ_SLOT(slotNew()), actionCollection());
  action->setWhatsThis(i18n("New\n\nCreate a new icon, either from a"
      " template or by specifying the size"));

  action = KStdAction::open(this, TQ_SLOT(slotOpen()), actionCollection());
  action->setWhatsThis(i18n("Open\n\nOpen an existing icon"));

  m_actRecent = KStdAction::openRecent(this,
      TQ_SLOT(slotOpenRecent(const KURL&)), actionCollection());
  m_actRecent->setMaxItems(15); // FIXME should be configurable!
  m_actRecent->loadEntries(tdeApp->config());

  action = KStdAction::save(this, TQ_SLOT(slotSave()), actionCollection());
  action->setWhatsThis(i18n("Save\n\nSave the current icon"));

  KStdAction::saveAs(this, TQ_SLOT(slotSaveAs()), actionCollection());

  action = KStdAction::print(this, TQ_SLOT(slotPrint()), actionCollection());
  action->setWhatsThis(i18n("Print\n\nOpens a print dialog to let you print"
      " the current icon."));

  KStdAction::close(this, TQ_SLOT(slotClose()), actionCollection());

  // Edit Menu

  m_actCut = KStdAction::cut(this, TQ_SLOT(slotCut()), actionCollection());
  m_actCut->setWhatsThis(i18n("Cut\n\nCut the current selection out of the"
      " icon.\n\n(Tip: You can make both rectangular and circular selections)"));

  m_actCopy = KStdAction::copy(this, TQ_SLOT(slotCopy()), actionCollection());
  m_actCopy->setWhatsThis(i18n("Copy\n\nCopy the current selection out of the"
      " icon.\n\n(Tip: You can make both rectangular and circular selections)"));

  m_actPaste = KStdAction::paste(this, TQ_SLOT(slotPaste()), actionCollection());
  m_actPaste->setWhatsThis(i18n("Paste\n\n"
       "Paste the contents of the clipboard into the current icon.\n\n"
       "If the contents are larger than the current icon you can paste them"
       " in a new window.\n\n"
       "(Tip: Select \"Paste transparent pixels\" in the configuration dialog"
       " if you also want to paste transparency.)"));

  m_actPasteNew = new TDEAction( i18n( "Paste as &New" ), cut, grid,
      TQ_SLOT( editPasteAsNew() ), actionCollection(), "edit_paste_as_new" );

  KStdAction::clear(this, TQ_SLOT(slotClear()), actionCollection());
  KStdAction::selectAll(this, TQ_SLOT(slotSelectAll()), actionCollection());

  action = new TDEAction(i18n("Resi&ze..."), "transform", cut,
      grid,  TQ_SLOT(editResize()), actionCollection(), "edit_resize");
  action->setWhatsThis(i18n("Resize\n\nSmoothly resizes the icon while"
      " trying to preserve the contents"));

  action = new TDEAction(i18n("&GrayScale"), "grayscale", cut,
      grid,  TQ_SLOT(grayScale()), actionCollection(), "edit_grayscale");
  action->setWhatsThis(i18n("Gray scale\n\nGray scale the current icon.\n"
      "(Warning: The result is likely to contain colors not in the icon"
      " palette"));

  // View Menu
  m_actZoomIn = KStdAction::zoomIn(this, TQ_SLOT(slotZoomIn()),
      actionCollection());
  m_actZoomIn->setWhatsThis(i18n("Zoom in\n\nZoom in by one."));

  m_actZoomOut = KStdAction::zoomOut(this, TQ_SLOT(slotZoomOut()),
      actionCollection());
  m_actZoomOut->setWhatsThis(i18n("Zoom out\n\nZoom out by one."));

  TDEActionMenu *actMenu = new TDEActionMenu( i18n( "&Zoom" ), "viewmag",
      actionCollection(), "view_zoom" );

  // xgettext:no-c-format
  action = new TDEAction( i18n( "100%" ), cut, this, TQ_SLOT( slotZoom1() ),
      actionCollection(), "view_zoom_1" );
  actMenu->insert( action );
  // xgettext:no-c-format
  action = new TDEAction( i18n( "200%" ), cut, this, TQ_SLOT( slotZoom2() ),
      actionCollection(), "view_zoom_2" );
  actMenu->insert( action );
  // xgettext:no-c-format
  action = new TDEAction( i18n( "500%" ), cut, this, TQ_SLOT( slotZoom5() ),
      actionCollection(), "view_zoom_5" );
  actMenu->insert( action );
  // xgettext:no-c-format
  action = new TDEAction( i18n( "1000%" ), cut, this, TQ_SLOT( slotZoom10() ),
      actionCollection(), "view_zoom_10" );
  actMenu->insert( action );

  // Settings Menu
  KStdAction::keyBindings(this, TQ_SLOT(slotConfigureKeys()),
      actionCollection());
  KStdAction::preferences(this, TQ_SLOT(slotConfigureSettings()),
      actionCollection());

  createStandardStatusBarAction();

  TDEToggleAction *toggle;

  toggle = new TDEToggleAction( i18n( "Show &Grid" ), "grid",
      cut, this, TQ_SLOT( slotShowGrid() ), actionCollection(),
      "options_show_grid" );
  toggle->setCheckedState(i18n("Hide &Grid"));
  toggle->setWhatsThis( i18n( "Show grid\n\nToggles the grid in the icon"
      " edit grid on/off" ) );
  toggle->setChecked( TDEIconEditProperties::self()->showGrid() );

  // Tools Menu
  toolAction = new TDERadioAction(i18n("Color Picker"), "colorpicker",
      cut, this, TQ_SLOT(slotToolPointer()), actionCollection(),
      "tool_find_pixel");
  toolAction->setExclusiveGroup("toolActions");
  toolAction->setWhatsThis(i18n("Color Picker\n\nThe color of the pixel clicked"
      " on will be the current draw color"));

  toolAction = new TDERadioAction(i18n("Freehand"), "paintbrush",
      cut, this, TQ_SLOT(slotToolFreehand()), actionCollection(),
      "tool_freehand");
  toolAction->setExclusiveGroup("toolActions");
  toolAction->setWhatsThis(i18n("Free hand\n\nDraw non-linear lines"));

  toolAction->setChecked( true );
  grid->setTool(TDEIconEditGrid::Freehand);

  toolAction = new TDERadioAction(i18n("Rectangle"), "rectangle",
      cut, this, TQ_SLOT(slotToolRectangle()), actionCollection(),
      "tool_rectangle");
  toolAction->setExclusiveGroup("toolActions");
  toolAction->setWhatsThis(i18n("Rectangle\n\nDraw a rectangle"));

  toolAction = new TDERadioAction(i18n("Filled Rectangle"), "filledrectangle",
      cut, this, TQ_SLOT(slotToolFilledRectangle()), actionCollection(),
      "tool_filled_rectangle");
  toolAction->setExclusiveGroup("toolActions");
  toolAction->setWhatsThis(i18n("Filled rectangle\n\nDraw a filled rectangle"));

  toolAction = new TDERadioAction(i18n("Circle"), "circle",
      cut, this, TQ_SLOT(slotToolCircle()), actionCollection(),
      "tool_circle");
  toolAction->setExclusiveGroup("toolActions");
  toolAction->setWhatsThis(i18n("Circle\n\nDraw a circle"));

  toolAction = new TDERadioAction(i18n("Filled Circle"), "filledcircle",
      cut, this, TQ_SLOT(slotToolFilledCircle()), actionCollection(),
      "tool_filled_circle");
  toolAction->setExclusiveGroup("toolActions");
  toolAction->setWhatsThis(i18n("Filled circle\n\nDraw a filled circle"));

  toolAction = new TDERadioAction(i18n("Ellipse"), "ellipse",
      cut, this, TQ_SLOT(slotToolEllipse()), actionCollection(),
      "tool_ellipse");
  toolAction->setExclusiveGroup("toolActions");
  toolAction->setWhatsThis(i18n("Ellipse\n\nDraw an ellipse"));

  toolAction = new TDERadioAction(i18n("Filled Ellipse"), "filledellipse",
      cut, this, TQ_SLOT(slotToolFilledEllipse()), actionCollection(),
      "tool_filled_ellipse");
  toolAction->setExclusiveGroup("toolActions");
  toolAction->setWhatsThis(i18n("Filled ellipse\n\nDraw a filled ellipse"));

  toolAction = new TDERadioAction(i18n("Spray"), "airbrush",
      cut, this, TQ_SLOT(slotToolSpray()), actionCollection(),
      "tool_spray");
  toolAction->setExclusiveGroup("toolActions");
  toolAction->setWhatsThis(i18n("Spray\n\nDraw scattered pixels in the"
      " current color"));

  toolAction = new TDERadioAction(i18n("Flood Fill"), "fill",
      cut, this, TQ_SLOT(slotToolFlood()), actionCollection(),
      "tool_flood_fill");
  toolAction->setExclusiveGroup("toolActions");
  toolAction->setWhatsThis(i18n("Flood fill\n\nFill adjoining pixels with"
      " the same color with the current color"));

  toolAction = new TDERadioAction(i18n("Line"), "line",
      cut, this, TQ_SLOT(slotToolLine()), actionCollection(),
      "tool_line");
  toolAction->setExclusiveGroup("toolActions");
  toolAction->setWhatsThis(i18n("Line\n\nDraw a straight line vertically,"
      " horizontally or at 45 deg. angles"));

  toolAction = new TDERadioAction(i18n("Eraser (Transparent)"), "eraser",
      cut, this, TQ_SLOT(slotToolEraser()), actionCollection(),
      "tool_eraser");
  toolAction->setExclusiveGroup("toolActions");
  toolAction->setWhatsThis(i18n("Erase\n\nErase pixels. Set the pixels to"
      " be transparent\n\n(Tip: If you want to draw transparency with a"
      " different tool, first click on \"Erase\" then on the tool you want"
      " to use)"));

  toolAction = new TDERadioAction(i18n("Rectangular Selection"),
      "selectrect", cut, this,  TQ_SLOT(slotToolSelectRect()),
      actionCollection(), "edit_select_rectangle");
  toolAction->setExclusiveGroup( "toolActions" );
  toolAction->setWhatsThis(i18n("Select\n\nSelect a rectangular section"
      " of the icon using the mouse."));

  toolAction = new TDERadioAction(i18n("Circular Selection"),
      "selectcircle", cut, this,  TQ_SLOT(slotToolSelectCircle()),
      actionCollection(), "edit_select_circle");
  toolAction->setExclusiveGroup( "toolActions" );
  toolAction->setWhatsThis(i18n("Select\n\nSelect a circular section of the"
      " icon using the mouse."));
}

void TDEIconEdit::updateAccels()
{
    actionCollection()->readShortcutSettings();
}

TQWidget *TDEIconEdit::createContainer( TQWidget *parent, int index,
        const TQDomElement &element, int &id )
{
    if ( element.attribute( "name" ) == "paletteToolBar" )
    {
        m_paletteToolBar = new PaletteToolBar( this, "paletteToolBar" );
        m_paletteToolBar->setText( i18n( "Palette Toolbar" ) );
        return m_paletteToolBar;
    }

    return KXMLGUIBuilder::createContainer( parent, index, element, id );
}

bool TDEIconEdit::setupStatusBar()
{
    statusbar = statusBar();

    TQString str = i18n("Statusbar\n\nThe statusbar gives information on"
        " the status of the current icon. The fields are:\n\n"
        "\t- Application messages\n\t- Cursor position\n\t- Size\n\t- Zoom factor\n"
        "\t- Number of colors");
    TQWhatsThis::add(statusBar(), str);

    statusbar->insertFixedItem("99999,99999", 0, true);
    statusbar->insertFixedItem("99999 x 99999", 1, true);
    statusbar->insertFixedItem(" 1:999", 2, true);
    str = i18n("Colors: %1").arg(9999999);
    statusbar->insertFixedItem(str, 3, true);
    statusbar->insertItem("", 4);

    statusbar->changeItem( "", 0);
    statusbar->changeItem( "", 1);
    statusbar->changeItem( "", 2);
    statusbar->changeItem( "", 3);

    return true;
}

void TDEIconEdit::addRecent(const TQString & path)
{
  m_actRecent->addURL(KURL( path ));
}

#include "tdeiconedit.moc"
