idf_component_register(SRCS "main.cpp" INCLUDE_DIRS "../.." REQUIRES esp_timer)
target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_17)
target_link_options(${COMPONENT_LIB} INTERFACE
  "-Wl,-u,cyd_clock_empty" "-Wl,-u,cyd_clock_begin" "-Wl,-u,cyd_clock_record")
