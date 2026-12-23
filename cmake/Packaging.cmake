# ===== Packaging.cmake =====

# ===== Installation =====
install(
  TARGETS eyescanner_exe
  RUNTIME DESTINATION "usr/lib/eyescanner"
)

# ===== Executable Command =====
set(LINK "${CMAKE_CURRENT_BINARY_DIR}/eyescanner-command")
file(CREATE_LINK "/usr/lib/eyescanner/eyescanner" "${LINK}" SYMBOLIC)
install(FILES "${LINK}" DESTINATION "usr/bin" RENAME "eyescanner")

# ===== Configuration =====
# ----- Configuration -----
install(
  FILES "${ROOT_DIR}/config.release.yml"
  DESTINATION "etc/eyescanner"
  RENAME "config.yml"
)

# ----- Database -----
install(
  DIRECTORY
  DESTINATION "var/lib/eyescanner/database"
  DIRECTORY_PERMISSIONS
    OWNER_READ
    OWNER_WRITE
    OWNER_EXECUTE
)

# ----- Authentication -----
install(
  FILES "${ROOT_DIR}/auth.release.json"
  DESTINATION "etc/eyescanner"
  RENAME "auth.json"
  PERMISSIONS OWNER_READ OWNER_WRITE
)

# ===== OpenCV Runtime Library =====
get_target_property(
  OPENCV_LIBRARY
  CONAN_LIB::opencv-armv8_opencv_world_RELEASE
  IMPORTED_LOCATION_RELEASE
)

get_filename_component(
  OPENCV_LIBRARY_REAL
  "${OPENCV_LIBRARY}"
  REALPATH
)

execute_process(
  COMMAND readelf -d "${OPENCV_LIBRARY_REAL}"
  OUTPUT_VARIABLE OPENCV_DYNAMIC_INFO
  COMMAND_ERROR_IS_FATAL ANY
)

string(
  REGEX MATCH
  "SONAME[^]]*\\[([^]]+)\\]"
  OPENCV_SONAME_MATCH
  "${OPENCV_DYNAMIC_INFO}"
)

set(OPENCV_SONAME "${CMAKE_MATCH_1}")

install(
  FILES "${OPENCV_LIBRARY_REAL}"
  DESTINATION "usr/lib/eyescanner"
  RENAME "${OPENCV_SONAME}"
)

# ===== Debian Package =====
set(CPACK_GENERATOR "DEB")

set(CPACK_PACKAGE_NAME "eyescanner")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "EyeScanner Application")

set(CPACK_DEBIAN_PACKAGE_MAINTAINER "Mrgi23")
set(CPACK_DEBIAN_PACKAGE_ARCHITECTURE "arm64")
set(CPACK_DEBIAN_FILE_NAME "DEB-DEFAULT")

set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
set(CPACK_PACKAGING_INSTALL_PREFIX "/")

set(CPACK_PACKAGE_DIRECTORY "${OUTPUT_DIR}")

# ===== Debian Configuration Files =====
set(CPACK_DEBIAN_PACKAGE_CONTROL_STRICT_PERMISSION TRUE)

set(CONFFILES_PATH "${CMAKE_CURRENT_BINARY_DIR}/conffiles")
file(
  WRITE "${CONFFILES_PATH}"
  "/etc/eyescanner/config.yml\n"
  "/etc/eyescanner/auth.json\n"
)

# ----- Post-installation Script -----
set(POSTINST_PATH "${CMAKE_CURRENT_LIST_DIR}/postinst")
set(CPACK_DEBIAN_PACKAGE_CONTROL_EXTRA "${CONFFILES_PATH};${POSTINST_PATH}")

include(CPack)
