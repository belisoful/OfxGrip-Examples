# Resolve's sample plug-ins, written as native OfxGrip effects.

# resolve_port(<name> [ENTRY <entry> KERNELS <folder>/<kernel>.slang ...]): builds <name>/<name>.cpp.
function(resolve_port name)
  cmake_parse_arguments(PORT "" "ENTRY" "KERNELS" ${ARGN})
  string(TOLOWER "${name}" _lower)
  ofxgrip_add_plugin(NAME Resolve${name} IDENTIFIER com.belisoful.ofxgrip.examples.resolve.${_lower} SOURCES ${name}/${name}.cpp)
  if(PORT_KERNELS)
    ofxgrip_add_kernels(TARGET ofxgrip_plugin_Resolve${name} KERNELS ${PORT_KERNELS} ENTRY ${PORT_ENTRY})
  endif()
  set_property(GLOBAL APPEND PROPERTY EXAMPLES_PORTS Resolve${name})
endfunction()

resolve_port(Gain ENTRY scale KERNELS Gain/ScaleKernel.slang)
resolve_port(DissolveTransition)
# Both read three frames with one kernel.
resolve_port(TemporalBlur ENTRY blendFrames KERNELS TemporalBlur/FramesKernel.slang)
resolve_port(RandomFrameAccess ENTRY blendFrames KERNELS TemporalBlur/FramesKernel.slang)
