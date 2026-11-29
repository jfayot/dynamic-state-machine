# CPM Package Lock
# This file should be committed to version control

# CPMPackageProject
CPMDeclarePackage(CPMPackageProject
  NAME PackageProject.cmake
  GITHUB_REPOSITORY TheLartians/PackageProject.cmake
  VERSION 1.13.0
)

# googletest
CPMDeclarePackage(googletest
  NAME googletest
  VERSION 1.18.0
  GITHUB_REPOSITORY google/googletest
  EXCLUDE_FROM_ALL YES
  OPTIONS
    "INSTALL_GTEST OFF"
    "gtest_force_shared_crt ON"
)
