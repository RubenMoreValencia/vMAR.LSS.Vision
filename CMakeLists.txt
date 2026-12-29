cmake_minimum_required(VERSION 3.21)
project(vmar_lss_vision VERSION 0.1.0 LANGUAGES C)
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)
add_library(vmar_lss_vision src/vision.c)
add_library(vmar_lss_vision::vision ALIAS vmar_lss_vision)
set_target_properties(vmar_lss_vision PROPERTIES C_STANDARD 23 C_STANDARD_REQUIRED YES
    C_EXTENSIONS NO EXPORT_NAME vision POSITION_INDEPENDENT_CODE YES)
target_include_directories(vmar_lss_vision PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
option(VMAR_LV_BUILD_TESTS "Build contract tests" ON)
if(VMAR_LV_BUILD_TESTS)
  enable_testing()
  add_executable(test_vision tests/test_vision.c)
  target_link_libraries(test_vision PRIVATE vmar_lss_vision)
  add_test(NAME vision_contract COMMAND test_vision)
endif()
install(TARGETS vmar_lss_vision EXPORT visionTargets
  ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR} PATTERN ".DS_Store" EXCLUDE)
install(EXPORT visionTargets FILE visionTargets.cmake NAMESPACE vmar_lss_vision::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/vmar_lss_vision)
install(FILES cmake/vmar_lss_visionConfig.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/vmar_lss_vision)
if(VMAR_LV_BUILD_TESTS)
  add_executable(vision_probe tests/probe.c)
  target_link_libraries(vision_probe PRIVATE vmar_lss_vision)
endif()

# H02_LAYOUT
target_sources(vmar_lss_vision PRIVATE src/layout.c)

if(VMAR_LV_BUILD_TESTS)
    add_executable(test_layout tests/test_layout.c)
    target_link_libraries(test_layout PRIVATE vmar_lss_vision)
    add_test(NAME layout_contract COMMAND test_layout)
endif()


# H02_2_SAUVOLA
target_sources(vmar_lss_vision PRIVATE src/sauvola.c)
if(UNIX)
  target_link_libraries(vmar_lss_vision PUBLIC m)
endif()
if(VMAR_LV_BUILD_TESTS)
  add_executable(test_sauvola tests_sauvola.c)
  target_link_libraries(test_sauvola PRIVATE vmar_lss_vision)
  add_test(NAME sauvola_contract COMMAND test_sauvola)
endif()

# H02_3_GLYPH
target_sources(vmar_lss_vision PRIVATE src/glyph_layout.c)
if(VMAR_LV_BUILD_TESTS)
  add_executable(test_glyph_layout test_glyph_layout.c)
  target_link_libraries(test_glyph_layout PRIVATE vmar_lss_vision)
  add_test(NAME glyph_layout_contract COMMAND test_glyph_layout)
endif()

# H02_4_SPLIT
target_sources(vmar_lss_vision PRIVATE src/split.c)
if(VMAR_LV_BUILD_TESTS)
  add_executable(test_split test_split.c)
  target_link_libraries(test_split PRIVATE vmar_lss_vision)
  add_test(NAME split_contract COMMAND test_split)
endif()

# H03_TYPOGRAPHY
target_sources(vmar_lss_vision PRIVATE src/typography.c)
if(UNIX)
  target_link_libraries(vmar_lss_vision PUBLIC m)
endif()
if(VMAR_LV_BUILD_TESTS)
  add_executable(test_typography test_typography.c)
  target_link_libraries(test_typography PRIVATE vmar_lss_vision)
  add_test(NAME typography_contract COMMAND test_typography)
endif()

# H04A_VISUAL
find_package(vmar_prototypes 0.3.5 CONFIG REQUIRED)
find_package(vmar_image CONFIG REQUIRED)
target_sources(vmar_lss_vision PRIVATE src/visual.c)
target_link_libraries(vmar_lss_vision PUBLIC vmar_image::image vmar_prototypes::prototypes)
if(VMAR_LV_BUILD_TESTS)
  add_executable(test_visual test_visual.c)
  target_link_libraries(test_visual PRIVATE vmar_lss_vision)
  add_test(NAME visual_contract COMMAND test_visual)
endif()

# H04B_CALIBRATION
target_sources(vmar_lss_vision PRIVATE src/calibrated.c)
if(VMAR_LV_BUILD_TESTS)
  add_executable(test_calibrated test_calibrated.c)
  target_link_libraries(test_calibrated PRIVATE vmar_lss_vision)
  add_test(NAME calibrated_contract COMMAND test_calibrated)
endif()

