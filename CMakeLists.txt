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
	#${CMAKE_CURRENT_SOURCE_DIR}/src/iPing360App
	#${CMAKE_CURRENT_SOURCE_DIR}/src/iPing360App/ping-cpp/src/device
	/home/test/moos-ivp-extend/src/iPing360App/ping-cpp/src
	#home/test/moos-ivp-extend/src/iPing360App/ping-cpp/src/device #/ping-device-ping360.h
	/home/test/moos-ivp-extend/src/iPing360App/ping-cpp/src/device
	/home/test/moos-ivp-extend/src/iPing360App/ping-cpp/src/message
	/home/test/moos-ivp-extend/src/iPing360App/ping-cpp/src/hal/link/desktop
  /home/test/moos-ivp-extend/src/iPing360App/ping-cpp/src/hal/link
  /home/test/moos-ivp-extend/src/iPing360App/ping-cpp/src/hal
	
	
	#${CMAKE_SOUCRE_DIR}/src/iPing360App
	#${CMAKE_SOUCRE_DIR}/src/iPing360App/ping-cpp/src/device
)

TARGET_LINK_LIBRARIES(iPing360App
   ${MOOS_LIBRARIES}
   apputil
   mbutil
   m
   pthread
   pingcpp
)

