find_package(Qt6 REQUIRED COMPONENTS Widgets Network)
add_library(nood_ui STATIC
  src/ui/theme.cpp
  src/ui/widgets.cpp
  src/main_window.cpp
  src/auth.cpp
  src/screens/signin.cpp
  src/screens/setup.cpp
  src/screens/home.cpp
  src/screens/checkin.cpp
  src/screens/library.cpp
  src/screens/reader.cpp
  src/screens/prayer.cpp
  src/screens/prayers.cpp
  src/screens/notes.cpp
  src/screens/mail.cpp
  src/mail/mime.cpp
  src/mail/imap.cpp
  src/mail/account_store.cpp
  src/book.cpp
  src/scripture.cpp
  src/screens/widgets_preview.cpp)
target_include_directories(nood_ui PUBLIC src)
target_link_libraries(nood_ui PUBLIC Qt6::Widgets Qt6::Network nood_core)
if(MSVC)
  target_compile_options(nood_ui PUBLIC /Zc:__cplusplus)
endif()
if(WIN32)
  target_link_libraries(nood_ui PUBLIC advapi32)  # Credential Manager (CredWrite/CredRead)
endif()
if(NOOD_DEV_TOOLS)
  target_compile_definitions(nood_ui PRIVATE NOOD_DEV_TOOLS)
endif()

add_executable(mail_tests tests/mail_tests.cpp)
target_link_libraries(mail_tests PRIVATE nood_ui)
add_test(NAME mail_tests COMMAND mail_tests)
if(WIN32)
  # ctest has to find the Qt DLLs.
  set_tests_properties(mail_tests PROPERTIES
    ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
endif()

add_executable(nood_app WIN32 src/main.cpp)
target_link_libraries(nood_app PRIVATE nood_ui)
qt_add_resources(nood_app "book" PREFIX "/" BASE resources FILES resources/prayer-book.txt resources/scripture.txt resources/logo.png)
