# H08a: self-contained static archive of the Vision document adapter and
# the source-based LSS/PLN dependencies. Image and Prototypes remain external.
option(VMAR_LV_BUILD_DOCUMENT_BUNDLE "Install document API with bundled LSS sources" OFF)
if(VMAR_LV_BUILD_DOCUMENT_BUNDLE)
  if(NOT VMAR_LV_WITH_LEXICO OR NOT DEFINED _lv_sources)
    message(FATAL_ERROR "Document bundle requires VMAR_LV_WITH_LEXICO=ON")
  endif()
  set(_lv_bundle_sources
    src/lexical.c src/lattice.c src/document.c src/visual_document.c
    src/pixel_document.c src/auto_line.c src/touching.c
    "${_lv_sources}/vMAR.LSS/src/lss.c"
    "${_lv_sources}/vMAR.LSS/src/infra.c"
    "${_lv_sources}/vMAR.LSS/src/exchange.c"
    "${_lv_sources}/vMAR.LSS/src/context.c"
    "${_lv_sources}/vMAR.LSS.ES/src/resources.c"
    "${_lv_sources}/vMAR.LSS.Lexico/src/lexico.c")
  foreach(_name pln syntax pln_syntax coref alcance evidence_h23 semantic_h23 qualification_h23)
    list(APPEND _lv_bundle_sources "${_lv_sources}/vMAR.LSS.PLN/src/${_name}.c")
  endforeach()
  add_library(vmar_lv_document_bundle STATIC ${_lv_bundle_sources})
  set_target_properties(vmar_lv_document_bundle PROPERTIES EXPORT_NAME document
    C_STANDARD 23 C_STANDARD_REQUIRED YES C_EXTENSIONS NO POSITION_INDEPENDENT_CODE YES)
  add_library(vmar_lss_vision::document ALIAS vmar_lv_document_bundle)
  target_include_directories(vmar_lv_document_bundle PRIVATE
    "${_lv_sources}/vMAR.LSS/include"
    "${_lv_sources}/vMAR.LSS.ES/include"
    "${_lv_sources}/vMAR.LSS.Lexico/include"
    "${_lv_sources}/vMAR.LSS.PLN/include")
  target_link_libraries(vmar_lv_document_bundle PUBLIC vmar_lss_vision)
  if(UNIX)
    target_link_libraries(vmar_lss_vision PUBLIC m)
    target_link_libraries(vmar_lv_document_bundle PUBLIC m)
  endif()
  install(TARGETS vmar_lv_document_bundle EXPORT visionTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
  install(FILES "${_lv_sources}/vMAR.LSS/include/vmar_lss/lss.h"
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/vmar_lss)
  foreach(_provider vMAR.LSS vMAR.LSS.ES vMAR.LSS.Lexico vMAR.LSS.PLN)
    install(FILES "${_lv_sources}/${_provider}/LICENSE"
      DESTINATION ${CMAKE_INSTALL_DATADIR}/vmar_lss_vision/licenses/${_provider}
      OPTIONAL)
  endforeach()
endif()

write_basic_package_version_file(
  "${CMAKE_CURRENT_BINARY_DIR}/vmar_lss_visionConfigVersion.cmake"
  VERSION "${PROJECT_VERSION}" COMPATIBILITY SameMinorVersion)
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/vmar_lss_visionConfigVersion.cmake"
  DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/vmar_lss_vision")
