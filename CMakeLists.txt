# CMakeLists.txt
# Lets Visual Studio build the program with File -> Open -> Folder, then F5.
# When a teammate's task is merged, add their .cpp files to the list below.
cmake_minimum_required(VERSION 3.10)
project(ParcelDeliverySystem CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(ParcelSystem
    main.cpp
    # ---- Task 3: Collection Counter and Delivery Resource Management ----
    task3/Resource.cpp
    task3/ResourceCircularQueue.cpp
    task3/ResourceManager.cpp
    task3/Task3Menu.cpp
)
