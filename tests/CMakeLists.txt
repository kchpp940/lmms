include(CTest)

set(CMAKE_INCLUDE_CURRENT_DIR ON)
set(CMAKE_AUTOMOC ON)

set(LMMS_STABLE_TESTS
	src/core/ArrayVectorTest.cpp
	src/core/AudioBufferTest.cpp
	src/core/DataFileTest.cpp
	src/core/MathTest.cpp
	src/core/PathUtilTest.cpp
	src/core/ProjectVersionTest.cpp
)

set(LMMS_ENVIRONMENT_DEPENDENT_TESTS
	src/core/AutomatableModelTest.cpp
	src/core/RelativePathsTest.cpp
	src/core/TimelineTest.cpp
	src/tracks/AutomationTrackTest.cpp
)

macro(add_lmms_test LMMS_TEST_SRC)
	get_filename_component(LMMS_TEST_NAME ${LMMS_TEST_SRC} NAME_WE)

	add_executable(${LMMS_TEST_NAME} ${LMMS_TEST_SRC})
	add_test(NAME ${LMMS_TEST_NAME} COMMAND ${LMMS_TEST_NAME})

	target_include_directories(${LMMS_TEST_NAME} PRIVATE $<TARGET_PROPERTY:lmmsobjs,INCLUDE_DIRECTORIES>)

	target_static_libraries("${LMMS_TEST_NAME}" PRIVATE lmmsobjs)
	target_link_libraries(${LMMS_TEST_NAME} PRIVATE
		${QT_LIBRARIES}
		${QT_QTTEST_LIBRARY}
	)

	target_compile_features(${LMMS_TEST_NAME} PRIVATE cxx_std_20)
	target_compile_definitions(${LMMS_TEST_NAME} PRIVATE LMMS_TESTING)
endmacro()

foreach(LMMS_TEST_SRC IN LISTS LMMS_STABLE_TESTS)
	add_lmms_test(${LMMS_TEST_SRC})
endforeach()

option(LMMS_BUILD_ENVIRONMENT_TESTS "Build tests that require LMMS runtime environment (Engine, ConfigManager, audio backend)" OFF)

if(LMMS_BUILD_ENVIRONMENT_TESTS)
	foreach(LMMS_TEST_SRC IN LISTS LMMS_ENVIRONMENT_DEPENDENT_TESTS)
		add_lmms_test(${LMMS_TEST_SRC})
	endforeach()
endif()
