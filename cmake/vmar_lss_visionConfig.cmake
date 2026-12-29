# H08A_R1_FIND_DEPENDENCY
include(CMakeFindDependencyMacro)
# H04M_DEPENDENCY
if(EXISTS "${CMAKE_CURRENT_LIST_DIR}/vision_mlp_required.cmake")
  include("${CMAKE_CURRENT_LIST_DIR}/vision_mlp_required.cmake")
endif()
# H04A_DEPENDENCIES
include(CMakeFindDependencyMacro)
find_dependency(vmar_prototypes 0.3.5 CONFIG)
find_dependency(vmar_image CONFIG)
include("${CMAKE_CURRENT_LIST_DIR}/visionTargets.cmake")
