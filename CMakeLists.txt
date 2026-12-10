
cmake_minimum_required(VERSION 3.21)
project(ChatSphere LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)
qt_standard_project_setup()

# Chat client GUI
qt_add_executable(chat_client_gui WIN32
    frontend/chat_main.cpp
    frontend/chat_window.cpp
    backend/tcp/client/tcp_client.cpp
    backend/common/network_utils.cpp
)

target_link_libraries(chat_client_gui PRIVATE Qt6::Widgets ws2_32)

# Server dashboard
qt_add_executable(chat_server_dashboard WIN32
    frontend/dashboard_main.cpp
    frontend/dashboard_window.cpp
    backend/tcp/tcp_server.cpp
    backend/udp/server/udp_server.cpp
    backend/common/network_utils.cpp
)

target_link_libraries(chat_server_dashboard PRIVATE Qt6::Widgets ws2_32)
