#include <windows.h>
#include <shlobj.h>
#include <string>

static bool extract(HINSTANCE app, int id, const std::wstring& path) {
    HRSRC res = FindResource(app, MAKEINTRESOURCE(id), RT_RCDATA);
    if (!res) {
        return false;
    }
    auto data = LockResource(LoadResource(app, res));
    DWORD bytes = SizeofResource(app, res), written = 0;
    if (!data || !bytes) {
        return false;
    }
    std::wstring temp = path + L".new";
    HANDLE file =
        CreateFile(temp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        return false;
    }
    bool success = WriteFile(file, data, bytes, &written, nullptr) && written == bytes;
    CloseHandle(file);
    if (success &&
        MoveFileEx(temp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        return true;
    }
    DeleteFile(temp.c_str());
    return false;
}

int WINAPI wWinMain(HINSTANCE app, HINSTANCE, LPWSTR, int) {
    const wchar_t* title = L"OpenHarmonic 0.2.0";
    PWSTR raw = nullptr;
    if (FAILED(SHGetKnownFolderPath(FOLDERID_ProgramFilesCommonX64, 0, nullptr, &raw))) {
        return 1;
    }
    std::wstring dir = std::wstring(raw) + L"\\VST3";
    CoTaskMemFree(raw);
    auto target = dir + L"\\OpenHarmonic.vst3";
    if (GetFileAttributes(target.c_str()) != INVALID_FILE_ATTRIBUTES &&
        MessageBox(nullptr,
                   L"Replace the existing OpenHarmonic plug-in? Close any open instances first.", title,
                   MB_YESNO | MB_ICONQUESTION) != IDYES) {
        return 2;
    }
    CreateDirectory(dir.c_str(), nullptr);
    if (!extract(app, 202, dir + L"\\OpenHarmonic-Steinberg-LICENSE.txt") ||
        !extract(app, 201, target)) {
        MessageBox(nullptr,
                   L"Could not install OpenHarmonic. Close any open instances and check the VST3 "
                   L"folder permissions.",
                   title, MB_ICONERROR);
        return 1;
    }
    auto message = L"Installed " + target +
                   L"\n\nIn FL Studio open Options > Manage plugins and click Find installed plugins. "
                   L"Add OpenHarmonic as a generator.";
    MessageBox(nullptr, message.c_str(), title, MB_ICONINFORMATION);
    return 0;
}
