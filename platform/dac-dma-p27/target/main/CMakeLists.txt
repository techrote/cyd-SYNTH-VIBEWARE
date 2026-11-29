if(NOT IS_DIRECTORY "${CONSUMER_DIR}")
  message(FATAL_ERROR "Exact Grimoire consumer directory required")
endif()
idf_component_register(SRCS "main.cpp" INCLUDE_DIRS "../.." "${CONSUMER_DIR}" REQUIRES esp_driver_dac)
target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_17)
target_link_options(${COMPONENT_LIB} INTERFACE
  "-Wl,-u,cyd_dma_worker_start" "-Wl,-u,cyd_dma_worker_stop"
  "-Wl,-u,cyd_dma_stage_block" "-Wl,-u,cyd_dma_stage_touch" "-Wl,-u,cyd_dma_stage_rows")
