idf_component_register(
    SRCS "main.c"
         "ptx_lite/ptx30w_hal.c"   
         "ptx_lite/ptx30w_core.c"  
    INCLUDE_DIRS "." 
                 "ptx_lite"        
    REQUIRES driver freertos esp_timer log
)