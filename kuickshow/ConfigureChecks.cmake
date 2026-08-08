#################################################
#
#  (C) 2010-2011 Serghei Amelian
#  serghei (DOT) amelian (AT) gmail.com
#
#  Improvements and feedback are welcome
#
#  This file is released under GPL >= 2
#
#################################################

# imlib2
pkg_search_module( IMLIB imlib2 )
if( NOT IMLIB_FOUND )
  tde_message_fatal( "imlib2 is required, but was not found on your system" )
endif( )
