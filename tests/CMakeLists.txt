# Keep assert-based tests active in Release builds too.
if(MSVC)
    add_compile_options(/UNDEBUG)
else()
    add_compile_options(-UNDEBUG)
endif()

# RecoverySuite Tests
enable_testing()

# Google Test would be found here in a real implementation
# For now, we'll create a simple test that doesn't require external dependencies

add_executable(RecoverySuite_BasicTest
    test_basic.cpp
)

# Link with core libraries
target_link_libraries(RecoverySuite_BasicTest
    PRIVATE
        RecoverySuite_Core
        RecoverySuite_Logging
)

# Add the test to CTest
add_test(NAME RecoverySuite_BasicTest
         COMMAND RecoverySuite_BasicTest)

# Disk module test
add_executable(RecoverySuite_DiskTest
    test_disk.cpp
)

# Link with core and disk libraries
target_link_libraries(RecoverySuite_DiskTest
    PRIVATE
        RecoverySuite_Core
        RecoverySuite_Disk
)

# Add the test to CTest
add_test(NAME RecoverySuite_DiskTest
         COMMAND RecoverySuite_DiskTest)

# Device read-ahead cache test
add_executable(test_read_ahead
    test_read_ahead.cpp
)

target_link_libraries(test_read_ahead
    PRIVATE
        RecoverySuite_Disk
)

add_test(NAME test_read_ahead
         COMMAND test_read_ahead)

# Storage module test
add_executable(RecoverySuite_StorageTest
    test_storage.cpp
)

# Link with core and storage libraries
target_link_libraries(RecoverySuite_StorageTest
    PRIVATE
        RecoverySuite_Core
        RecoverySuite_Storage
)

# Add the test to CTest
add_test(NAME RecoverySuite_StorageTest
         COMMAND RecoverySuite_StorageTest)

# Partition module test
add_executable(test_partition_mbr
    test_partition_mbr.cpp
)

# Link with core, disk, and partition libraries
target_link_libraries(test_partition_mbr
    PRIVATE
        RecoverySuite_Core
        RecoverySuite_Disk
        RecoverySuite_Partition
)

# Add the test to CTest
add_test(NAME test_partition_mbr
         COMMAND test_partition_mbr)

# GPT module test
add_executable(test_gpt
    test_gpt.cpp
)

# Link with core, disk, and partition libraries
target_link_libraries(test_gpt
    PRIVATE
        RecoverySuite_Core
        RecoverySuite_Disk
        RecoverySuite_Partition
)

# Add the test to CTest
add_test(NAME test_gpt
         COMMAND test_gpt)

# FAT module test
add_executable(test_fat
    test_fat.cpp
)

# Link with core, disk, and filesystem libraries
target_link_libraries(test_fat
    PRIVATE
        RecoverySuite_Core
        RecoverySuite_Disk
        RecoverySuite_Filesystem
)

# Add the test to CTest
add_test(NAME test_fat
         COMMAND test_fat)

# Carving robustness test
add_executable(test_carving_robustness
    test_carving_robustness.cpp
)

# Link with core, disk, and recovery libraries
target_link_libraries(test_carving_robustness
    PRIVATE
        RecoverySuite_Core
        RecoverySuite_Disk
        RecoverySuite_Recovery
)

# Add the test to CTest
add_test(NAME test_carving_robustness
         COMMAND test_carving_robustness)
# Fails by timing out if unterminated signatures make carving quadratic again.
set_tests_properties(test_carving_robustness PROPERTIES TIMEOUT 60)

# Output failure handling test
add_executable(test_output_failure_handling
    test_output_failure_handling.cpp
)

# Link with core, disk, and recovery libraries
target_link_libraries(test_output_failure_handling
    PRIVATE
        RecoverySuite_Core
        RecoverySuite_Disk
        RecoverySuite_Recovery
)

# Add the test to CTest
add_test(NAME test_output_failure_handling
         COMMAND test_output_failure_handling)

