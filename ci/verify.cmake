cmake_minimum_required(VERSION 3.25)

get_filename_component(source_dir "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
# Keep CI outputs under one dedicated directory in the checkout.
set(build_dir "${source_dir}/build-ci")
set(package_dir "${build_dir}/package")
set(dist_dir "${build_dir}/dist")

if(CMAKE_HOST_SYSTEM_NAME STREQUAL "Windows")
    set(archive "rccservice-windows.zip")
    set(archive_flags cf)
    set(archive_format zip)
    set(executable "rccservice.exe")
elseif(CMAKE_HOST_SYSTEM_NAME STREQUAL "Linux")
    set(archive "rccservice-linux.tar.gz")
    set(archive_flags czf)
    set(archive_format gnutar)
    set(executable "rccservice")
else()
    message(FATAL_ERROR "Verification supports native Linux and Windows builds.")
endif()

function(run working_dir)
    execute_process(
        COMMAND ${ARGN}
        WORKING_DIRECTORY "${working_dir}"
        RESULT_VARIABLE result
    )
    if(NOT result STREQUAL "0")
        string(JOIN " " command ${ARGN})
        message(FATAL_ERROR "Command failed (${result}): ${command}")
    endif()
endfunction()

# Remove previous reports and packages so a failed rerun cannot publish stale files.
file(REMOVE_RECURSE "${package_dir}" "${dist_dir}")
file(REMOVE "${build_dir}/ctest.xml")
file(MAKE_DIRECTORY "${build_dir}")

message(STATUS "Configure and build Release")
run("${source_dir}" "${CMAKE_COMMAND}" -S "${source_dir}" -B "${build_dir}" -DCMAKE_BUILD_TYPE=Release)
run("${source_dir}" "${CMAKE_COMMAND}" --build "${build_dir}" --config Release)

message(STATUS "Run the CTest suite")
run("${build_dir}" "${CMAKE_CTEST_COMMAND}" -C Release --output-on-failure
    --no-tests=error --output-junit "${build_dir}/ctest.xml")

message(STATUS "Package and smoke-test the installed executable")
file(MAKE_DIRECTORY "${package_dir}/artifacts" "${package_dir}/extracted")
run("${package_dir}" "${CMAKE_COMMAND}" --install "${build_dir}" --config Release
    --prefix "${package_dir}/stage")
run("${package_dir}" "${CMAKE_COMMAND}" -E tar "${archive_flags}"
    "${package_dir}/artifacts/${archive}" "--format=${archive_format}" stage)
run("${package_dir}/extracted" "${CMAKE_COMMAND}" -E tar xf "${package_dir}/artifacts/${archive}")

set(extracted_executable "${package_dir}/extracted/stage/bin/${executable}")
run("${package_dir}/extracted" "${extracted_executable}" --version)
run("${package_dir}/extracted" "${extracted_executable}" --self-test)
run("${package_dir}/extracted" "${extracted_executable}" --check-config
    --memory-mib 2 --interrupt-budget 10)

file(SHA256 "${package_dir}/artifacts/${archive}" checksum)
file(WRITE "${package_dir}/artifacts/${archive}.sha256" "${checksum}  ${archive}\n")
file(RENAME "${package_dir}/artifacts" "${dist_dir}")
message(STATUS "Verified package and checksum available in ${dist_dir}")
