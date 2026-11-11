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

#include "kuickdata.h"

#include <sys/time.h>
#include <unistd.h>

#include <cstdint>
#include <stdlib.h>
#include <assert.h>

#include <tqcolor.h>
#include <tqfile.h>
#include <tqglobal.h>
#include <tqimage.h>
#include <tqobject.h>
#include <tqpalette.h>

#include <kcursor.h>
#include <kdebug.h>
#include <tdefilemetainfo.h>
#include <kimageio.h>

#include "filecache.h"
#include "kuickfile.h"
#include "kuickimage.h"
#include "imlibwidget.h"

ImlibWidget::ImlibWidget( ImData *_idata, TQWidget *parent, const char *name ) :
  TQWidget( parent, name, WDestructiveClose )
{
    idata = _idata;
    deleteImData = false;
    if ( !idata ) {
	// if no imlib configuration was given, create one ourself
	idata = new ImData;
	deleteImData = true;
    }

    // Initialize Imlib2 context
    context = imlib_context_new();
    imlib_context_push(context);

    // Set display, visual and drawable
    Display *dpy = x11Display();
    imlib_context_set_display(dpy);
    imlib_context_set_visual(DefaultVisual(dpy, x11Screen()));
    imlib_context_set_drawable(DefaultRootWindow(dpy));

    // Set rendering quality
    int depth = DefaultDepth(dpy, x11Screen());
    imlib_context_set_dither( depth <= 8 ? idata->dither8bit :
                             (depth <= 16 ? idata->dither16bit : false));
    imlib_context_set_anti_alias(1);

    imlibColMod = imlib_create_color_modifier();
    imlib_context_pop();

    init();
}

void ImlibWidget::init()
{
    int w = 1; // > 0 for XCreateWindow
    int h = 1;
    myBackgroundColor = TQt::black;
    m_kuim      = 0L;
    m_kuickFile = 0L;

    setAutoRender( true );

    setPalette( TQPalette( myBackgroundColor ));
    setBackgroundMode( PaletteBackground );

    imageCache = new ImageCache( context, 4 ); // cache 4 images (FIXME?)
    connect( imageCache, TQ_SIGNAL( sigBusy() ), TQ_SLOT( setBusyCursor() ));
    connect( imageCache, TQ_SIGNAL( sigIdle() ), TQ_SLOT( restoreCursor() ));

    win = XCreateSimpleWindow(x11Display(), winId(), 0,0,w,h,0,0,0);
}

ImlibWidget::~ImlibWidget()
{
    delete imageCache;

    imlib_context_push(context);
    imlib_context_set_color_modifier(imlibColMod);
    imlib_free_color_modifier();
    imlib_context_pop();
    imlib_context_free(context);

    if ( win ) XDestroyWindow( x11Display(), win );
    if ( deleteImData ) delete idata;
}

KURL ImlibWidget::url() const
{
    if ( m_kuickFile )
        return m_kuickFile->url();

    return KURL();
}

KuickFile * ImlibWidget::currentFile() const
{
    return m_kuickFile;
}

// tries to load "file" and returns the according KuickImage *
// or 0L if unsuccessful
// Note that the given file MUST already be downloaded prior to calling this function
KuickImage * ImlibWidget::loadImageInternal( KuickFile * file )
{
    assert( file->isAvailable() );

    bool decoded = false;
    KuickImage *kuim = imageCache->getKuimage( file, decoded );
    if ( !kuim ) {// couldn't load file, maybe corrupt or wrong format
	kdWarning() << "ImlibWidget: can't load image " << file->url().prettyURL() << endl;
	return 0L;
    }

    // apply default image modifications
    colMod.brightness = idata->brightness;
    colMod.contrast = idata->contrast;
    colMod.gamma = idata->gamma;
    applyImageModifier( kuim );

    loaded( kuim, decoded ); // maybe upscale/downscale/rotate in subclasses

    return kuim;
}