# Cancellation handling test
add_executable(test_cancellation_handling
    test_cancellation_handling.cpp
)

# Link with core, disk, and recovery libraries
target_link_libraries(test_cancellation_handling
    PRIVATE
        RecoverySuite_Core
        RecoverySuite_Disk
        RecoverySuite_Recovery
)

# Add the test to CTest
add_test(NAME test_cancellation_handling
         COMMAND test_cancellation_handling)

# Recovery service test
add_executable(test_recovery_service
    test_recovery_service/test_recovery_service.cpp
)

# Link with core, disk, recovery, and application libraries
target_link_libraries(test_recovery_service
    PRIVATE
        RecoverySuite_Core
        RecoverySuite_Disk
        RecoverySuite_Recovery
        RecoverySuite_Application
)

# Add the test to CTest
add_test(NAME test_recovery_service
         COMMAND test_recovery_service)

# Filesystem detector test
add_executable(test_filesystem_detector
    test_filesystem_detector/test_filesystem_detector.cpp
)

# Link with core, disk, and recovery libraries
target_link_libraries(test_filesystem_detector
    PRIVATE
        RecoverySuite_Core
        RecoverySuite_Disk
        RecoverySuite_Recovery
)

# Add the test to CTest
add_test(NAME test_filesystem_detector
         COMMAND test_filesystem_detector)

# Disk reader interface test
add_executable(test_disk_reader_interface
    test_disk_reader_interface/test_disk_reader_interface.cpp
)

# Link with core and disk libraries
target_link_libraries(test_disk_reader_interface
    PRIVATE
        RecoverySuite_Core
        RecoverySuite_Disk
)

# Add the test to CTest
add_test(NAME test_disk_reader_interface
         COMMAND test_disk_reader_interface)

# Filesystem analysis test
add_executable(test_filesystem_analysis
    test_filesystem_analysis/test_filesystem_analysis.cpp
)

# Link with core, disk, and recovery libraries
target_link_libraries(test_filesystem_analysis
    PRIVATE
        RecoverySuite_Core
        RecoverySuite_Disk
        RecoverySuite_Recovery
)

# Add the test to CTest
add_test(NAME test_filesystem_analysis
         COMMAND test_filesystem_analysis)

# Metadata recovery security test
    add_executable(test_metadata_recovery_security
        test_metadata_recovery_security/test_metadata_recovery_security.cpp
    )

    # Link with core, disk, and recovery libraries
    target_link_libraries(test_metadata_recovery_security
        PRIVATE
        RecoverySuite_Core
        RecoverySuite_Disk
        RecoverySuite_Recovery
    )

    # Add the test to CTest
    add_test(NAME test_metadata_recovery_security
             COMMAND test_metadata_recovery_security)

# Application layer readiness test
    add_executable(test_application_layer_readiness
        test_application_layer_readiness/test_application_layer_readiness.cpp
    )

    # Link with core, disk, recovery, application, and logging libraries
    target_link_libraries(test_application_layer_readiness
        PRIVATE
        RecoverySuite_Core
        RecoverySuite_Disk
        RecoverySuite_Recovery
        RecoverySuite_Application
        RecoverySuite_Logging
    )

    # Add the test to CTest
    add_test(NAME test_application_layer_readiness
             COMMAND test_application_layer_readiness)

# Phase 13D Product Integration Validation Test
    add_executable(test_phase13d_product_integration
        test_phase13d_product_integration.cpp
    )

    # Link with core, disk, recovery, application, and filesystem libraries
    target_link_libraries(test_phase13d_product_integration
        PRIVATE
        RecoverySuite_Core
        RecoverySuite_Disk
        RecoverySuite_Recovery
        RecoverySuite_Application
        RecoverySuite_Filesystem
    )

    # Add the test to CTest
    add_test(NAME test_phase13d_product_integration
             COMMAND test_phase13d_product_integration)

