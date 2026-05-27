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

add_subdirectory( generator_pdf )
add_subdirectory( generator_kimgio )

include_directories(
  ${CMAKE_CURRENT_BINARY_DIR}
  ${CMAKE_CURRENT_BINARY_DIR}/..
  ${CMAKE_CURRENT_SOURCE_DIR}/..
  ${CMAKE_BINARY_DIR}
  ${TDE_INCLUDE_DIR}
  ${TQT_INCLUDE_DIRS}
  ${POPPLER_INCLUDE_DIRS}
)

link_directories(
  ${POPPLER_LIBRARY_DIRS}
)

##### kpdfcore (static) #########################

tde_add_library( kpdfcore STATIC_PIC AUTOMOC
  SOURCES
    document.cpp link.cpp page.cpp pagetransition.cpp
  CXX_FEATURES ${POPPLER_CXX_FEATURES}
  LINK ${POPPLER_LIBRARIES}
  DEPENDENCIES kpdfconf-static
)