bool ImlibWidget::loadImage( const KURL& url )
{
    return loadImage( FileCache::self()->getFile( url ));
}

bool ImlibWidget::loadImage( KuickFile * file )
{
    if ( file->waitForDownload( this ) != KuickFile::OK)
    	return false;
    	
    KuickImage *kuim = loadImageInternal( file );
    // FIXME - check everywhere if we have a kuim or not!

    if ( kuim ) {
	m_kuim = kuim;
	autoUpdate( true ); // -> updateWidget() -> updateGeometry()
	m_kuickFile = file;
        return true;
    }

    return false;
}


bool ImlibWidget::cacheImage( const KURL& url )
{
//    tqDebug("cache image: %s", url.url().latin1());
    KuickFile *file = FileCache::self()->getFile( url );
    if ( file->isAvailable() )
        return cacheImage( file );
    else {
        if ( !file->download() ) {
            return false;
        }
        connect( file, TQ_SIGNAL( downloaded( KuickFile * )), TQ_SLOT( cacheImage( KuickFile * )) );
        return true; // optimistic
    }
}

bool ImlibWidget::cacheImage( KuickFile * file )
{
//    tqDebug("cache image: %s", file->url().url().latin1());
    KuickImage *kuim = loadImageInternal( file );
    if ( kuim ) {
        kuim->renderPixmap();
        return true;
    }
    return false;
}


void ImlibWidget::showImage()
{
    XMapWindow( x11Display(), win );
    XSync( x11Display(), False );
}


// -256..256
void ImlibWidget::setBrightness( int factor )
{
    colMod.brightness = factor;
    applyImageModifier( m_kuim );

    autoUpdate();
}


// -256..256
void ImlibWidget::setContrast( int factor )
{
    colMod.contrast = factor;
    applyImageModifier( m_kuim );

    autoUpdate();
}


// -256..256
void ImlibWidget::setGamma( int factor )
{
    colMod.gamma = factor;
    applyImageModifier( m_kuim );

    autoUpdate();
}


void ImlibWidget::zoomImage( float factor )
{
    if ( factor == 1 || factor == 0 || !m_kuim )
	return;

    int newWidth  = (int) (factor * (float) m_kuim->width());
    int newHeight = (int) (factor * (float) m_kuim->height());

    if ( canZoomTo( newWidth, newHeight ) )
    {
        m_kuim->resize( newWidth, newHeight, idata->smoothScale ? KuickImage::SMOOTH : KuickImage::FAST );
        autoUpdate( true );
    }
}

bool ImlibWidget::canZoomTo( int newWidth, int newHeight )
{
    if ( newWidth <= 2 || newHeight <= 2 ) // minimum size for an image is 2x2 pixels
	return false;

    return true;
}


void ImlibWidget::showImageOriginalSize()
{
    if ( !m_kuim )
	return;

    m_kuim->restoreOriginalSize();
    autoUpdate( true );

    showImage();
}

static FlipRotation exifOrientation( int orientation )
{
    switch ( orientation )
    {
        case 2: return FlipRotation::hflip();
        case 3: return FlipRotation( ROT_180 );
        case 4: return FlipRotation::vflip();
        case 5: return FlipRotation( ROT_90 ) * FlipRotation::hflip();
        case 6: return FlipRotation( ROT_90 );
        case 7: return FlipRotation( ROT_270 ) * FlipRotation::hflip();
        case 8: return FlipRotation( ROT_270 );
        case 1:
        default: return FlipRotation( ROT_0 );
    }
}

static bool readExifOrientation( KuickImage *kuim, FlipRotation& orientation )
{
    KFileMetaInfo metadatas( kuim->file().localFile() );
    if ( !metadatas.isValid() )
        return false;

    KFileMetaInfoItem metaitem = metadatas.item("Orientation");
    if ( !metaitem.isValid()
        || metaitem.value().isNull()
        )
        return false;


    orientation = exifOrientation( metaitem.value().toInt() );
    return true;
}

