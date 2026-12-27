# Ports of FxGrip-Examples. Each example has two bundles: one on the FxGrip adapter and one native.

# fxgrip_port(<name> [ENTRY <entry> KERNELS <kernel>.slang ...]): builds <name>/Adapter/<name>.cpp and
# <name>/Native/<name>.cpp. Both embed the kernels in <name>, and
# carry the files of <name>/Resources.
function(fxgrip_port name)
  cmake_parse_arguments(PORT "" "ENTRY" "KERNELS" ${ARGN})
  string(TOLOWER "${name}" _lower)
  foreach(_kind Adapter Native)
    string(TOLOWER "${_kind}" _kind_lower)
    set(_resources)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${name}/Resources")
      set(_resources RESOURCES ${name}/Resources)
    endif()
    ofxgrip_add_plugin(NAME ${name}${_kind} IDENTIFIER com.belisoful.ofxgrip.examples.${_lower}.${_kind_lower} SOURCES ${name}/${_kind}/${name}.cpp ${_resources})
    target_include_directories(ofxgrip_plugin_${name}${_kind} PRIVATE "${PROJECT_SOURCE_DIR}/Common" ${name})
    if(PORT_KERNELS)
      list(TRANSFORM PORT_KERNELS PREPEND "${name}/" OUTPUT_VARIABLE _kernels)
      ofxgrip_add_kernels(TARGET ofxgrip_plugin_${name}${_kind} KERNELS ${_kernels} ENTRY ${PORT_ENTRY})
    endif()
    set_property(GLOBAL APPEND PROPERTY EXAMPLES_PORTS ${name}${_kind})
  endforeach()
endfunction()

fxgrip_port(FxBrightness ENTRY brighten KERNELS BrightnessKernel.slang)
fxgrip_port(FxTemporalBlur ENTRY addFrames KERNELS TemporalKernel.slang)
fxgrip_port(FxPictureInPicture ENTRY overlay KERNELS OverlayKernel.slang)
fxgrip_port(FxShape ENTRY drawShapes KERNELS ShapeKernel.slang)
fxgrip_port(FxGradientCheckerboard ENTRY checker KERNELS CheckerKernel.slang)
fxgrip_port(FxDynamicRegistration ENTRY draw KERNELS PresetKernel.slang SimpleScaleKernel.slang)
fxgrip_port(FxBrightnessAnalysis ENTRY equalize KERNELS EqualizeKernel.slang)
fxgrip_port(FxTimeCodeGenerator ENTRY timeCode KERNELS TimeCodeKernel.slang TimeCodeWellKernel.slang)
fxgrip_port(FxSimpleColorCorrector ENTRY colorize KERNELS ColorKernel.slang)
fxgrip_port(Fx3DBox ENTRY drawBox KERNELS BoxKernel.slang)
