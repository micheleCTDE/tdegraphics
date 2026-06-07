#################################################
#
#  (C) 2010-2011 Calvin Morrison
#  mutantturkey@gmail.com
#
#  Improvements and feedback are welcome
#
#  This file is released under GPL >= 2
#
#################################################

project( libpoppler-tqt )

##### configure checks ##########################

include_directories(
  ${CMAKE_CURRENT_BINARY_DIR}
  ${CMAKE_CURRENT_SOURCE_DIR}
  ${CMAKE_BINARY_DIR}
  ${TQT_INCLUDE_DIRS}
  ${POPPLER_INCLUDE_DIRS}
)

link_directories(
  ${TQT_LIBRARY_DIRS}
  ${POPPLER_LIBRARY_DIRS}
)

##### pc files ##################################

configure_file( poppler-tqt.pc.cmake poppler-tqt.pc @ONLY )

install( FILES ${CMAKE_CURRENT_BINARY_DIR}/poppler-tqt.pc DESTINATION ${PKGCONFIG_INSTALL_DIR} )

##### headers ###################################

install( FILES
    poppler-qt.h poppler-page-transition.h poppler-link-qt3.h poppler-converter.h
  DESTINATION ${INCLUDE_INSTALL_DIR} )


##### poppler-tqt (shared) ############################

tde_add_library( poppler-tqt SHARED AUTOMOC
  SOURCES
    poppler-base-converter.cpp poppler-document.cpp poppler-fontinfo.cpp
    poppler-link.cpp poppler-page-transition-private.h
    poppler-page-transition.cpp poppler-page.cpp poppler-private.cpp
    poppler-private.h poppler-ps-converter.cpp
  VERSION 0.0.0
  CXX_FEATURES ${POPPLER_CXX_FEATURES}
  LINK ${POPPLER_LIBRARIES} ${TQT_LIBRARIES}
  DESTINATION ${LIB_INSTALL_DIR}
)
target_include_directories( poppler-tqt-shared PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} )

##### install cmake export file #################

tde_install_export( )
