# Qt kitaplıklarını doğrudan tanımlar. Kullanılan MinGW Qt derlemesinde moc, rcc ve uic
# bulunmadığı için find_package(Qt6) çalışmaz. Kaynak kod bu araçlara ihtiyaç duymaz.
if(NOT EXISTS "${DEVRE_QT_DIR}/include/QtCore/QObject")
    message(FATAL_ERROR "DEVRE_QT_DIR geçerli bir Qt 6 klasörü değil: '${DEVRE_QT_DIR}'")
endif()
if(NOT EXISTS "${DEVRE_NGSPICE_DLL}")
    message(FATAL_ERROR "DEVRE_NGSPICE_DLL bulunamadı: '${DEVRE_NGSPICE_DLL}'")
endif()

function(qt_kutuphanesi ad)
    string(TOUPPER ${ad} buyuk)
    add_library(QtDevre::${ad} SHARED IMPORTED GLOBAL)
    set_target_properties(QtDevre::${ad} PROPERTIES
        IMPORTED_IMPLIB "${DEVRE_QT_DIR}/lib/libQt6${ad}.a"
        IMPORTED_LOCATION "${DEVRE_QT_DIR}/bin/Qt6${ad}.dll"
        INTERFACE_INCLUDE_DIRECTORIES "${DEVRE_QT_DIR}/include;${DEVRE_QT_DIR}/include/Qt${ad}"
        INTERFACE_COMPILE_DEFINITIONS "QT_${buyuk}_LIB;UNICODE;_UNICODE"
        INTERFACE_LINK_LIBRARIES "${ARGN}")
endfunction()

qt_kutuphanesi(Core)
qt_kutuphanesi(Gui QtDevre::Core)
qt_kutuphanesi(Widgets QtDevre::Gui)
qt_kutuphanesi(Svg QtDevre::Gui)
qt_kutuphanesi(Test QtDevre::Core)
