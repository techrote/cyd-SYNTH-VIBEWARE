idf_component_register(SRCS "main.cpp" INCLUDE_DIRS "." "consumer" REQUIRES esp_driver_dac)
target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_17)
target_link_options(${COMPONENT_LIB} INTERFACE
  "-Wl,-u,cyd_dma_worker_start" "-Wl,-u,cyd_dma_worker_stop"
  "-Wl,-u,cyd_dma_shutdown_request" "-Wl,-u,cyd_dma_shutdown_poll"
  "-Wl,-u,cyd_dma_stage_block" "-Wl,-u,cyd_dma_stage_touch" "-Wl,-u,cyd_dma_stage_rows"
  "-Wl,-u,cyd_dma_stage_mute" "-Wl,-u,cyd_dma_stage_capture" "-Wl,-u,cyd_dma_stage_intent"
  "-Wl,-u,cyd_dma_stage_rearm" "-Wl,-u,cyd_dma_stage_lease_poll")
