// fontEncodingPool.cpp
//
// Part of KDVI - A DVI previewer for the KDE desktop environemt 
//
// (C) 2003 Stefan Kebekus
// Distributed under the GPL

#include <config.h>
#ifdef HAVE_FREETYPE


#include "fontEncodingPool.h"

fontEncodingPool::fontEncodingPool()
{
}


fontEncoding *fontEncodingPool::findByName(const TQString &name)
{
  fontEncoding *ptr = dictionary.find( name );
  
  if (!ptr) {
    ptr = new fontEncoding(name);
    if (ptr->isValid())
      dictionary.insert(name, ptr );
    else {
      delete ptr;
      ptr = nullptr;
    }
  } 
  
  return ptr;
}


#endif // HAVE_FREETYPE
