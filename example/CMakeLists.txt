# ---- Test Executables ----
add_executable(EXP-METAL example_metal.c)
add_executable(EXP-HIGH-LEVEL example_high_level.c)
add_executable(EXP-KITCHEN example_kitchen.c)

# ---- Link Executables ----
target_link_libraries(EXP-METAL PRIVATE Radikant-Metal-C "-framework Cocoa" "-framework QuartzCore")
target_link_libraries(EXP-HIGH-LEVEL PRIVATE Radikant-Metal-C "-framework Cocoa" "-framework QuartzCore")
target_link_libraries(EXP-KITCHEN PRIVATE Radikant-Metal-C "-framework Cocoa" "-framework QuartzCore")
