cmake_minimum_required(VERSION 3.16)

project(Radikant-Metal-C VERSION 0.1.0 LANGUAGES C OBJC)

find_library(FOUNDATION_LIBRARY Foundation)
find_library(METAL_LIBRARY Metal)

set(SOURCES
	SRC/lowlevel/reflection/argument.m
	SRC/lowlevel/reflection/pointer_type.m
	SRC/lowlevel/reflection/descriptor.m
	SRC/lowlevel/compute/compute-pipeline.m
	SRC/lowlevel/kernels/attribute.m
	SRC/lowlevel/kernels/attribute_vertex.m
	SRC/lowlevel/kernels/constant_values.m
	SRC/lowlevel/kernels/compile-opts.m
	SRC/lowlevel/kernels/function.m
	SRC/lowlevel/kernels/library.m
	SRC/lowlevel/memory/buffer.m
	SRC/lowlevel/memory/heap-descriptor.m
	SRC/lowlevel/memory/heap.m
	SRC/lowlevel/memory/vertex.m
	SRC/lowlevel/rendering/depthstencil.m
	SRC/lowlevel/rendering/rpass.m
	SRC/lowlevel/rendering/rpip.m
	SRC/lowlevel/utils/conversion.m
	SRC/lowlevel/argument_descriptor.m
	SRC/lowlevel/argument_encoder.m
	SRC/lowlevel/cmt.m
	SRC/lowlevel/command_buf.m
	SRC/lowlevel/command_buf_indirect.m
	SRC/lowlevel/command_queue.m
	SRC/lowlevel/command_enc.m
	SRC/lowlevel/command_enc_render.m
	SRC/lowlevel/command_enc_compute.m
	SRC/lowlevel/command_enc_blit.m
	SRC/lowlevel/device.m
	SRC/lowlevel/error.m
	SRC/lowlevel/event.m
	SRC/lowlevel/resource.m

	# Public API
	SRC/radikant_renderer.c
	SRC/dimensions.c
	SRC/input.c
)

add_library(Radikant-Metal-C SHARED ${SOURCES})

target_include_directories(Radikant-Metal-C PUBLIC 
    SRC
    include
    include/project
)

target_link_libraries(Radikant-Metal-C PUBLIC 
    ${FOUNDATION_LIBRARY} 
    ${METAL_LIBRARY}
)

set_target_properties(Radikant-Metal-C PROPERTIES
    OUTPUT_NAME "radikant_renderer_c"
    VERSION ${PROJECT_VERSION}
    SOVERSION 1
)

if(NOT PROJECT_IS_TOP_LEVEL)
    return() 
endif()

enable_testing()
add_subdirectory(test)
add_subdirectory(example)