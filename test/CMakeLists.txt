# ---- Test Executables ----
add_executable(TST-METAL test_metal.c)

# ---- Link Executables ----
target_link_libraries(TST-METAL PRIVATE Radikant-Metal-C)


add_test(NAME TST-METAL COMMAND TST-METAL)
