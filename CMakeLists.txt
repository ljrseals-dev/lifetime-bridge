cmake_minimum_required(VERSION 3.20)
project(lifetime-bridge VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_library(lifetime
    src/buffer.cpp
)
target_include_directories(lifetime
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)
target_compile_features(lifetime PUBLIC cxx_std_20)

enable_testing()

function(lifetime_test name)
    add_executable(${name} tests/${name}.cpp)
    target_link_libraries(${name} PRIVATE lifetime)
    add_test(NAME ${name} COMMAND ${name})
endfunction()

lifetime_test(test_token_handle)
lifetime_test(test_mapping)
lifetime_test(test_ref_drain)
lifetime_test(test_init_guard)
lifetime_test(test_buffer_lifetime)

# Optional install rules for later packaging
install(TARGETS lifetime
    ARCHIVE DESTINATION lib
    LIBRARY DESTINATION lib
    RUNTIME DESTINATION bin
)
install(DIRECTORY include/ DESTINATION include)