/****************************************************************************
**
** Created : 2002
**
** Copyright (C) 2002 Carsten Pfeiffer <pfeiffer@kde.org> 
**
****************************************************************************/

#ifndef KUICKIMAGE_H
#define KUICKIMAGE_H

#include <tqdatetime.h>

#include <kurl.h>

#include "kuickdata.h"
#include "kuickfile.h"

#include <Imlib2.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>

class KuickFile;

class KuickImage : public TQObject
{
  TQ_OBJECT
  

public:
  enum ResizeMode { FAST, SMOOTH };

  KuickImage( const KuickFile * file, Imlib_Image im, Imlib_Context context );
  ~KuickImage();

  int 		width() 	const { return myWidth;   }
  int 		height()	const { return myHeight;  }
  int 		originalWidth() const { return myOrigWidth; }
  int 		originalHeight() const { return myOrigHeight; }

  void 		resize( int width, int height, KuickImage::ResizeMode mode );
  void 		restoreOriginalSize();
  void 		rotate( Rotation rot ) { flipRotate(rot); }
  void 		flip( FlipMode flipMode ) { flipRotate( FlipRotation::fromFlipMode(flipMode) ); }
  void 		flipRotate( FlipRotation fr );
  bool 		flipRotateAbs( FlipRotation fr );
  Imlib_Image	imlibImage()	const { return myIm.im; }
  Imlib_Image	originalImage();
  void		discardFromImlibCache();
  Pixmap& 	pixmap();
  void 		renderPixmap();
  const KuickFile& file()       const { return *myFile; }
  const KURL& url()             const { return myFile->url(); }

  void		setDirty( bool d )    { myIsDirty = d; }
  bool		isDirty()       const { return myIsDirty; }
  void		setFirstLoad( bool fl ) { myFirstLoad = fl; }
  bool		isFirstLoad()   const { return myFirstLoad; }
  void		setImlibOriented( bool o ) { myImlibOriented = o; }
  bool		isImlibOriented()   const { return myImlibOriented; }
  bool		fileChangedOnDisk() const;
  Rotation	absRotation()   const { return myIm.orient.rot; }
  bool		flipMode()      const { return myIm.orient.flip; }

private:
  // Image with its attached dihedral state, to track rotation and flipping
  struct ImOrientedImage
  {
    Imlib_Image  im;
    FlipRotation orient;
  };

  void fastResize( int newWidth, int newHeight );
  bool smoothResize( int width, int height );
  void saveOrigImage();
  void restoreSavedImage();
  void orientSavedImage();
  void flipRotateImage(ImOrientedImage *image, FlipRotation fr);

  const KuickFile * myFile;

  int 		myWidth;
  int 		myHeight;
  int 		myOrigWidth;
  int 		myOrigHeight;

  Imlib_Context myContext;
  Pixmap 	myPixmap;
  bool 		myIsDirty;

  bool 		myFirstLoad;
  bool 		myImlibOriented;

  // On-disk fingerprint of the file at the time this image was loaded,
  // used to detect stale cache entries when a file is replaced
  TQDateTime	myFileDateTime;
  uint		myFileSize;

  ImOrientedImage myIm;
  ImOrientedImage mySavedIm;

signals:
  void 		startRendering();
  void 		stoppedRendering();
};


#endif // KUICKIMAGE_H
