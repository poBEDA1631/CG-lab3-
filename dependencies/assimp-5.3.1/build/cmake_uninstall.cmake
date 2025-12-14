IF(NOT EXISTS "D:/VS Code lib/Cg(lab3)/dependencies/assimp-5.3.1/build/install_manifest.txt")
  MESSAGE(FATAL_ERROR "Cannot find install manifest: \"D:/VS Code lib/Cg(lab3)/dependencies/assimp-5.3.1/build/install_manifest.txt\"")
ENDIF(NOT EXISTS "D:/VS Code lib/Cg(lab3)/dependencies/assimp-5.3.1/build/install_manifest.txt")

FILE(READ "D:/VS Code lib/Cg(lab3)/dependencies/assimp-5.3.1/build/install_manifest.txt" files)
STRING(REGEX REPLACE "\n" ";" files "${files}")
FOREACH(file ${files})
  MESSAGE(STATUS "Uninstalling \"$ENV{DESTDIR}${file}\"")
  EXEC_PROGRAM(
    "D:/VS Code lib/Cg(lab3)/dependencies/cmake/cmake-3.28.1-windows-x86_64/bin/cmake.exe" ARGS "-E remove \"$ENV{DESTDIR}${file}\""
    OUTPUT_VARIABLE rm_out
    RETURN_VALUE rm_retval
    )
  IF(NOT "${rm_retval}" STREQUAL 0)
    MESSAGE(FATAL_ERROR "Problem when removing \"$ENV{DESTDIR}${file}\"")
  ENDIF(NOT "${rm_retval}" STREQUAL 0)
ENDFOREACH(file)
