# One bundle for each base class of OfxGrip's native layer.

# example(<name>): builds <name>/<name>.cpp into <name>.ofx.bundle.
function(example name)
  string(TOLOWER "${name}" _lower)
  ofxgrip_add_plugin(NAME ${name} IDENTIFIER com.belisoful.ofxgrip.examples.${_lower} SOURCES ${name}/${name}.cpp)
  target_include_directories(ofxgrip_plugin_${name} PRIVATE "${PROJECT_SOURCE_DIR}/Common")
endfunction()

example(Exposure)
example(Ramp)
example(Wipe)
example(Speed)
example(Move)
example(Vignette)
ofxgrip_add_kernels(TARGET ofxgrip_plugin_Vignette KERNELS Vignette/VignetteKernel.slang ENTRY vignette)
example(Models)
example(Snow)
example(VectorScale)
