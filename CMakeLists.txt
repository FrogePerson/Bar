cmake_minimum_required(VERSION 3.15)
project(bar_backend CXX)

set(CMAKE_CXX_STANDARD 20)

find_package(Drogon CONFIG REQUIRED)

#(заголовочные .h указывать не нужно)
add_executable(${PROJECT_NAME} 
    main.cpp 
    MenuController.cpp
    MenuControllerAdmin.cpp
    EventController.cpp
    DishRepository.cpp
    ImgService.cpp
    PollController.cpp
    PollRepository.cpp
    CommentRepository.cpp
    CommentController.cpp
    DumpController.cpp
    DumpRepository.cpp
    GalleryController.cpp
    GalleryRepository.cpp
    BookingRepository.cpp
    BookingController.cpp
    MainPhotoRepository.cpp
    MainPhotoController.cpp
    LogoController.cpp
    LogoRepository.cpp
)

target_link_libraries(${PROJECT_NAME} PRIVATE Drogon::Drogon)