# GUI interface simulation test
    add_executable(test_gui_interface_simulation
        test_application_layer_readiness/test_gui_interface_simulation.cpp
    )

    # Link with core, disk, recovery, application, and logging libraries
    target_link_libraries(test_gui_interface_simulation
        PRIVATE
        RecoverySuite_Core
        RecoverySuite_Disk
        RecoverySuite_Recovery
        RecoverySuite_Application
        RecoverySuite_Logging
    )

    # Add the test to CTest
    add_test(NAME test_gui_interface_simulation
             COMMAND test_gui_interface_simulation)

# CLI test
add_executable(RecoverySuite_CLI_Test
    test_cli/test_cli.cpp
    ${CMAKE_SOURCE_DIR}/src/CLI/CLIHandler.cpp
)

target_include_directories(RecoverySuite_CLI_Test
    PRIVATE
        ${CMAKE_SOURCE_DIR}/src/CLI
)

target_link_libraries(RecoverySuite_CLI_Test
    PRIVATE
        RecoverySuite_Application
        RecoverySuite_Logging
        RecoverySuite_Config
        RecoverySuite_Utilities
        RecoverySuite_Core
        RecoverySuite_Disk
        RecoverySuite_Recovery
)

# Add the test to CTest
add_test(NAME RecoverySuite_CLI_Test
         COMMAND RecoverySuite_CLI_Test)

# GUI state management test
add_executable(test_gui_state_management
    test_gui_state_management.cpp
)

# Link with core and GUI libraries
target_link_libraries(test_gui_state_management
    PRIVATE
        RecoverySuite_Core
        RecoverySuite_GUI
)

# Add the test to CTest
add_test(NAME test_gui_state_management
         COMMAND test_gui_state_management)

# GUI recovery service test
add_executable(test_gui_recovery_service
    test_gui_recovery_service.cpp
)

# Link with core, disk, recovery, application, GUI, and logging libraries
target_link_libraries(test_gui_recovery_service
    PRIVATE
        RecoverySuite_Core
        RecoverySuite_Disk
        RecoverySuite_Recovery
        RecoverySuite_Application
        RecoverySuite_GUI
        RecoverySuite_Logging
)

# Recovery configuration test
add_executable(test_recovery_configuration
    test_recovery_configuration.cpp
)

# Link with core, disk, recovery, application, and logging libraries
target_link_libraries(test_recovery_configuration
    PRIVATE
        RecoverySuite_Core
        RecoverySuite_Disk
        RecoverySuite_Recovery
        RecoverySuite_Application
        RecoverySuite_Logging
)

# Add the test to CTest
add_test(NAME test_recovery_configuration
         COMMAND test_recovery_configuration)

# Recovery operation progress test
add_executable(test_recovery_operation_progress
    test_recovery_operation_progress.cpp
)

# Link with core, disk, recovery, application, GUI, and logging libraries
target_link_libraries(test_recovery_operation_progress
    PRIVATE
        RecoverySuite_Core
        RecoverySuite_Disk
        RecoverySuite_Recovery
        RecoverySuite_Application
        RecoverySuite_GUI
        RecoverySuite_Logging
)

# Add the test to CTest
add_test(NAME test_recovery_operation_progress
         COMMAND test_recovery_operation_progress)
add_test(NAME test_gui_recovery_service COMMAND test_gui_recovery_service)

set_tests_properties(test_recovery_operation_progress PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)

find_package(Qt6 REQUIRED COMPONENTS Test)
add_executable(test_recovery_results_widget test_recovery_results_widget.cpp)
set_target_properties(test_recovery_results_widget PROPERTIES AUTOMOC ON)
target_link_libraries(test_recovery_results_widget PRIVATE RecoverySuite_GUI RecoverySuite_Application Qt6::Test)
add_test(NAME test_recovery_results_widget COMMAND test_recovery_results_widget)
set_tests_properties(test_recovery_results_widget PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)

