include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

set(DOPXX_CMAKE_INSTALL_DIR
    "${CMAKE_INSTALL_LIBDIR}/cmake/dopxx"
)

install(TARGETS dopxx
    EXPORT dopxxTargets
    FILE_SET HEADERS
        DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
)

install(EXPORT dopxxTargets
    FILE dopxxConfigTargets.cmake
    NAMESPACE dopxx::
    DESTINATION "${DOPXX_CMAKE_INSTALL_DIR}"
)

configure_package_config_file(
    "${CMAKE_CURRENT_LIST_DIR}/dopxxConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/dopxxConfig.cmake"
    INSTALL_DESTINATION "${DOPXX_CMAKE_INSTALL_DIR}"
)

write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/dopxxConfigVersion.cmake"
    VERSION "${PROJECT_VERSION}"
    COMPATIBILITY SameMajorVersion
)

install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/dopxxConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/dopxxConfigVersion.cmake"
    DESTINATION "${DOPXX_CMAKE_INSTALL_DIR}"
)

include(CPack)
