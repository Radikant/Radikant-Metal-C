# ---- Test Executables ----
add_executable(EXP-METAL example_metal.c)
add_executable(EXP-HIGH-LEVEL example_high_level.c)
add_executable(EXP-KITCHEN example_kitchen.c)
add_executable(EXP-3D example_3D.c)
add_executable(EXP-INPUT example_input.c)
add_executable(EXP-BOUNCING example_bouncing_balls.c)

target_link_libraries(EXP-METAL PRIVATE Radikant-Metal-C "-framework Cocoa" "-framework QuartzCore")
target_link_libraries(EXP-HIGH-LEVEL PRIVATE Radikant-Metal-C "-framework Cocoa" "-framework QuartzCore")
target_link_libraries(EXP-KITCHEN PRIVATE Radikant-Metal-C "-framework Cocoa" "-framework QuartzCore")
target_link_libraries(EXP-3D PRIVATE Radikant-Metal-C "-framework Cocoa" "-framework QuartzCore")
target_link_libraries(EXP-INPUT PRIVATE Radikant-Metal-C "-framework Cocoa" "-framework QuartzCore")
target_link_libraries(EXP-BOUNCING PRIVATE Radikant-Metal-C "-framework Cocoa" "-framework QuartzCore")
