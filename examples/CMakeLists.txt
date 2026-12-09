add_executable(network_client         network_client.c ../network.c)
add_executable(network_server         network_server.c ../network.c)
add_executable(network_client_minimal network_client_minimal.c ../network.c)
add_executable(network_server_minimal network_server_minimal.c ../network.c)

add_executable(serial_demo serial_demo.c)

target_include_directories(network_client PUBLIC ..)
target_include_directories(network_server PUBLIC ..)
target_include_directories(network_client_minimal PUBLIC ..)
target_include_directories(network_server_minimal PUBLIC ..)
target_link_libraries(serial_demo PRIVATE serial)
