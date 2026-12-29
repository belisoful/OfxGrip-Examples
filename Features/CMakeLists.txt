# One bundle for each group of features that no other example uses.

# feature(<name> [ENTRY <entry> KERNELS <kernel>.slang ...]): builds <name>/<name>.cpp. A folder
# <name>/Resources goes into the bundle.
function(feature name)
  cmake_parse_arguments(FEATURE "" "ENTRY" "KERNELS" ${ARGN})
  string(TOLOWER "${name}" _lower)
  set(_resources)
  if(IS_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/${name}/Resources")
    set(_resources RESOURCES ${name}/Resources)
  endif()
  ofxgrip_add_plugin(NAME ${name} IDENTIFIER com.belisoful.ofxgrip.examples.${_lower} SOURCES ${name}/${name}.cpp ${_resources})
  target_include_directories(ofxgrip_plugin_${name} PRIVATE "${PROJECT_SOURCE_DIR}/Common")
  if(FEATURE_KERNELS)
    list(TRANSFORM FEATURE_KERNELS PREPEND "${name}/")
    ofxgrip_add_kernels(TARGET ofxgrip_plugin_${name} KERNELS ${FEATURE_KERNELS} ENTRY ${FEATURE_ENTRY})
  endif()
  set_property(GLOBAL APPEND PROPERTY EXAMPLES_PORTS ${name})
endfunction()

feature(Product)
feature(Bounce)
feature(Trail)
feature(Grade ENTRY grade KERNELS GradeKernel.slang)
feature(Cutout)
feature(Follow)
feature(Remote)
feature(Title)