static bool imlibAutoOrientsExif( KuickImage *kuim, Imlib_Context context )
{
#if defined(IMLIB2_VERSION) && IMLIB2_VERSION >= 10705
    imlib_context_push( context );
    // Smooth resizing creates an image without a format; the retained
    // original still identifies which loader handled the image.
    imlib_context_set_image( kuim->originalImage() );
    TQString format = imlib_image_format();
    imlib_context_pop();

    // Imlib2 1.7.5 added automatic EXIF orientation to its JPEG loader.
    return format == "jpg" || format == "jpeg";
#else
    (void) kuim;
    (void) context;
    return false;
#endif
}

bool ImlibWidget::autoRotate( KuickImage *kuim )
{
    FlipRotation orientation;
    if ( !readExifOrientation( kuim, orientation ) )
        return false;

    if ( imlibAutoOrientsExif( kuim, context ) )
    {
        kuim->flipRotateAbs( FlipRotation( ROT_0 ) );
        return true;
    }

    kuim->flipRotateAbs( orientation );
    return true;
}

bool ImlibWidget::undoAutoRotate( KuickImage *kuim )
{
#if defined(IMLIB2_VERSION) && IMLIB2_VERSION >= 10705
    FlipRotation orientation;
    if ( readExifOrientation( kuim, orientation ) &&
         imlibAutoOrientsExif( kuim, context ) )
    {
        kuim->flipRotateAbs( orientation.inverse() );
        return true;
    }
#else
    (void) kuim;
#endif
    return false;
}


void ImlibWidget::setRotation( Rotation rot )
{
    if ( m_kuim )
    {
        m_kuim->rotate( rot );
        autoUpdate( true );
    }
}


// slots connected to Accels and popupmenu
void ImlibWidget::rotate90()
{
    if ( !m_kuim )
	return;

    m_kuim->rotate( ROT_90 );
    rotated( m_kuim, ROT_90 );
    autoUpdate( true );
}

void ImlibWidget::rotate180()
{
    if ( !m_kuim )
	return;

    m_kuim->rotate( ROT_180 );
    rotated( m_kuim, ROT_180 );
    autoUpdate();
}

void ImlibWidget::rotate270()
{
    if ( !m_kuim )
	return;

    m_kuim->rotate( ROT_270 );
    rotated( m_kuim, ROT_270 );
    autoUpdate( true );
}


// should this go into a subclass?
void ImlibWidget::flipHoriz()
{
    if ( !m_kuim )
	return;

    m_kuim->flip( FlipHorizontal );
    autoUpdate();
}

void ImlibWidget::flipVert()
{
    if ( !m_kuim )
	return;

    m_kuim->flip( FlipVertical );
    autoUpdate();
}
// end slots


void ImlibWidget::setFlipMode( int mode )
{
    if ( !m_kuim )
	return;

    if ( m_kuim->flipRotateAbs( FlipRotation::fromFlipMode( (FlipMode) mode ) ) )
	autoUpdate();
}


void ImlibWidget::updateWidget( bool geometryUpdate )
{
    if ( !m_kuim )
	return;

    XSetWindowBackgroundPixmap( x11Display(), win, m_kuim->pixmap() );

    if ( geometryUpdate )
	updateGeometry( m_kuim->width(), m_kuim->height() );

    XClearWindow( x11Display(), win );

    showImage();
}


// here we just use the size of m_kuim, may be overridden in subclass
void ImlibWidget::updateGeometry( int w, int h )
{
    XMoveWindow( x11Display(), win, 0, 0 ); // center?
    XResizeWindow( x11Display(), win, w, h );
    resize( w, h );
}


void ImlibWidget::closeEvent( TQCloseEvent *e )
{
    e->accept();
    TQWidget::closeEvent( e );
}


void ImlibWidget::setBackgroundColor( const TQColor& color )
{
    myBackgroundColor = color;
    setPalette( TQPalette( myBackgroundColor ));
    repaint( false); // FIXME - false? necessary at all?
}

