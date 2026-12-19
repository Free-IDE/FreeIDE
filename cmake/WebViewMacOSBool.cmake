# Lib-WebView c147916 uses Objective-C BOOL in C++ aggregate initializers.
# Intel macOS defines BOOL as signed char. Preserve the value on either ABI.
set(source "platform/macos/src/webview_macos.mm")
file(READ "${source}" original)
set(updated "${original}")
foreach(property IN ITEMS view.canGoBack view.canGoForward cookie.secure cookie.HTTPOnly)
    string(REPLACE "= ${property}," "= static_cast<bool>(${property})," updated "${updated}")
endforeach()
if(NOT updated STREQUAL original)
    file(WRITE "${source}" "${updated}")
endif()
