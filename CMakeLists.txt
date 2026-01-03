cmake_minimum_required(VERSION 3.10)
project(LuaDevTools VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find Lua
find_package(Lua REQUIRED)

# Source files
set(SOURCES
    dllmain.cpp
    lua_dev_tools.cpp
)

set(HEADERS
    lua_dev_tools.h
    json.hpp
)

# Create DLL
add_library(${PROJECT_NAME} SHARED ${SOURCES} ${HEADERS})

# Include directories
target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${LUA_INCLUDE_DIR}
)

# Link libraries
target_link_libraries(${PROJECT_NAME} PRIVATE
    ${LUA_LIBRARIES}
    comctl32
    gdi32
    user32
)

# Windows-specific settings
if(WIN32)
    target_compile_definitions(${PROJECT_NAME} PRIVATE
        WIN32_LEAN_AND_MEAN
        _UNICODE
        UNICODE
    )
    
    # Set output name
    set_target_properties(${PROJECT_NAME} PROPERTIES
        OUTPUT_NAME "lua_dev_tools"
        PREFIX ""
    )
endif()

# Install
install(TARGETS ${PROJECT_NAME}
    RUNTIME DESTINATION bin
    LIBRARY DESTINATION lib
)