const TQColor& ImlibWidget::backgroundColor() const
{
    return myBackgroundColor;
}

void ImlibWidget::applyImageModifier( KuickImage *kuim )
{
    if ( !kuim )
	return;

    imlib_context_push(context);
    imlib_context_set_color_modifier(imlibColMod);
    imlib_reset_color_modifier();

    // The brightness/contrast/gamma modifiers affects the alpha table as well,
    // so save the current alpha lookup table first and restore it afterwards.
    // This to prevent RGB settings from changing the transparency of the image.
    uint8_t alphaLUT[256];
    imlib_get_color_modifier_tables(NULL, NULL, NULL, alphaLUT);

    // brightness: -256..256 -> -1.0..1.0 (0.0 = identity)
    double bval = colMod.brightness / 256.0;
    if (bval != 0.0)
    {
	imlib_modify_color_modifier_brightness(bval);
    }
    // contrast: -256..256 -> 0.0..2.0 (1.0 = identity)
    double cval = 1.0 + (colMod.contrast / 256.0);
    if (cval != 1.0)
    {
	imlib_modify_color_modifier_contrast(cval);
    }
    // gamma: -256..256 -> 0.0..2.0 (1.0 = identity)
    double gval = 1.0 + (colMod.gamma / 256.0);
    if (gval != 1.0)
    {
	imlib_modify_color_modifier_gamma(gval);
    }

    // Restore the original alpha table
    imlib_set_color_modifier_tables(NULL, NULL, NULL, alphaLUT);

    imlib_context_pop();
    kuim->setDirty( true );
}

void ImlibWidget::resetImageModifier()
{
    colMod.brightness = 0;
    colMod.contrast = 0;
    colMod.gamma = 0;
    applyImageModifier( m_kuim );
}

int ImlibWidget::imageWidth() const
{
    return m_kuim ? m_kuim->width() : 0;
}

int ImlibWidget::imageHeight() const
{
    return m_kuim ? m_kuim->height() : 0;
}

void ImlibWidget::setBusyCursor()
{
    if ( ownCursor() )
        m_oldCursor = cursor();
    else
        m_oldCursor = TQCursor();

    setCursor( KCursor::waitCursor() );
}

void ImlibWidget::restoreCursor()
{
    if ( cursor().shape() == KCursor::waitCursor().shape() ) // only if nobody changed the cursor in the meantime!
         setCursor( m_oldCursor );
}

// Reparenting a widget in TQt in fact means destroying the old X window of the widget
// and creating a new one. And since the X window used for the Imlib image is a child
// of this widget's X window, destroying this widget's X window would mean also
// destroying the Imlib image X window. Therefore it needs to be temporarily reparented
// away and reparented back to the new X window.
// Reparenting may happen e.g. when doing the old-style (non-NETWM) fullscreen changes.
void ImlibWidget::reparent( TQWidget* parent, WFlags f, const TQPoint& p, bool showIt )
{
    XWindowAttributes attr;
    XGetWindowAttributes( x11Display(), win, &attr );
    XUnmapWindow( x11Display(), win );
    XReparentWindow( x11Display(), win, attr.root, 0, 0 );
    TQWidget::reparent( parent, f, p, showIt );
    XReparentWindow( x11Display(), win, winId(), attr.x, attr.y );
    if( attr.map_state != IsUnmapped )
        XMapWindow( x11Display(), win );
}


//----------


// uhh ugly, we have two lists to map from filename to KuickImage :-/
ImageCache::ImageCache( Imlib_Context ctx, int maxImages )
{
    context     = ctx;
    idleCount   = 0;
    myMaxImages = maxImages;
    kuickList.setAutoDelete( true );
    fileList.clear();
    kuickList.clear();
}


ImageCache::~ImageCache()
{
    kuickList.clear();
    fileList.clear();
}


void ImageCache::setMaxImages( int maxImages )
{
    myMaxImages = maxImages;
    int count   = kuickList.count();
    while ( count > myMaxImages ) {
	kuickList.removeLast();
	fileList.remove( fileList.fromLast() );
	count--;
    }
}

