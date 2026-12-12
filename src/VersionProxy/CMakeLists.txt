add_library(VersionProxy SHARED VersionProxy.cpp version.def)
set_target_properties(VersionProxy PROPERTIES OUTPUT_NAME "version")
