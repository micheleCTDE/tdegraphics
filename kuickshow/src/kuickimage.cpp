#include "kuickimage.h"

#include <tqfileinfo.h>

KuickImage::KuickImage( const KuickFile *file, Imlib_Image im, Imlib_Context context )
    : TQObject( nullptr, nullptr )
{
    myFile   = file;
    myPixmap = 0L;

    TQFileInfo fi(file->localFile());
    myFileDateTime = fi.lastModified();
    myFileSize     = fi.size();

    myContext  = context;
    imlib_context_push(myContext);
    imlib_context_set_image(im);
    // Ask imlib2 to re-check for file changes on subsequent imlib_load_image() calls.
    imlib_image_set_changes_on_disk();
    myWidth    = imlib_image_get_width();
    myHeight   = imlib_image_get_height();
    imlib_context_pop();

    myOrigWidth  = myWidth;
    myOrigHeight = myHeight;
    myIsDirty    = true;
    myFirstLoad	 = true;
    myImlibOriented = false;

    myIm.im      = im;
    mySavedIm.im = nullptr;
}

KuickImage::~KuickImage()
{
    imlib_context_push(myContext);
    if ( myPixmap )
    {
	imlib_free_pixmap_and_mask( myPixmap );
	myPixmap = 0;
    }
    if ( mySavedIm.im )
    {
	// In this case, the original image loaded from file is in 'mySavedIm.im' while
	// 'myIm.im' contains a copy made out of it. There is no point in keeping
	// 'myIm.im' in the imlib cache, so use 'imlib_free_image_and_decache' for it
	imlib_context_set_image(mySavedIm.im);
	imlib_free_image();
		if (myIm.im)
		{
		    imlib_context_set_image(myIm.im);
		    imlib_free_image_and_decache();
		}
    }
    else if (myIm.im)
    {
	// In this case, the original image loaded from file is in 'myIm.im'.
	// Keep in the internal 'imlib' cache in case we need to reload it.
	imlib_context_set_image(myIm.im);
	imlib_free_image();
    }
    imlib_context_pop();
}

void KuickImage::discardFromImlibCache()
{
    imlib_context_push(myContext);
    if (mySavedIm.im)
    {
	imlib_context_set_image(mySavedIm.im);
	imlib_free_image_and_decache();
	mySavedIm.im = nullptr;
    }
    if (myIm.im)
    {
	imlib_context_set_image(myIm.im);
	imlib_free_image_and_decache();
	myIm.im = nullptr;
    }
    imlib_context_pop();
}

Pixmap& KuickImage::pixmap()
{
    if ( myIsDirty )
	renderPixmap();

    return myPixmap;
}

void KuickImage::renderPixmap()
{
    if ( !myIsDirty )
	return;

    imlib_context_push( myContext );
    if ( myPixmap )
    {
	imlib_free_pixmap_and_mask( myPixmap );
        myPixmap = 0;
    }

    emit startRendering();

    imlib_context_set_image(myIm.im);
    imlib_render_pixmaps_for_whole_image_at_size(&myPixmap, nullptr, myWidth, myHeight);

    emit stoppedRendering();
    imlib_context_pop();
    myIsDirty = false;
}

bool KuickImage::fileChangedOnDisk() const
{
    TQFileInfo fi(myFile->localFile());
    return (fi.lastModified() != myFileDateTime) || (fi.size() != myFileSize);
}

void KuickImage::flipRotateImage(ImOrientedImage *image, FlipRotation fr)
{
    imlib_context_push(myContext);
    imlib_context_set_image(image->im);
    if (fr.flip)
    {
	imlib_image_flip_horizontal();
    }
    imlib_image_orientate((int)fr.rot);
    imlib_context_pop();
    image->orient *= fr;
}