add_executable(test_image_recovery test_image_recovery.cpp)
set_target_properties(test_image_recovery PROPERTIES AUTOMOC ON)
target_link_libraries(test_image_recovery PRIVATE RecoverySuite_GUI RecoverySuite_Application Qt6::Test)
add_test(NAME test_image_recovery COMMAND test_image_recovery)
set_tests_properties(test_image_recovery PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)

add_executable(test_cli_image test_cli_image.cpp)
set_target_properties(test_cli_image PROPERTIES AUTOMOC ON)
target_link_libraries(test_cli_image PRIVATE Qt6::Core Qt6::Test)
add_dependencies(test_cli_image RecoverySuite_CLI)
add_test(NAME test_cli_image COMMAND test_cli_image)

add_executable(test_metadata_snapshot test_metadata_snapshot.cpp)
set_target_properties(test_metadata_snapshot PROPERTIES AUTOMOC ON)
target_link_libraries(test_metadata_snapshot PRIVATE RecoverySuite_GUI RecoverySuite_Application Qt6::Test)
add_dependencies(test_metadata_snapshot RecoverySuite_CLI)
if(WIN32)
    add_test(NAME test_metadata_snapshot COMMAND test_metadata_snapshot -o "${CMAKE_CURRENT_BINARY_DIR}/test_metadata_snapshot.qt.txt,txt")
else()
    add_test(NAME test_metadata_snapshot COMMAND test_metadata_snapshot)
endif()
set_tests_properties(test_metadata_snapshot PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)

add_executable(test_fat_files test_fat_files.cpp)
set_target_properties(test_fat_files PROPERTIES AUTOMOC ON)
target_link_libraries(test_fat_files PRIVATE RecoverySuite_GUI RecoverySuite_Application Qt6::Test)
add_dependencies(test_fat_files RecoverySuite_CLI)
add_test(NAME test_fat_files COMMAND test_fat_files)
set_tests_properties(test_fat_files PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)

add_executable(test_disk_recovery test_disk_recovery.cpp)
set_target_properties(test_disk_recovery PROPERTIES AUTOMOC ON)
target_link_libraries(test_disk_recovery PRIVATE RecoverySuite_GUI RecoverySuite_Application Qt6::Test)
add_test(NAME test_disk_recovery COMMAND test_disk_recovery)
set_tests_properties(test_disk_recovery PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)

add_executable(test_ntfs_mft test_ntfs_mft.cpp)
set_target_properties(test_ntfs_mft PROPERTIES AUTOMOC ON)
target_link_libraries(test_ntfs_mft PRIVATE RecoverySuite_GUI RecoverySuite_Application Qt6::Test)
add_dependencies(test_ntfs_mft RecoverySuite_CLI)
add_test(NAME test_ntfs_mft COMMAND test_ntfs_mft)
set_tests_properties(test_ntfs_mft PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)

add_executable(test_recovery_session test_recovery_session.cpp)
set_target_properties(test_recovery_session PROPERTIES AUTOMOC ON)
target_link_libraries(test_recovery_session PRIVATE RecoverySuite_Application Qt6::Test)
add_dependencies(test_recovery_session RecoverySuite_CLI)
if(WIN32)
    add_test(NAME test_recovery_session COMMAND test_recovery_session -o "${CMAKE_CURRENT_BINARY_DIR}/test_recovery_session.qt.txt,txt")
else()
    add_test(NAME test_recovery_session COMMAND test_recovery_session)
endif()

add_executable(test_native_io test_native_io.cpp)
set_target_properties(test_native_io PROPERTIES AUTOMOC ON)
target_link_libraries(test_native_io PRIVATE RecoverySuite_Application Qt6::Test)
if(WIN32)
    add_test(NAME test_native_io COMMAND test_native_io -o "${CMAKE_CURRENT_BINARY_DIR}/test_native_io.qt.txt,txt")
else()
    add_test(NAME test_native_io COMMAND test_native_io)
endif()
