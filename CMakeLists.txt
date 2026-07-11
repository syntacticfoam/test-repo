cmake_minimum_required(VERSION 3.20)
project(DebugWindow C)

set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_executable(atest WIN32
	vulkanwindow.c
)

target_include_directories(atest PRIVATE
    "C:/Program Files (x86)/Windows Kits/10/Include/10.0.22621.0/um"
    "C:/Program Files (x86)/Windows Kits/10/Include/10.0.22621.0/shared"
)

target_link_libraries(atest PRIVATE
	user32
	gdi32
	hid
)