void ImageCache::slotBusy()
{
    if ( idleCount == 0 )
	emit sigBusy();

    idleCount++;
}

void ImageCache::slotIdle()
{
    idleCount--;

    if ( idleCount == 0 )
        emit sigIdle();
}


Imlib_Image ImageCache::fromTQImage( const TQString& fileName ) const
{
    KImageIO::registerFormats();
    TQImage image( TQFile::encodeName( fileName ).data() );
    if ( image.isNull() )
        return 0L;

    bool hasAlpha = image.hasAlphaBuffer();
    if ( image.depth() != 32 )
    {
        image = image.convertDepth( 32 );
        if ( image.isNull() )
            return 0L;
    }

    int w = image.width();
    int h = image.height();
    int numPixels = w * h;
    uint32_t *newImageData = new uint32_t[numPixels];
    uint32_t *newData = newImageData;

    for ( int y = 0; y < h; y++ )
    {
        TQRgb *scanLine = reinterpret_cast<TQRgb *>( image.scanLine( y ) );
        for ( int x = 0; x < w; x++ )
        {
            const TQRgb& pixel = scanLine[x];
            uint32_t alpha = hasAlpha ? tqAlpha( pixel ) : 0xFF;
            *(newData++) = ( alpha << 24 ) | ( tqRed( pixel ) << 16 ) |
                ( tqGreen( pixel ) << 8 ) | tqBlue( pixel );
        }
    }

    Imlib_Image im = imlib_create_image_using_copied_data( w, h, newImageData );
    delete [] newImageData;
    if ( im && hasAlpha )
    {
        imlib_context_push( context );
        imlib_context_set_image( im );
        imlib_image_set_has_alpha( 1 );
        imlib_context_pop();
    }
    return im;
}


KuickImage * ImageCache::getKuimage( KuickFile * file, bool &decoded )
{
    decoded = false;
    if ( !file )
	return 0L;

    assert( file->isAvailable() ); // debug build
    if ( file->waitForDownload( 0L ) != KuickFile::OK ) // and for users
    	return 0L;

    KuickImage *kuim = nullptr;
    int index = fileList.findIndex( file );
    if ( index != -1 ) {
        kuim = kuickList.at( index );

        // Drop the cached image if the file was modified on the disk
        if ( kuim && kuim->fileChangedOnDisk() ) {
            kuickList.remove( index );
            fileList.remove( file );
            kuim = nullptr;
        }
        // need to reorder the lists, otherwise we might delete the current
        // image when a new one is cached and the current one is the last!
        else if ( index != 0 ) {
            kuim = kuickList.take( index );
            kuickList.insert( 0, kuim );
            fileList.remove( file );
            fileList.prepend( file );
        }

        if ( kuim ) {
            return kuim;
        }
    }

    if ( !kuim ) {
	slotBusy();

	imlib_context_push(context);
	Imlib_Image im = imlib_load_image( TQFile::encodeName( file->localFile() ).data() );
	imlib_context_pop();

	if ( !im )
	{
	    // Try loading using TQImage
	    im = fromTQImage( file->localFile() );
	}
	slotIdle();
	if ( !im )
	    return 0L;

	kuim = new KuickImage( file, im, context );
	connect( kuim, TQ_SIGNAL( startRendering() ),   TQ_SLOT( slotBusy() ));
	connect( kuim, TQ_SIGNAL( stoppedRendering() ), TQ_SLOT( slotIdle() ));

	kuickList.insert( 0, kuim );
	fileList.prepend( file );
	decoded = true;
    }

    if ( kuickList.count() > (uint) myMaxImages ) {
//         tqDebug(":::: now removing from cache: %s", (*fileList.fromLast()).latin1());
	kuickList.removeLast();
	fileList.remove( fileList.fromLast() );
    }

    return kuim;
}

#include "imlibwidget.moc"
