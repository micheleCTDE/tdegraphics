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

# required stuff

tde_setup_compiler_flags( )

include(TestBigEndian)
test_big_endian(WORDS_BIGENDIAN)

tde_setup_largefiles( )

find_package( TQt )
find_package( TDE )


##### check for gcc visibility support #########

if( WITH_GCC_VISIBILITY )
  tde_setup_gcc_visibility( )
endif( )


##### check for freetype #####################
if( BUILD_KDVI OR BUILD_KPDF OR BUILD_KSVG )
  pkg_search_module( FREETYPE freetype2 )
  if( FREETYPE_FOUND )
    set( HAVE_FREETYPE 1 )
  else( )
    tde_message_fatal( "freetype is required, but was not found on your system" )
  endif( )
endif( )


##### check for fontconfig ######################
if( BUILD_KSVG )
	pkg_search_module( FONTCONFIG fontconfig )
	if( FONTCONFIG_FOUND )
	  set( HAVE_FONTCONFIG 1 CACHE INTERNAL "" FORCE )
	else( )
		message(FATAL_ERROR "fontconfig is required, but not found on your system" )
	endif( )
endif( )


##### poppler ################################
if( ( BUILD_TDEFILE_PLUGINS AND WITH_PDF ) OR BUILD_KPDF )
    pkg_search_module( POPPLER poppler )
    if( POPPLER_FOUND )
      set( HAVE_POPPLER 1 )
    else( )
      tde_message_fatal( "poppler is required, but was not found on your system" )
    endif( )

    string( REGEX MATCH "^([0-9]+)\\.([0-9]+)\\.([0-9]+)"
            POPPLER_VERSION_SPLIT ${POPPLER_VERSION} )
    set( POPPLER_VERSION_MAJOR ${CMAKE_MATCH_1} )
    set( POPPLER_VERSION_MINOR ${CMAKE_MATCH_2} )
    set( POPPLER_VERSION_PATCH ${CMAKE_MATCH_3} )
    math( EXPR POPPLER_VERSION_C "(${POPPLER_VERSION_MAJOR}*1000000) + (${POPPLER_VERSION_MINOR}*1000) + ${POPPLER_VERSION_PATCH}" )
    set( POPPLER_VERSION_C ${POPPLER_VERSION_C} CACHE INTERNAL "Poppler library version as code number" )

    if( NOT POPPLER_VERSION_C LESS 24004000 )
      set( POPPLER_CXX_FEATURES cxx_std_20 CACHE INTERNAL "C++ standard required by Poppler" )
    elseif( NOT POPPLER_VERSION_C LESS 21012000 )
      set( POPPLER_CXX_FEATURES cxx_std_17 CACHE INTERNAL "C++ standard required by Poppler" )
    endif()
endif( )
