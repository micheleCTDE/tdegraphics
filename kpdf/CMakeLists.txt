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

if( NOT BUILD_POPPLER_TQT )
  include( "${TDE_CMAKE_DIR}/libpoppler-tqt.cmake" )
endif( NOT BUILD_POPPLER_TQT )

add_subdirectory( conf )
add_subdirectory( core )
add_subdirectory( ui )
add_subdirectory( shell )

include_directories(
  ${CMAKE_CURRENT_BINARY_DIR}
  ${CMAKE_CURRENT_SOURCE_DIR}
  ${CMAKE_BINARY_DIR}
  ${TDE_INCLUDE_DIR}
  ${TQT_INCLUDE_DIRS}
  ${POPPLER_INCLUDE_DIRS}
)

link_directories(
  ${TQT_LIBRARY_DIRS}
  ${POPPLER_LIBRARY_DIRS}
)


##### other data ################################

tde_install_icons( kpdf )

tde_create_translated_desktop(
  SOURCE kpdf_part.desktop
  DESTINATION ${SERVICES_INSTALL_DIR}
  PO_DIR kpdf-desktops
)

install( FILES part.rc DESTINATION ${DATA_INSTALL_DIR}/kpdfpart )


##### libkpdfpart (module) ######################

tde_add_kpart( libkpdfpart AUTOMOC
  SOURCES
    dcop.skel error.cpp part.cpp
  LINK
    kpdfconf-static kpdfui-static kpdfcore-static generatorkimgio-static
    generatorpdf-static tdeutils-shared tdeprint-shared tdeparts-shared
    ${POPPLER_LIBRARIES} poppler-tqt-shared
  DEPENDENCIES kpdfconf-static
  DESTINATION ${PLUGIN_INSTALL_DIR}
)