# H04M_PROJECTION
option(VMAR_LV_WITH_MLP "Experimental MLP projection" OFF)
if(VMAR_LV_WITH_MLP)
  find_package(vMARMLP CONFIG REQUIRED)
  target_sources(vmar_lss_vision PRIVATE src/projection.c)
  target_link_libraries(vmar_lss_vision PUBLIC vmar::mlp)
  target_compile_definitions(vmar_lss_vision PUBLIC VMAR_LV_WITH_MLP=1)
  file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/vision_mlp_required.cmake"
    "find_dependency(vMARMLP CONFIG)
")
  install(FILES "${CMAKE_CURRENT_BINARY_DIR}/vision_mlp_required.cmake"
    DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/vmar_lss_vision")
  if(VMAR_LV_BUILD_TESTS)
    add_executable(test_projection test_projection.c)
    target_link_libraries(test_projection PRIVATE vmar_lss_vision)
    add_test(NAME projection_contract COMMAND test_projection)
  endif()
endif()

# H04MB_COMPARISON
if(VMAR_LV_WITH_MLP)
  target_sources(vmar_lss_vision PRIVATE src/comparison.c)
  if(VMAR_LV_BUILD_TESTS)
    add_executable(test_comparison test_comparison.c)
    target_link_libraries(test_comparison PRIVATE vmar_lss_vision)
    add_test(NAME comparison_contract COMMAND test_comparison)
  endif()
endif()

# H05A_LEXICAL
option(VMAR_LV_WITH_LEXICO "Build source-based lexical adapter" OFF)
if(VMAR_LV_WITH_LEXICO)
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/.providers/sources.lock.json" _lv_lock)
  string(JSON _lv_snapshot GET "${_lv_lock}" snapshot)
  set(_lv_sources "${CMAKE_CURRENT_SOURCE_DIR}/.providers/snapshots/${_lv_snapshot}")
  set(VMAR_LSS_ES_SOURCE_DIR "${_lv_sources}/vMAR.LSS.ES" CACHE PATH "ES sources")
  set(VMAR_LSS_SOURCE_DIR "${_lv_sources}/vMAR.LSS" CACHE PATH "LSS sources")
  set(_lv_resources "${_lv_sources}/vMAR.LSS.ES/resources/es")
  function(lv_add_lexico)
    set(BUILD_TESTING OFF)
    add_subdirectory("${_lv_sources}/vMAR.LSS.Lexico"
      "${CMAKE_CURRENT_BINARY_DIR}/lexico-provider" EXCLUDE_FROM_ALL)
  endfunction()
  # H06A_DOCUMENT
  set(VMAR_LSS_LEXICO_SOURCE_DIR "${_lv_sources}/vMAR.LSS.Lexico" CACHE PATH "Lexico sources")
  function(lv_add_pln)
    set(BUILD_TESTING OFF)
    set(LSS_H13_R_BRIDGE OFF)
    set(LSS_H14_R_BRIDGE OFF)
    add_subdirectory("${_lv_sources}/vMAR.LSS.PLN"
      "${CMAKE_CURRENT_BINARY_DIR}/pln-provider" EXCLUDE_FROM_ALL)
  endfunction()
  lv_add_pln()
  # Build-tree adapter. Packaging with LSS providers is planned for H08.
  add_library(vmar_lv_lex STATIC src/lexical.c)
  target_link_libraries(vmar_lv_lex PUBLIC vmar_lss_vision PRIVATE vmar_lss_lexico)
  target_include_directories(vmar_lv_lex PUBLIC
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>")
  file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/lex_resources.txt" "${_lv_resources}
")
  if(VMAR_LV_BUILD_TESTS)
    add_executable(test_lexical test_lexical.c)
    target_link_libraries(test_lexical PRIVATE vmar_lv_lex)
    add_test(NAME lexical_contract COMMAND test_lexical "${_lv_resources}")
  endif()
endif()

# H05B_LATTICE
if(VMAR_LV_WITH_LEXICO)
  target_sources(vmar_lv_lex PRIVATE src/lattice.c)
  if(VMAR_LV_BUILD_TESTS)
    add_executable(test_lattice test_lattice.c)
    target_link_libraries(test_lattice PRIVATE vmar_lv_lex)
    add_test(NAME lattice_contract COMMAND test_lattice "${_lv_resources}")
  endif()
endif()

# H06A_DOCUMENT_ADAPTER
if(VMAR_LV_WITH_LEXICO)
  add_library(vmar_lv_document STATIC src/document.c)
  target_link_libraries(vmar_lv_document PUBLIC vmar_lss_vision vmar_lss_pln vmar_lss)
  target_include_directories(vmar_lv_document PUBLIC
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>")
  if(VMAR_LV_BUILD_TESTS)
    add_executable(test_document test_document.c)
    target_link_libraries(test_document PRIVATE vmar_lv_document)
    add_test(NAME document_contract COMMAND test_document "${_lv_resources}")
  endif()
endif()

# H06B_SEMANTIC
if(VMAR_LV_WITH_LEXICO AND VMAR_LV_BUILD_TESTS)
  add_executable(test_semantic test_semantic.c)
  target_link_libraries(test_semantic PRIVATE vmar_lv_document)
  add_test(NAME semantic_contract COMMAND test_semantic "${_lv_resources}")
endif()

# H06C_VISUAL_DOCUMENT
if(VMAR_LV_WITH_LEXICO)
  target_sources(vmar_lv_document PRIVATE src/visual_document.c)
  target_link_libraries(vmar_lv_document PUBLIC vmar_lv_lex)
  if(VMAR_LV_BUILD_TESTS)
    add_executable(test_visual_document test_visual_document.c)
    target_link_libraries(test_visual_document PRIVATE vmar_lv_document)
    add_test(NAME visual_document_contract COMMAND test_visual_document "${_lv_resources}")
  endif()
endif()

# H07A_PIXEL_DOCUMENT
if(VMAR_LV_WITH_LEXICO)
  target_sources(vmar_lv_document PRIVATE src/pixel_document.c)
  if(VMAR_LV_BUILD_TESTS)
    add_executable(test_pixel_document test_pixel_document.c)
    target_link_libraries(test_pixel_document PRIVATE vmar_lv_document)
    add_test(NAME pixel_document_contract COMMAND test_pixel_document "${_lv_resources}")
  endif()
endif()

# H07B_AUTO_LINE
if(VMAR_LV_WITH_LEXICO)
  target_sources(vmar_lv_document PRIVATE src/auto_line.c)
  if(VMAR_LV_BUILD_TESTS)
    add_executable(test_auto_line test_auto_line.c)
    target_link_libraries(test_auto_line PRIVATE vmar_lv_document)
    add_test(NAME auto_line_contract COMMAND test_auto_line "${_lv_resources}")
  endif()
endif()

# H07C_TOUCHING
if(VMAR_LV_WITH_LEXICO)
  target_sources(vmar_lv_document PRIVATE src/touching.c)
  if(VMAR_LV_BUILD_TESTS)
    add_executable(test_touching test_touching.c)
    target_link_libraries(test_touching PRIVATE vmar_lv_document)
    add_test(NAME touching_contract COMMAND test_touching "${_lv_resources}")
  endif()
endif()

# H07D_EVALUATION
target_sources(vmar_lss_vision PRIVATE src/evaluation.c)
if(VMAR_LV_BUILD_TESTS)
  add_executable(test_evaluation test_evaluation.c)
  target_link_libraries(test_evaluation PRIVATE vmar_lss_vision)
  add_test(NAME evaluation_contract COMMAND test_evaluation)
endif()

# H07E_ABLATION
add_executable(evaluate_ablation tools/evaluate_ablation.c)
target_link_libraries(evaluate_ablation PRIVATE vmar_lss_vision)
if(VMAR_LV_BUILD_TESTS)
  add_test(NAME ablation_contract COMMAND evaluate_ablation
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/data/ablation_fixture.tsv")
endif()

# H07F_BOOTSTRAP
target_sources(vmar_lss_vision PRIVATE src/bootstrap.c)
if(VMAR_LV_BUILD_TESTS)
  add_executable(test_bootstrap test_bootstrap.c)
  target_link_libraries(test_bootstrap PRIVATE vmar_lss_vision)
  add_test(NAME bootstrap_contract COMMAND test_bootstrap)
endif()

# H07G_DATASET_AUDIT
if(VMAR_LV_BUILD_TESTS)
  find_package(Python3 COMPONENTS Interpreter REQUIRED)
  add_test(NAME dataset_audit_contract COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_dataset_audit.py")
endif()

# H07H_EXPERIMENT
if(VMAR_LV_WITH_LEXICO)
  add_executable(recognize_pgm tools/recognize_pgm.c)
  target_link_libraries(recognize_pgm PRIVATE vmar_lv_document)
  if(VMAR_LV_BUILD_TESTS)
    add_test(NAME experiment_contract COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_experiment.py"
      $<TARGET_FILE:recognize_pgm> "${_lv_resources}"
      "${CMAKE_CURRENT_SOURCE_DIR}/tools/run_experiment.py")
  endif()
endif()

# H08A_DOCUMENT_BUNDLE
include(cmake/document_bundle.cmake)