void KuickImage::flipRotate( FlipRotation fr ) {
    flipRotateImage(&myIm, fr);
    if (fr.rot == ROT_90 || fr.rot == ROT_270)
    {
	tqSwap(myWidth, myHeight);
    }
    myIsDirty = true;
}

bool KuickImage::flipRotateAbs(FlipRotation fr)
{
    FlipRotation diff = myIm.orient.transitionTo(fr);
    if(diff.isNoop()) {
	return false;
    }

    flipRotate(diff);
    return true;
}

void KuickImage::restoreOriginalSize()
{
    restoreSavedImage();
    myWidth = myOrigWidth;
    myHeight = myOrigHeight;
    if (myIm.orient.rot == ROT_90 || myIm.orient.rot == ROT_270)
    {
	tqSwap(myWidth, myHeight);
    }
    myIsDirty = true;
}

void KuickImage::resize( int width, int height, KuickImage::ResizeMode mode )
{
    if ( myWidth == width && myHeight == height )
    {
	return;
    }
    if ( mode == KuickImage::SMOOTH && smoothResize( width, height ) )
    {
	return;
    }
    fastResize( width, height );
}


void KuickImage::fastResize( int width, int height )
{
    // tqDebug("-- fastResize: %i x %i", width, height );

    // lazy resizing (only done when rendering pixmap)
    myWidth   = width;
    myHeight  = height;
    myIsDirty = true;
}

bool KuickImage::smoothResize( int newWidth, int newHeight )
{
    // Save original image to enhance quality of multiple smooth resizing
    saveOrigImage();
    // Orient original image to match current image state
    orientSavedImage();

    imlib_context_push(myContext);
    imlib_context_set_image(mySavedIm.im);
    int w = imlib_image_get_width();
    int h = imlib_image_get_height();
    Imlib_Image newIm = imlib_create_cropped_scaled_image(0, 0, w, h, newWidth, newHeight);
    imlib_context_pop();

    if (newIm)
    {
	if (myIm.im)
	{
	    // Make sure to correctly deallocate previous copies of the image in
	    // case of repeated scaling operations. There is no point in keeping
	    // 'myIm.im' in the imlib cache, so use 'imlib_free_image_and_decache'
	    imlib_context_push(myContext);
	    imlib_context_set_image(myIm.im);
	    imlib_free_image_and_decache();
	    imlib_context_pop();
	}
	myIm.im = newIm;
	myWidth = newWidth;
	myHeight = newHeight;
	myIsDirty = true;
	return true;
    }

    // If the resize operation failes, restore the original image
    // to make sure we still show something on the screen
    restoreSavedImage();
    return false;
}

// Store a reference to 'myIm.im' in 'mySavedIm.im' before modifying it, so we
// can keep using the original-resolution pixels in smoothResize().
void KuickImage::saveOrigImage()
{
    if (mySavedIm.im)
    {
	return;
    }
    mySavedIm = myIm;
    myIm.im = nullptr;
}

void KuickImage::restoreSavedImage()
{
    if (!mySavedIm.im)
    {
	return;
    }
    orientSavedImage();

    // 'myIm.im' contains a copy made out of 'mySavedIm.im', there is no point in keeping
    // 'myIm.im' in the imlib cache, so use 'imlib_free_image_and_decache'
    imlib_context_push(myContext);
    imlib_context_set_image(myIm.im);
    imlib_free_image_and_decache();
    imlib_context_pop();

    myIm = mySavedIm;
    mySavedIm.im = nullptr;
}

// Rotate/flip 'mySavedIm' to match the current orientation of 'myIm'
void KuickImage::orientSavedImage()
{
    if (!mySavedIm.im)
    {
	return;
    }
    flipRotateImage(&mySavedIm, mySavedIm.orient.transitionTo(myIm.orient));
}

Imlib_Image KuickImage::originalImage()
{
    if (mySavedIm.im)
    {
	orientSavedImage();
	return mySavedIm.im;
    }
    return myIm.im;
}

#include "kuickimage.moc"
