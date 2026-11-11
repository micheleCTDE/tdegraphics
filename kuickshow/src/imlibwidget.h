/****************************************************************************
**
** ImlibWidget: maps an Xlib window with Imlib's contents on a TQWidget
**
** Created : 98
**
** Copyright (C) 1998-2001 by Carsten Pfeiffer.  All rights reserved.
**
****************************************************************************/

#ifndef IMLIBWIDGET_H
#define IMLIBWIDGET_H

#include <tqvariant.h>

#include <tqcursor.h>
#include <tqevent.h>
#include <tqptrlist.h>
#include <tqtimer.h>
#include <tqwidget.h>

#include <kurl.h>

#include <Imlib2.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>

#include "imdata.h"
#include "kuickdata.h"

class KuickFile;
class KuickImage;
class TQColor;

class ImageCache : public TQObject
{
  TQ_OBJECT
  
public:
  ImageCache( Imlib_Context ctx, int maxImages=1 );
  ~ImageCache();

  void setMaxImages( int maxImages );
  int  maxImages() const { return myMaxImages; }

  KuickImage* getKuimage( KuickFile * file, bool forceReload = false );
  void clear();

private:
  Imlib_Image fromTQImage( const TQString& fileName ) const;

  int myMaxImages;
  TQValueList<KuickFile*> fileList;
  TQPtrList<KuickImage> kuickList;
  Imlib_Context context;
  int idleCount;

private slots:
  void slotBusy();
  void slotIdle();

signals:
  void sigBusy();
  void sigIdle();
};

// ------------------------------------------

class ImlibWidget : public TQWidget
{
  TQ_OBJECT
  
public:

  ImlibWidget( ImData *_idata=nullptr, TQWidget *parent=nullptr, const char *name=nullptr );
  virtual ~ImlibWidget();

  KURL          url()                   const;
  KuickFile *   currentFile()           const;
  bool		loadImage( KuickFile * file, bool forceReload = false );
  bool		loadImage( const KURL& url, bool forceReload = false );
  void		reloadCurrentImage();
  void		setMaxCachedImages( int maxImages ) { imageCache->setMaxImages( maxImages ); }
  void		applyRenderSettings();
  bool 		cacheImage(const KURL& url );
  void   	zoomImage( float );
  void 		setBrightness( int );
  void 		setContrast( int );
  void 		setGamma( int );
  void 		setRotation( Rotation );
  void 		setFlipMode( int mode );

  int 		imageWidth()  const;
  int 		imageHeight() const;

  void 		setAutoRender( bool enable )   { isAutoRendering = enable;}
  bool 		isAutoRenderEnabled() 	const  { return isAutoRendering;  }
  const TQColor& backgroundColor() 	const;
  void 		setBackgroundColor( const TQColor& );
  virtual void  reparent( TQWidget* parent, WFlags f, const TQPoint& p, bool showIt = false );

public slots:
  void	        rotate90();
  void	        rotate270();
  void	        rotate180();
  void 		flipHoriz();
  void 		flipVert();
  void 		showImageOriginalSize();
  inline void 	updateImage() 		{ updateWidget( true ); }


protected:
  KuickImage *	loadImageInternal( KuickFile * file, bool forceReload = false );
  void 		showImage();
  void 		applyImageModifier( KuickImage *kuim );
  void 		resetImageModifier();
  void 		rotate( int );
  void 		updateWidget( bool geometryUpdate=true );
  virtual void 	updateGeometry( int width, int height );
  virtual void  loaded( KuickImage * ) {}
  virtual void  imageCleared() {}
  virtual bool  canZoomTo( int newWidth, int newHeight );
  virtual void  rotated( KuickImage *kuim, int rotation ) {}

  void 		closeEvent( TQCloseEvent * );

  inline void	autoUpdate( bool geometryUpdate=false ) {
    if ( isAutoRendering )
      updateWidget( geometryUpdate );
  }

  bool		deleteImData;

  KuickImage 	*m_kuim;
  ImageCache 	*imageCache;
  ImData    	*idata;
  Window        win;
  Imlib_Context  context;

  KuickFile *m_kuickFile;
  TQCursor m_oldCursor;

  // Small utility class to keep track of the current modifiers
  struct ColorModifiers {
    int brightness;
    int contrast;
    int gamma;

    ColorModifiers() : brightness(0), contrast(0), gamma(0) {}
  };

  ColorModifiers colMod;
  Imlib_Color_Modifier imlibColMod;

private:
  void 		init();
  bool 		isAutoRendering;
  TQColor 	myBackgroundColor;


protected slots:
  bool 		cacheImage( KuickFile *file );
  virtual void 	setBusyCursor();
  virtual void	restoreCursor();


signals:
  void 		sigImageError( const KuickFile * file, const TQString& );

};

#endif
