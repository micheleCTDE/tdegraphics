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

include_directories(
  ${CMAKE_CURRENT_BINARY_DIR}/../..
  ${CMAKE_CURRENT_SOURCE_DIR}/../..
  ${CMAKE_BINARY_DIR}
  ${CMAKE_SOURCE_DIR}/poppler-tqt
  ${TDE_INCLUDE_DIR}
  ${TQT_INCLUDE_DIRS}
  ${POPPLER_INCLUDE_DIRS}
)

link_directories(
  ${POPPLER_LIBRARY_DIRS}
)

##### generatorpdf (static) #####################

tde_add_library( generatorpdf STATIC_PIC
  SOURCES
    generator_pdf.cpp gp_outputdev.cpp
  CXX_FEATURES ${POPPLER_CXX_FEATURES}
  LINK ${POPPLER_LIBRARIES} poppler-tqt-shared
  DEPENDENCIES kpdfconf-static
)
