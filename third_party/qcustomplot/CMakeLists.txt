add_library(qcustomplot STATIC qcustomplot.cpp qcustomplot.h)
set_target_properties(qcustomplot PROPERTIES AUTOMOC ON)
target_link_libraries(qcustomplot PUBLIC Qt6::Widgets Qt6::PrintSupport)
target_include_directories(qcustomplot PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
