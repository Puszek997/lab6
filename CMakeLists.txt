cmake_minimum_required(VERSION 4.2.3)

project(
    lab6
    LANGUAGES C
    VERSION 0.1.0
)

add_executable(${PROJECT_NAME} main.c)
add_executable(${PROJECT_NAME}s server.c)
add_executable(${PROJECT_NAME}c client.c)

set_target_properties(
    ${PROJECT_NAME}
    PROPERTIES
    C_STANDARD 23
    C_EXTENSIONS OFF
    C_STANDARD_REQUIRED ON
    COMPILE_WARNING_AS_ERROR ON
)

target_compile_options(
    ${PROJECT_NAME}
    PRIVATE
    -Wall -Wshadow -Wno-unused-parameter
    -Wno-unused-const-variable -fsanitize=address,undefined
    -Wno-macro-redefined
    -fno-omit-frame-pointer
)

target_link_options(
    ${PROJECT_NAME}
    PRIVATE
    -fsanitize=address,undefined
)

set_target_properties(
    ${PROJECT_NAME}s
    PROPERTIES
    C_STANDARD 23
    C_EXTENSIONS OFF
    C_STANDARD_REQUIRED ON
    COMPILE_WARNING_AS_ERROR ON
)

# ---

# target_compile_options(
#     ${PROJECT_NAME}s
#     PRIVATE
#     -Wall -Wshadow -Wno-unused-parameter
#     -Wno-unused-const-variable -fsanitize=address,undefined
#     -Wno-macro-redefined
#     -fno-omit-frame-pointer
# )

# target_link_options(
#     ${PROJECT_NAME}s
#     PRIVATE
#     -fsanitize=address,undefined
# )

# set_target_properties(
#     ${PROJECT_NAME}c
#     PROPERTIES
#     C_STANDARD 23
#     C_EXTENSIONS OFF
#     C_STANDARD_REQUIRED ON
#     COMPILE_WARNING_AS_ERROR ON
# )

# target_compile_options(
#     ${PROJECT_NAME}c
#     PRIVATE
#     -Wall -Wshadow -Wno-unused-parameter
#     -Wno-unused-const-variable -fsanitize=address,undefined
#     -Wno-macro-redefined
#     -fno-omit-frame-pointer
# )

# target_link_options(
#     ${PROJECT_NAME}c
#     PRIVATE
#     -fsanitize=address,undefined
# )
