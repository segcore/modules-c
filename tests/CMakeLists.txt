# Function to create tests
function(test target_name)
    add_executable("${target_name}" "${ARGN}")
    target_include_directories("${target_name}" PRIVATE ..)
    add_test(NAME "${target_name}" COMMAND "${target_name}")
endfunction()

# testing.h tests
test(testing_h_positive ./testing_h_positive.c)
test(testing_h_negative ./testing_h_negative.c)
test(testing_h_exit ./testing_h_exit.c)
set_property(TEST testing_h_exit PROPERTY WILL_FAIL true)

test(test_network          ./test_network.c)
test(test_network_shutdown ./test_network_shutdown.c)
test(test_network_timeout  ./test_network_timeout.c)
target_link_libraries(test_network          PRIVATE network)
target_link_libraries(test_network_shutdown PRIVATE network)
target_link_libraries(test_network_timeout  PRIVATE network)

if(UNIX)
    test(test_serial ./test_serial.c)
    target_link_libraries(test_serial PRIVATE serial pty_lib)
endif()
