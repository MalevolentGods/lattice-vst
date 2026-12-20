#include <windows.h>
void* makeParent() {
    return CreateWindowExW(0, L"STATIC", L"Test parent", WS_POPUP, 0, 0, 1620, 1140, nullptr, nullptr,
                           GetModuleHandleW(nullptr), nullptr);
}
void closeParent(void* view) {
    DestroyWindow(static_cast<HWND>(view));
}

#include "Test.h"
#include <filesystem>
#include <shlobj.h>
// Exercise the drop target registered by the attached VSTGUI child in this
// test process. Align the hidden parent with the pointer without moving it.
void dropFile(void* parent) {
    auto window = static_cast<HWND>(parent);
    auto child = GetWindow(window, GW_CHILD);
    CHECK(child);
    auto target = static_cast<IDropTarget*>(GetPropW(child, L"OleDropTargetInterface"));
    CHECK(target);
    auto file = std::filesystem::path(FIXTURES) / "1-int.wav";
    auto pidl = ILCreateFromPathW(file.make_preferred().c_str());
    CHECK(pidl);
    IDataObject* data{};
    PCUITEMID_CHILD item{};
    IShellFolder* folder{};
    CHECK(SUCCEEDED(SHBindToParent(pidl, IID_PPV_ARGS(&folder), &item)));
    CHECK(SUCCEEDED(folder->GetUIObjectOf(window, 1, &item, IID_IDataObject, nullptr,
                                          reinterpret_cast<void**>(&data))));
    POINT point{};
    CHECK(GetCursorPos(&point));
    CHECK(SetWindowPos(window, nullptr, point.x - 100, point.y - 480, 0, 0,
                       SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE));
    DWORD effect = DROPEFFECT_COPY;
    CHECK(SUCCEEDED(target->DragEnter(data, MK_LBUTTON, {point.x, point.y}, &effect)) &&
          effect == DROPEFFECT_COPY);
    CHECK(SUCCEEDED(target->Drop(data, 0, {point.x, point.y}, &effect)));
    data->Release();
    folder->Release();
    ILFree(pidl);
}
