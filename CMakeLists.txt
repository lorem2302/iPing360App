#--------------------------------------------------------
# The CMakeLists.txt for:                       iPing360App
# Author(s):                              
#--------------------------------------------------------

SET(SRC
  Ping360App.cpp
  Ping360App_Info.cpp
  main.cpp
  #MBUtils
)

SET(CMAKE_CXX_STANDARD 17)
SET(CMAKE_CXX_STANDARD_REQUIRED ON)


#ADD_SUBDIRECTORY(
#  ping-cpp)

ADD_LIBRARY(pingcpp
  ping-cpp/src/hal/time/desktop/ping-time.cpp
  ping-cpp/src/hal/link/desktop/abstract-link.cpp
  ping-cpp/src/hal/link/desktop/serial-link.cpp
  ping-cpp/src/hal/link/desktop/udp-link.cpp
)

ADD_EXECUTABLE(iPing360App ${SRC}
  Ping360App.cpp
  ping-cpp/src/device/ping-device-ping360.cpp
  ping-cpp/src/message/ping-message.h
  ping-cpp/src/device/ping-device.cpp
  ping-cpp/src/hal/link/ping-port.h
)

TARGET_INCLUDE_DIRECTORIES(iPing360App PUBLIC
	./
	${CMAKE_CURRENT_SOURCE_DIR}/ping-cpp/src
	${CMAKE_CURRENT_SOURCE_DIR}/ping-cpp/src/device
	${CMAKE_CURRENT_SOURCE_DIR}/ping-cpp/src/message
	${CMAKE_CURRENT_SOURCE_DIR}/ping-cpp/src/hal/link/desktop
	${CMAKE_CURRENT_SOURCE_DIR}/ping-cpp/src/hal/link
	${CMAKE_CURRENT_SOURCE_DIR}/ping-cpp/src/hal
)

TARGET_LINK_LIBRARIES(iPing360App
   ${MOOS_LIBRARIES}
   apputil
   mbutil
   m
   pthread
   pingcpp
)

